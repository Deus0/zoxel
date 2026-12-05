#!/usr/bin/env bash
set -euo pipefail
# Run bsh/android/tst.sh on a fresh x86_64 Android emulator, with only the SDK's tools:
#   bash bsh/android/emulator_tst.sh zip/zoxel_android_x64_<date>.apk
# Build first: zox_android_abi=x86_64 bash bsh/android/build.sh zoxel --debug --tests --opengl
# The avd stays inside and/avd, separate from any developer avds. Logs go to tst/android/.

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${root}"
apk="${1:-}"
shift || true
api="${zox_android_api:-35}"
image="system-images;android-${api};default;x86_64"
sdk="${zox_android_sdk:-${root}/and/sdk}"
out="${zox_android_tst_dir:-${root}/tst/android}"
gpu="${zox_android_gpu:-swiftshader_indirect}"
if [[ -z "${apk}" || ! -f "${apk}" ]]; then
    echo "Usage: bash bsh/android/emulator_tst.sh <x86_64 test apk>"
    exit 2
fi
mkdir -p "${out}" and/avd and/android_user
export ANDROID_HOME="${sdk}"
export ANDROID_SDK_ROOT="${sdk}"
export ANDROID_AVD_HOME="${root}/and/avd"
export ANDROID_USER_HOME="${root}/and/android_user"
export PATH="${sdk}/platform-tools:${PATH}"
sdkmanager=$(find "${sdk}/cmdline-tools" -type f -name sdkmanager | sort -V | tail -1)
avdmanager=$(find "${sdk}/cmdline-tools" -type f -name avdmanager | sort -V | tail -1)
emulator="${sdk}/emulator/emulator"
if [[ -z "${sdkmanager}" || -z "${avdmanager}" ]]; then
    echo "!! no sdkmanager or avdmanager; run bash bsh/android/prepare.sh"
    exit 2
fi

timeout 600 "${sdkmanager}" "emulator" "platforms;android-${api}" "${image}"
echo no | timeout 60 "${avdmanager}" create avd --force --name zox_tst --package "${image}"
if [[ ! -x "${emulator}" ]]; then
    echo "!! no emulator after sdkmanager install"
    exit 2
fi

"${emulator}" -avd zox_tst -no-window -no-audio -no-boot-anim -no-snapshot -wipe-data \
    -gpu "${gpu}" -memory 2048 -cores 2 > "${out}/emulator.log" 2>&1 &
emulator_pid=$!
cleanup() {
    timeout 10 adb emu kill > /dev/null 2>&1 || true
    if kill -0 "${emulator_pid}" 2>/dev/null; then
        kill "${emulator_pid}" > /dev/null 2>&1 || true
        for ((i = 0; i < 40; i++)); do
            kill -0 "${emulator_pid}" 2>/dev/null || break
            sleep 0.25
        done
        kill -KILL "${emulator_pid}" > /dev/null 2>&1 || true
    fi
    wait "${emulator_pid}" > /dev/null 2>&1 || true
}
trap cleanup EXIT

timeout 300 adb wait-for-device
booted=0
for ((i = 0; i < 150; i++)); do
    if [[ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" == "1" ]]; then
        booted=1
        break
    fi
    if ! kill -0 "${emulator_pid}" 2>/dev/null; then
        break
    fi
    sleep 2
done
if [[ ${booted} != "1" ]]; then
    echo "!! emulator didn't boot, log [${out#${root}/}/emulator.log]"
    tail -40 "${out}/emulator.log"
    exit 1
fi
adb shell settings put global window_animation_scale 0
adb shell settings put global transition_animation_scale 0
adb shell settings put global animator_duration_scale 0
adb shell settings put global immersive_mode_confirmations confirmed
adb shell input keyevent 82
bash bsh/android/tst.sh "${apk}" "$@"
