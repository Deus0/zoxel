#!/usr/bin/env bash
# Start the prepared Waydroid session and return.
set -euo pipefail

if ! command -v waydroid >/dev/null 2>&1; then
    echo "ERROR: waydroid is not installed."
    exit 1
fi
if [[ -z "${WAYLAND_DISPLAY:-}" ]]; then
    echo "ERROR: Waydroid needs a Wayland session (WAYLAND_DISPLAY is unset)."
    exit 1
fi
if [[ "$(waydroid status || true)" == *"not initialized"* ]]; then
    echo "ERROR: Waydroid is not initialized. Run: bash bsh/android/waydroid_prepare.sh"
    exit 1
fi
if [[ "$(waydroid status || true)" == *"FROZEN"* ]]; then
    sudo waydroid container unfreeze
fi

waydroid session start
echo "+ Waydroid session started."
