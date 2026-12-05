#!/usr/bin/env bash
set -euo pipefail
[[ ${zox_android_tst_debug:-0} == "1" ]] && set -x
# Android's platform smoke tests, on a connected device, emulator or Waydroid (adb):
#   bash bsh/android/tst.sh [apk]     install the apk (the newest zip apk by default), render smoke and lifecycle
#   bash bsh/android/tst.sh --no-install [--render-only|--lifecycle-only]
# Build the test apk first: bash bsh/android/build.sh zoxel --debug --tests --opengl
# Logs and before/after screenshots go to tst/android/ (zox_android_tst_dir overrides it).

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${root}"
package="${zox_android_package:-}"
activity="org.libsdl.app.SDLActivity"
out="${zox_android_tst_dir:-${root}/tst/android}"
install=1
render=1
lifecycle=1
restore=1
apk=""
for arg in "$@"; do
    case "${arg}" in
        --no-install) install=0 ;;
        --render-only) lifecycle=0; restore=0 ;;
        --lifecycle-only) render=0; restore=0 ;;
        --restore-only) render=0; lifecycle=0 ;;
        --no-restore) restore=0 ;;
        *) apk="${arg}" ;;
    esac
done
mkdir -p "${out}"

if ! command -v adb > /dev/null; then
    echo "!! no adb; install Android platform-tools"
    exit 2
fi
if ! adb devices | awk 'NR > 1 && $2 == "device" { found = 1 } END { exit !found }'; then
    echo "!! no Android device; connect one, start an emulator, or connect adb to Waydroid"
    exit 2
fi
if [[ ${install} == "1" ]]; then
    if [[ -z "${apk}" ]]; then
        apk=$(find zip -maxdepth 1 -type f -name 'zoxel_android_*.apk' -printf '%T@ %p\n' | sort -nr | head -1 | cut -d' ' -f2-)
    fi
    if [[ -z "${apk}" || ! -f "${apk}" ]]; then
        echo "!! no apk; pass one or build: bash bsh/android/build.sh zoxel --debug --tests --opengl"
        exit 2
    fi
    if [[ -z "${package}" ]]; then
        aapt=$(find and/sdk/build-tools -type f -name aapt -executable | sort -V | tail -1)
        if [[ -z "${aapt}" ]]; then
            echo "!! no aapt; set zox_android_package instead"
            exit 2
        fi
        package=$("${aapt}" dump badging "${apk}" | sed -n "s/^package: name='\([^']*\)'.*/\1/p" | head -1)
    fi
    echo "> installing [${apk}]"
    adb install -r "${apk}"
fi
package="${package:-org.zoxel.debug}"

cleanup() {
    timeout 10 adb shell 'setprop debug.zoxel.tst ""' > /dev/null 2>&1 || true
    timeout 10 adb shell 'setprop debug.zoxel.tst_restored ""' > /dev/null 2>&1 || true
    timeout 10 adb shell 'setprop debug.zoxel.vk_workers ""' > /dev/null 2>&1 || true
    timeout 10 adb shell 'setprop debug.zoxel.vk_direct ""' > /dev/null 2>&1 || true
    timeout 10 adb shell 'setprop debug.zoxel.vk_nocull ""' > /dev/null 2>&1 || true
    timeout 10 adb shell 'setprop debug.zoxel.cpu_meshing ""' > /dev/null 2>&1 || true
    timeout 10 adb shell am force-stop "${package}" > /dev/null 2>&1 || true
}
on_exit() {
    local code=$?
    trap - EXIT
    if [[ ${code} != "0" ]]; then
        echo "!! android test command failed [${code}]"
        adb logcat -d -v threadtime > "${out}/full.log" 2>/dev/null || true
    fi
    cleanup
    exit "${code}"
}
trap on_exit EXIT
failures=0

read_log() {
    adb logcat -d -v threadtime Zoxel:I SDL:I AndroidRuntime:E DEBUG:E '*:S' > "$1"
}

wait_log() {
    local pattern="$1" file="$2" seconds="$3" start=${SECONDS}
    while (( SECONDS - start < seconds )); do
        if adb shell dumpsys window 2>/dev/null | grep -a "mCurrentFocus" | grep -aq "ImmersiveModeConfirmation"; then
            dismiss_fullscreen_notice
        fi
        read_log "${file}"
        if grep -aEq '\[tst\] \[[^]]+\] FAILED|FATAL EXCEPTION|Fatal signal' "${file}"; then
            return 1
        fi
        if grep -aEq "${pattern}" "${file}"; then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

wait_background() {
    local start=${SECONDS}
    while (( SECONDS - start < 15 )); do
        if ! adb shell dumpsys window 2>/dev/null | grep -a "mCurrentFocus" | grep -aq "${package}"; then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

wait_foreground() {
    local start=${SECONDS}
    while (( SECONDS - start < 20 )); do
        if adb shell dumpsys window 2>/dev/null | grep -a "mCurrentFocus" | grep -aq "${package}"; then
            return 0
        fi
        sleep 0.25
    done
    return 1
}

dismiss_fullscreen_notice() {
    timeout 10 adb shell uiautomator dump /sdcard/zox_tst_ui.xml > /dev/null 2>&1 || true
    local bounds
    bounds=$(timeout 5 adb shell cat /sdcard/zox_tst_ui.xml 2>/dev/null | sed -n 's/.*text="Got it"[^>]*bounds="\[\([0-9]*\),\([0-9]*\)\]\[\([0-9]*\),\([0-9]*\)\].*/\1 \2 \3 \4/p') || true
    if [[ -n "${bounds}" ]]; then
        local x1 y1 x2 y2
        read -r x1 y1 x2 y2 <<< "${bounds}"
        timeout 5 adb shell input tap $(( (x1 + x2) / 2 )) $(( (y1 + y2) / 2 )) || true
    fi
}

check_log() {
    local file="$1"
    if grep -aEq 'FATAL EXCEPTION|Fatal signal|Segfault Detected|GL_INVALID|VUID-' "${file}"; then
        echo "!! errors in [${file#${root}/}]"
        grep -aE 'FATAL EXCEPTION|Fatal signal|Segfault Detected|GL_INVALID|VUID-' "${file}" | tail -20
        return 1
    fi
}

start_app() {
    adb shell monkey -p "${package}" -c android.intent.category.LAUNCHER 1 > "${out}/start.log" 2>&1
}

clear_immersive() {
    adb shell am force-stop "${package}"
    adb shell 'setprop debug.zoxel.tst ""'
    adb shell 'setprop debug.zoxel.tst_restored ""'
    start_app
    for ((i = 0; i < 20; i++)); do
        if adb shell dumpsys window 2>/dev/null | grep -a "mCurrentFocus" | grep -aq "ImmersiveModeConfirmation"; then
            dismiss_fullscreen_notice
            break
        fi
        sleep 0.25
    done
    adb shell am force-stop "${package}"
}

if [[ ${render} == "1" ]]; then
    native_tests=(${zox_android_tests:-render_smoke terrain_smoke})
    for tst in "${native_tests[@]}"; do
        echo "> android [${tst}]"
        clear_immersive
        adb shell setprop debug.zoxel.tst "${tst}"
        if [[ -n "${zox_android_vk_workers:-}" ]]; then
            adb shell setprop debug.zoxel.vk_workers "${zox_android_vk_workers}"
        fi
        if [[ -n "${zox_android_vk_direct:-}" ]]; then
            adb shell setprop debug.zoxel.vk_direct "${zox_android_vk_direct}"
        fi
        if [[ -n "${zox_android_vk_nocull:-}" ]]; then
            adb shell setprop debug.zoxel.vk_nocull "${zox_android_vk_nocull}"
        fi
        if [[ -n "${zox_android_cpu_meshing:-}" ]]; then
            adb shell setprop debug.zoxel.cpu_meshing "${zox_android_cpu_meshing}"
        fi
        adb logcat -c
        start_app
        if wait_log "\[${tst}\] PASSED" "${out}/${tst}.log" 60 && check_log "${out}/${tst}.log"; then
            grep -a "${tst}:" "${out}/${tst}.log" | tail -1 || true
            remote=$(sed -n 's/.*+ saved screenshot \[\([^]]*\)\].*/\1/p' "${out}/${tst}.log" | tail -1)
            if [[ -n "${remote}" ]]; then
                adb exec-out run-as "${package}" cat "${remote}" > "${out}/${tst}.ppm"
            fi
            echo "+ [${tst}] PASSED"
        else
            echo "!! [${tst}] FAILED, log [${out#${root}/}/${tst}.log]"
            tail -30 "${out}/${tst}.log"
            failures=$((failures + 1))
        fi
        adb shell 'setprop debug.zoxel.tst ""'
        adb shell am force-stop "${package}"
    done
fi

if [[ ${lifecycle} == "1" ]]; then
    echo "> android [minimize_restore]"
    clear_immersive
    adb logcat -c
    start_app
    if ! wait_log 'OpenGL Context Created|App Gained Focus' "${out}/launch.log" 45; then
        echo "!! app didn't launch, log [${out#${root}/}/launch.log]"
        tail -20 "${out}/launch.log"
        failures=$((failures + 1))
    else
        dismiss_fullscreen_notice
        pid_before=$(adb shell pidof "${package}" | tr -d '\r')
        adb exec-out screencap -p > "${out}/before.png"
        adb logcat -c
        adb shell input keyevent KEYCODE_HOME
        if ! wait_background; then
            echo "!! Home didn't move the app out of focus"
            failures=$((failures + 1))
        fi
        start_app
        if ! wait_foreground; then
            echo "!! the app didn't regain window focus"
            failures=$((failures + 1))
        fi
        read_log "${out}/restored.log"
        dismiss_fullscreen_notice
        pid_after=$(adb shell pidof "${package}" | tr -d '\r')
        adb exec-out screencap -p > "${out}/after.png"
        read_log "${out}/lifecycle.log"
        if [[ -z "${pid_before}" || "${pid_before}" != "${pid_after}" ]]; then
            echo "!! process changed [${pid_before:-none}] -> [${pid_after:-none}]"
            failures=$((failures + 1))
        fi
        if ! check_log "${out}/lifecycle.log"; then
            failures=$((failures + 1))
        fi
        if [[ ${failures} == "0" ]]; then
            echo "+ [minimize_restore] PASSED, same process [${pid_after}]"
        fi
    fi
fi

if [[ ${restore} == "1" ]]; then
    tst=gpu_restore_android
    echo "> android [${tst}]"
    clear_immersive
    adb shell setprop debug.zoxel.tst "${tst}"
    adb shell 'setprop debug.zoxel.tst_restored ""'
    adb logcat -c
    start_app
    if ! wait_log '\[tst\] android_gpu_restore ready' "${out}/${tst}_ready.log" 120; then
        echo "!! the game didn't reach its restore checkpoint"
        tail -30 "${out}/${tst}_ready.log"
        failures=$((failures + 1))
    else
        dismiss_fullscreen_notice
        pid_before=$(adb shell pidof "${package}" | tr -d '\r')
        adb shell input keyevent KEYCODE_HOME
        if ! wait_background; then
            echo "!! Home didn't move the game out of focus"
            failures=$((failures + 1))
        fi
        start_app
        if ! wait_foreground; then
            echo "!! the game didn't regain window focus"
            failures=$((failures + 1))
        fi
        dismiss_fullscreen_notice
        pid_after=$(adb shell pidof "${package}" | tr -d '\r' || true)
        adb shell setprop debug.zoxel.tst_restored 1
        if wait_log "\[${tst}\] PASSED" "${out}/${tst}.log" 120 && check_log "${out}/${tst}.log"; then
            if [[ -z "${pid_before}" || "${pid_before}" != "${pid_after}" ]]; then
                echo "!! game process changed [${pid_before:-none}] -> [${pid_after:-none}]"
                failures=$((failures + 1))
            else
                echo "+ [${tst}] PASSED, same process [${pid_after}]"
            fi
        else
            echo "!! [${tst}] FAILED, log [${out#${root}/}/${tst}.log]"
            tail -30 "${out}/${tst}.log"
            failures=$((failures + 1))
        fi
    fi
    adb shell 'setprop debug.zoxel.tst ""'
    adb shell 'setprop debug.zoxel.tst_restored ""'
    adb shell am force-stop "${package}"
fi

if [[ ${failures} != "0" ]]; then
    adb logcat -d -v threadtime > "${out}/full.log"
    echo "> android smoke failed [${failures}], full log [${out#${root}/}/full.log]"
    exit 1
fi
echo "> android smoke passed"
