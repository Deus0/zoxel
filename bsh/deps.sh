#!/usr/bin/env bash
set -euo pipefail
# apt packages for ubuntu builds, one per line, shared by bsh/docker.sh and .github/workflows/build.yml
#   bash bsh/deps.sh            linux x64
#   bash bsh/deps.sh --windows  adds mingw for windows cross builds, zstd for msys2 packages (windows vulkan)
#   bash bsh/deps.sh --android  adds jdk 17 for gradle (bsh/android/prepare.sh gets the sdk, ndk and gradle)
#   bash bsh/deps.sh --vulkan   adds vulkan's loader and shaderc (build.sh --vulkan)
#   bash bsh/deps.sh --web      adds python, git and xz for emscripten's sdk (bsh/web.sh), venv for bsh/web_tst.sh
#   bash bsh/deps.sh --tests    adds mesa's software rendering (llvmpipe egl and gles, lavapipe) and procps, for bsh/tst.sh

# build tools, curl/unzip/patch for bsh/flecs.sh and bsh/libs-download.sh
packages=(build-essential cmake zip unzip curl patch pkg-config python3)
# opengl
packages+=(libgl1-mesa-dev)
# x11 windowing
packages+=(libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev)
# wayland windowing
packages+=(libwayland-dev libxkbcommon-dev)
# alsa audio
packages+=(libasound2-dev)
# windows cross compiler
[[ " $* " == *" --windows "* ]] && packages+=(mingw-w64 zstd)
# vulkan: the loader's headers, shaderc (it brings glslang and spirv-tools)
[[ " $* " == *" --vulkan "* ]] && packages+=(libvulkan-dev libshaderc-dev)
# web: emsdk is python, cloned with git, its downloads are .tar.xz; playwright (web_tst.sh) in a venv
[[ " $* " == *" --web "* ]] && packages+=(python3 python3-venv git xz-utils)
# tests: mesa in software, egl through glvnd (tst.sh points it at 50_mesa.json), pgrep to find the game's pid
[[ " $* " == *" --tests "* ]] && packages+=(libegl1 libegl-mesa0 libgles2 libgl1-mesa-dri mesa-vulkan-drivers procps)
# android, gradle needs jdk 17
[[ " $* " == *" --android "* ]] && packages+=(openjdk-17-jdk-headless)

printf '%s\n' "${packages[@]}"
