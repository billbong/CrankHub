#!/usr/bin/env bash
# Source this file in a Linux x86_64 shell from the repo root.
crankhub_setup() {
    local root="${CRANKHUB_DEPS:-$PWD/../crankhub-deps}"
    local sdk=PlaydateSDK-3.1.2 lua=lua-5.4.8
    mkdir -p "$root" || return 1
    root=$(cd "$root" && pwd -P) || return 1
    if [[ "$root" == *" "* ]]; then echo "Use a dependency path without spaces" >&2; return 1; fi
    if [[ ! -x "$root/$sdk/bin/pdc" && "${PLAYDATE_SDK_LICENSE_ACCEPTED:-}" != yes ]]; then
        echo 'Review https://play.date/dev/sdk-license/ before downloading. If accepted, export PLAYDATE_SDK_LICENSE_ACCEPTED=yes.' >&2
        return 1
    fi
    (
        set -eu
        cd "$root" || exit 1
        fetch() {
            local url=$1 hash=$2 file=${1##*/}
            if [[ ! -f "$file" ]]; then
                curl --fail --location --retry 2 --proto '=https' "$url" -o "$file.part" || exit 1
                mv "$file.part" "$file"
            fi
            echo "$hash  $file" | sha256sum --check - || exit 1
            tar xzf "$file" || exit 1
        }
        if [[ ! -x "$sdk/bin/pdc" ]]; then
            fetch "https://download.panic.com/playdate_sdk/Linux/$sdk.tar.gz" 7e3d912611e82f79007afd2a3a9e68a19c8bfc7025b5f761805f21368470d793
        fi
        if [[ ! -f "$lua/src/lua.h" ]]; then
            fetch "https://www.lua.org/ftp/$lua.tar.gz" 4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae
        fi
        make -C "$lua/src" liblua.a
        "$sdk/bin/pdc" --version
    )
    local status=$?
    if (( status != 0 )); then return "$status"; fi
    export PLAYDATE_SDK_PATH="$root/$sdk"
    export LUA_SRC="$root/$lua/src"
    export LUA_CFLAGS="-I$LUA_SRC"
    export LUA_LIBS="$LUA_SRC/liblua.a -lm"
}
crankhub_setup
