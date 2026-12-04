#!/usr/bin/env bash

source "$(dirname "${BASH_SOURCE[0]}")/../shared/install_lib.sh"

zox_java17_find() {
    local java_bin java_major candidate
    if command -v java > /dev/null 2>&1; then
        java_bin="$(readlink -f "$(command -v java)")"
        java_major="$("${java_bin}" -version 2>&1 | sed -n 's/.*version "\([0-9]*\).*/\1/p' | head -1)"
        if [[ "${java_major}" == "17" ]]; then
            dirname "$(dirname "${java_bin}")"
            return 0
        fi
    fi
    for candidate in \
        "/usr/lib/jvm/java-17-openjdk" \
        "/usr/lib/jvm/java-17-openjdk-arm64" \
        /usr/lib/jvm/java-17-openjdk-* \
        "/usr/lib/jvm/jdk17-openjdk"
    do
        if [[ -x "${candidate}/bin/java" && -x "${candidate}/bin/javac" ]]; then
            printf '%s\n' "${candidate}"
            return 0
        fi
    done
    return 1
}

zox_java17_install() {
    zox_install_package openjdk-17-jdk-headless jdk17-openjdk java-17-openjdk-devel java-17-openjdk-devel
    zox_java17_find
}
