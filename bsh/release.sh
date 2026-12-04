#!/usr/bin/env bash
set -euo pipefail

# Builds every platform, vulkan (the flagship) then opengl (the fallback), as CI does, then pushes them all to itch.io
#   bash bsh/release.sh [game]

# TODO: Restore Steam Build and Push
# TODO: Restore arch/debian packages
# TODO: Version Support - Date in about page

root="${PATH}"
game="${1:-zoxel}"

for gfx in --vulkan --opengl; do
    # Windows
    PATH="${root}" bash bsh/build.sh "${game}" --release --package --x64 --windows "${gfx}"

    # Linux
    # Needs docker to use a lower library.
    PATH="${root}" bash bsh/docker.sh "${game}" --release --package --x64 "${gfx}"
    PATH="${root}" bash bsh/docker.sh "${game}" --release --package --arm "${gfx}"

    # Android, the phone then XR
    PATH="${root}" bash bsh/android/build.sh "${game}" --release --signed "${gfx}"
    PATH="${root}" bash bsh/android/build.sh "${game}" --release --signed --xr "${gfx}"
done

# Web
bash bsh/web.sh "${game}" --release --package

# Packages
# Arch Package
# Debian Package

# Upload to itch.io, every channel's newest package (bash bsh/itch.sh <game> list shows them)
bash bsh/itch.sh "${game}" all
