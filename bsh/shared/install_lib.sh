#!/usr/bin/env bash

zox_as_root() {
    if [[ ${EUID} -eq 0 ]]; then
        "$@"
    else
        sudo "$@"
    fi
}

zox_install_package() {
    local apt_package="$1" pacman_package="$2" dnf_package="$3" zypper_package="$4"
    if command -v apt-get > /dev/null 2>&1; then
        zox_as_root apt-get update
        zox_as_root apt-get install -y "${apt_package}"
    elif command -v pacman > /dev/null 2>&1; then
        zox_as_root pacman -S --needed "${pacman_package}"
    elif command -v dnf > /dev/null 2>&1; then
        zox_as_root dnf install -y "${dnf_package}"
    elif command -v yum > /dev/null 2>&1; then
        zox_as_root yum install -y "${dnf_package}"
    elif command -v zypper > /dev/null 2>&1; then
        zox_as_root zypper --non-interactive install "${zypper_package}"
    else
        echo "ERROR: no supported package manager (apt-get, pacman, dnf, yum or zypper)." >&2
        return 1
    fi
}
