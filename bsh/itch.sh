#!/usr/bin/env bash
set -euo pipefail

# ============================================================
# Itch.io package upload (butler)
#
#   bash bsh/itch.sh                     pick a game and a channel
#   bash bsh/itch.sh <game> <channel>    push that channel's newest package
#   bash bsh/itch.sh <game> all          push every channel found for the game
#   bash bsh/itch.sh <game> list         list the channels and packages, push nothing
#
# Environment:
#   BUTLER_API_KEY       the key (https://itch.io/user/settings/api-key), else read from
#                        ~/.config/butler/env, else asked for (only in a terminal, CI fails instead)
#   itch_packages=<dir>  where the packages are (default zip)
#   itch_user=<name>     the itch account (default deus0)
#   itch_dry=1           print what would be pushed, push nothing (no key or butler needed)
#
# Channels come from the words in a package's name, in any order after <game>_<platform>_<arch>.
# Vulkan is the flagship and gets the plain name, opengl gets _opengl:
#
#   zoxel_windows_x64_vulkan_sdl_2026_11_29.zip      -> windows_x64
#   zoxel_windows_x64_opengl_sdl_2026_11_29.zip      -> windows_x64_opengl
#   zoxel_linux_arm_vulkan_sdl_2026_11_29.zip        -> linux_arm
#   zoxel_android_arm_vulkan_2026_11_29.apk          -> android_arm
#   zoxel_android_arm_2026_11_29.apk                 -> android_arm_opengl (opengl es)
#   zoxel_android_arm_xr_vulkan_2026_11_29.apk       -> android_arm_xr
#   zoxel_android_arm_xr_2026_11_29.apk              -> android_arm_xr_opengl
#   zoxel_web_2026_11_29.zip                         -> html
#   zoxel_linux_x64_opengl_headless_..._date.zip     -> linux_x64_headless
#   zoxel_linux_x64_opengl_sdl_date.pkg.tar.zst      -> linux_x64_opengl_arch (Arch/Pacman)
#
# Skipped: debug builds (_dev) and unsigned apks (_unsigned), never for players.
# The date in the name is the itch version (2026.11.29), and the newest date wins within a channel.
# ============================================================

itch_user="${itch_user:-deus0}"
package_path="${itch_packages:-zip}"
dry="${itch_dry:-0}"

log() {
    echo "🔍 [DEBUG] $*"
}

error_exit() {
    echo "❌ [ERROR] $*" >&2
    exit 1
}

# ============================================================
# Package names
# ============================================================

# the name without its extension
strip_extension() {
    local filename="$1"
    case "$filename" in
        *.pkg.tar.zst) printf '%s' "${filename%.pkg.tar.zst}" ;;
        *) printf '%s' "${filename%.*}" ;;
    esac
}

# the date on the end of a name (2026_11_29), empty if it has none
get_package_date() {
    local name
    name="$(strip_extension "$1")"
    if [[ "$name" =~ _([0-9]{4}_[0-9]{2}_[0-9]{2})$ ]]; then
        printf '%s' "${BASH_REMATCH[1]}"
    fi
}

get_package_game() {
    local name
    name="$(strip_extension "$1")"
    printf '%s' "${name%%_*}"
}

# the channel for a package, empty if it isn't one to push
get_package_channel() {
    local filename="$1"
    local name date words game platform arch
    local word xr=0 vulkan=0 headless=0
    local channel

    name="$(strip_extension "$filename")"
    date="$(get_package_date "$filename")"
    [[ -n "$date" ]] && name="${name%_"$date"}"

    IFS='_' read -r -a words <<< "$name"
    game="${words[0]:-}"
    platform="${words[1]:-}"
    [[ -z "$game" || -z "$platform" ]] && return 0

    # WebGL / HTML5
    if [[ "$platform" == "web" ]]; then
        printf '%s' "html"
        return 0
    fi

    arch="${words[2]:-}"
    [[ -z "$arch" ]] && return 0

    for word in "${words[@]:3}"; do
        case "$word" in
            dev|unsigned) return 0 ;;
            xr) xr=1 ;;
            vulkan) vulkan=1 ;;
            headless) headless=1 ;;
        esac
    done

    channel="${platform}_${arch}"
    [[ "$xr" == "1" ]] && channel="${channel}_xr"
    if [[ "$headless" == "1" ]]; then
        channel="${channel}_headless"
    elif [[ "$vulkan" == "0" ]]; then
        channel="${channel}_opengl"
    fi
    [[ "$filename" == *.pkg.tar.zst ]] && channel="${channel}_arch"

    printf '%s' "$channel"
}

contains_value() {
    local value="$1"
    shift
    local item
    for item in "$@"; do
        [[ "$item" == "$value" ]] && return 0
    done
    return 1
}

# ============================================================
# Scan packages
# ============================================================

[ -d "$package_path" ] || error_exit "Package directory not found: $package_path"

pkg_files=()
pkg_games=()
pkg_channels=()
pkg_dates=()

while IFS= read -r -d '' package_file; do
    filename="$(basename "$package_file")"
    channel="$(get_package_channel "$filename")"
    [[ -z "$channel" ]] && continue
    pkg_files+=("$package_file")
    pkg_games+=("$(get_package_game "$filename")")
    pkg_channels+=("$channel")
    pkg_dates+=("$(get_package_date "$filename")")
done < <(
    find "$package_path" -maxdepth 1 -type f \
        \( -name '*.zip' -o -name '*.apk' -o -name '*.pkg.tar.zst' \) \
        -print0
)

games=()
for game in "${pkg_games[@]+"${pkg_games[@]}"}"; do
    contains_value "$game" "${games[@]+"${games[@]}"}" || games+=("$game")
done
[ "${#games[@]}" -eq 0 ] && error_exit "No valid packages found in $package_path"

# the channels a game has, sorted, one per line
game_channels() {
    local i
    for i in "${!pkg_files[@]}"; do
        [[ "${pkg_games[$i]}" == "$1" ]] && printf '%s\n' "${pkg_channels[$i]}"
    done | sort -u
}

# the newest package of a game's channel: the latest date in its name, then the newest file
newest_package() {
    local game="$1" channel="$2"
    local i best="" best_date=""
    for i in "${!pkg_files[@]}"; do
        [[ "${pkg_games[$i]}" != "$game" || "${pkg_channels[$i]}" != "$channel" ]] && continue
        if [[ -z "$best" || "${pkg_dates[$i]}" > "$best_date" ||
              ( "${pkg_dates[$i]}" == "$best_date" && "${pkg_files[$i]}" -nt "$best" ) ]]; then
            best="${pkg_files[$i]}"
            best_date="${pkg_dates[$i]}"
        fi
    done
    printf '%s' "$best"
}

# ============================================================
# Pick game + channel
# ============================================================

GAME="${1:-}"
CHANNEL="${2:-}"

if [ -n "$GAME" ] && [ -n "$CHANNEL" ]; then
    contains_value "$GAME" "${games[@]}" || error_exit "Game not found in $package_path: $GAME"
    mapfile -t channels < <(game_channels "$GAME")
    if [[ "$CHANNEL" != "all" && "$CHANNEL" != "list" ]]; then
        contains_value "$CHANNEL" "${channels[@]}" || \
            error_exit "Channel not found for $GAME: $CHANNEL (has: ${channels[*]})"
    fi
    log "Using command-line selection: ${GAME}:${CHANNEL}"
else
    [ -t 0 ] || error_exit "No game and channel given, and no terminal to pick them in"
    echo
    echo "🎮 Select game:"
    echo
    select GAME in "${games[@]}"; do
        [ -n "${GAME:-}" ] && break
        echo "❌ Invalid selection."
    done
    mapfile -t channels < <(game_channels "$GAME")
    echo
    echo "📦 Select channel for $GAME:"
    echo
    select CHANNEL in all "${channels[@]}"; do
        [ -n "${CHANNEL:-}" ] && break
        echo "❌ Invalid selection."
    done
fi

if [[ "$CHANNEL" == "all" || "$CHANNEL" == "list" ]]; then
    selected=("${channels[@]}")
else
    selected=("$CHANNEL")
fi

if [[ "$CHANNEL" == "list" ]]; then
    for channel in "${selected[@]}"; do
        printf '%-24s %s\n' "$channel" "$(newest_package "$GAME" "$channel")"
    done
    exit 0
fi

# ============================================================
# Butler + API key (not needed for a dry run)
# ============================================================

butler_path="${HOME}/.butler/bin"
butler="${butler_path}/butler"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        butler_os="windows"
        butler="${butler}.exe"
        ;;
    Darwin) butler_os="darwin" ;;
    *) butler_os="linux" ;;
esac
case "$(uname -m)" in
    x86_64|amd64) butler_arch="amd64" ;;
    aarch64|arm64) butler_arch="arm64" ;;
    *) error_exit "Unsupported architecture: $(uname -m)" ;;
esac
butler_url="https://broth.itch.zone/butler/${butler_os}-${butler_arch}/LATEST/archive/default"

if [[ "$dry" != "1" ]]; then
    if [ -f "$butler" ]; then
        log "Found Butler Binary"
    else
        TMP_DIR=$(mktemp -d)
        log "Downloading and installing Butler (${butler_os}-${butler_arch})"
        curl -sSLf "$butler_url" -o "$TMP_DIR/butler.zip" \
            && unzip -q "$TMP_DIR/butler.zip" -d "$TMP_DIR" \
            && mkdir -p "$butler_path" \
            && mv "$TMP_DIR/$(basename "$butler")" "$butler" \
            && chmod +x "$butler" \
            || {
                rm -rf "$TMP_DIR"
                error_exit "Butler install failed"
            }
        rm -rf "$TMP_DIR"
        log "Butler installed successfully."
    fi

    BUTLER_CONFIG_FILE="$HOME/.config/butler/env"
    if [ -z "${BUTLER_API_KEY-}" ] && [ -f "$BUTLER_CONFIG_FILE" ]; then
        source "$BUTLER_CONFIG_FILE"
    fi
    if [ -z "${BUTLER_API_KEY-}" ]; then
        [ -t 0 ] || error_exit "BUTLER_API_KEY not set"
        echo "Setting Butler API Key"
        echo "Paste API Key (https://itch.io/user/settings/api-key):"
        read -r INPUT_KEY
        INPUT_KEY="${INPUT_KEY//[[:space:]]/}"
        [ -n "$INPUT_KEY" ] || error_exit "No API key entered. Exiting."
        log "Saving Butler API key to config"
        mkdir -p "$(dirname "$BUTLER_CONFIG_FILE")"
        echo "export BUTLER_API_KEY=\"$INPUT_KEY\"" > "$BUTLER_CONFIG_FILE"
        chmod 600 "$BUTLER_CONFIG_FILE"
        export BUTLER_API_KEY="$INPUT_KEY"
    fi
fi

# ============================================================
# Push
# ============================================================

for channel in "${selected[@]}"; do
    PACKAGE_NAME="$(newest_package "$GAME" "$channel")"
    [[ -z "$PACKAGE_NAME" ]] && error_exit "No package found for ${GAME}:${channel}"
    push_path="$PACKAGE_NAME"
    upload_dir=""

    case "$PACKAGE_NAME" in
        *.pkg.tar.zst) PACKAGE_TYPE="Arch/Pacman" ;;
        *.apk) PACKAGE_TYPE="Android" ;;
        *.zip) PACKAGE_TYPE="Archive" ;;
        *) PACKAGE_TYPE="Unknown" ;;
    esac

    date="$(get_package_date "$(basename "$PACKAGE_NAME")")"
    version_args=()
    [[ -n "$date" ]] && version_args=(--userversion "${date//_/.}")

    echo
    echo "🎮 Game:    ${GAME}"
    echo "📦 Channel: ${channel}"
    echo "📦 Type:    ${PACKAGE_TYPE}"
    echo "📁 Package: ${PACKAGE_NAME}"
    [[ -n "$date" ]] && echo "🏷️  Version: ${date//_/.}"
    echo

    if [[ "$dry" == "1" ]]; then
        if [[ "$channel" == "html" && "$PACKAGE_NAME" == *.zip ]]; then
            echo "🧪 Dry run: unzip ${PACKAGE_NAME}, then butler push its extracted directory ${itch_user}/${GAME}:${channel} --if-changed ${version_args[*]-}"
        else
            echo "🧪 Dry run: butler push ${PACKAGE_NAME} ${itch_user}/${GAME}:${channel} --if-changed ${version_args[*]-}"
        fi
        continue
    fi

    # Butler's differential web upload scans a directory, not the zip file itself; index.html stays at its root.
    if [[ "$channel" == "html" && "$PACKAGE_NAME" == *.zip ]]; then
        upload_dir="$(mktemp -d)"
        trap '[[ -z "${upload_dir}" ]] || rm -rf "${upload_dir}"' EXIT
        unzip -q "$PACKAGE_NAME" -d "$upload_dir"
        push_path="$upload_dir"
    fi

    echo "🚀 Uploading ${PACKAGE_NAME} to ${itch_user}/${GAME}:${channel} ..."
    "${butler}" push "${push_path}" "${itch_user}/${GAME}:${channel}" --if-changed "${version_args[@]+"${version_args[@]}"}"
    echo "✅ Upload complete."
    if [[ -n "$upload_dir" ]]; then
        rm -rf "$upload_dir"
        upload_dir=""
    fi
done
