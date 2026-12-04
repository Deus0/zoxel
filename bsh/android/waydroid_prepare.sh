#!/usr/bin/env bash
# Prepare Waydroid and its Android container without starting a session.
#   bash bsh/android/waydroid_prepare.sh          # initialize if needed, then exit
#   bash bsh/android/waydroid_prepare.sh --check
#   sudo bash bsh/android/waydroid_prepare.sh --init
set -euo pipefail

action="${1:---setup}"

if ! command -v waydroid >/dev/null 2>&1; then
    echo "ERROR: waydroid is not installed."
    exit 1
fi

case "${action}" in
    --setup)
        if [[ "$(waydroid status || true)" == *"not initialized"* ]]; then
            if [[ "${EUID}" -eq 0 ]]; then
                waydroid init
            else
                sudo waydroid init
            fi
        fi
        ;;
    --check)
        waydroid status || true
        ;;
    --init)
        if [[ "${EUID}" -ne 0 ]]; then
            echo "ERROR: waydroid init needs root access."
            exit 1
        fi
        waydroid init
        ;;
    *)
        echo "Usage: bash bsh/android/waydroid_prepare.sh [--setup|--check|--init]"
        exit 2
        ;;
esac
