#!/usr/bin/env bash
# Linux counterpart of build-wasm.ps1, for the claude-docker container (and any
# Linux box): compiles the WASM client and stages it in
# ../open-mu-browser-proxy/public, like the PowerShell script does on Windows.
#
#   scripts/build-wasm.sh              # compile + Main.data + data buckets
#   scripts/build-wasm.sh --data-only  # only repack Data/ and fonts/ buckets
#   scripts/build-wasm.sh --publish    # then copy public/ to the dev proxy
#                                      # (scripts/publish-wasm-dev.sh)
#
# Missing tools (CMake, Ninja, emsdk) are downloaded once into $MU_TOOLS_DIR
# (default: ../.tools next to this checkout, which survives container rebuilds
# because it lives in the /workspace volume). Nothing is installed system-wide.
#
# Environment overrides:
#   MU_TOOLS_DIR     where the tools live            (default ../.tools)
#   EMSDK_VERSION    emsdk version to install        (default 6.0.13, the version the dev client was built with)
#   MU_WASM_BUILD    build directory                 (default out/build/wasm-linux)
#   MU_PROXY_PUBLIC  staging folder (proxy public/)  (default ../open-mu-browser-proxy/public)
#   MU_PRIVATE_DATA  extra Data/ packed with src/bin/Data
#                    (default ../kryon-client-private-data/Data, if it exists)
set -euo pipefail

CMAKE_VERSION=3.31.5
NINJA_VERSION=1.12.1
: "${EMSDK_VERSION:=6.0.13}"

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
workspace="$(dirname "$repo_root")"
tools="${MU_TOOLS_DIR:-$workspace/.tools}"
build_dir="${MU_WASM_BUILD:-$repo_root/out/build/wasm-linux}"
stack_public="${MU_PROXY_PUBLIC:-$workspace/open-mu-browser-proxy/public}"
private_data="${MU_PRIVATE_DATA:-$workspace/kryon-client-private-data/Data}"

data_only=0
publish=0
reconfigure=0
for arg in "$@"; do
    case "$arg" in
        --data-only) data_only=1 ;;
        --publish) publish=1 ;;
        --reconfigure) reconfigure=1 ;;
        -h|--help) sed -n '2,22p' "$0"; exit 0 ;;
        *) echo "Unknown argument: $arg" >&2; exit 2 ;;
    esac
done

step() { printf '\n\033[36m=== %s ===\033[0m\n' "$*"; }
ok()   { printf '\033[32m%s\033[0m\n' "$*"; }

# ---------------------------------------------------------------- tools ----
ensure_cmake() {
    local dir="$tools/cmake-$CMAKE_VERSION-linux-x86_64"
    if [ ! -x "$dir/bin/cmake" ]; then
        step "Downloading CMake $CMAKE_VERSION"
        mkdir -p "$tools"
        curl -fsSL "https://github.com/Kitware/CMake/releases/download/v$CMAKE_VERSION/cmake-$CMAKE_VERSION-linux-x86_64.tar.gz" \
            | tar -xz -C "$tools"
    fi
    PATH="$dir/bin:$PATH"
}

ensure_ninja() {
    local dir="$tools/ninja-$NINJA_VERSION"
    if [ ! -x "$dir/ninja" ]; then
        step "Downloading Ninja $NINJA_VERSION"
        mkdir -p "$dir"
        local zip="$dir/ninja-linux.zip"
        curl -fsSL -o "$zip" "https://github.com/ninja-build/ninja/releases/download/v$NINJA_VERSION/ninja-linux.zip"
        python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$zip" "$dir"
        chmod +x "$dir/ninja"
        rm -f "$zip"
    fi
    PATH="$dir:$PATH"
}

# emsdk ships .tar.xz archives and tar runs `xz -d` to read them. The
# container has no xz binary, so a stand-in built on Python's lzma module is
# put on PATH (decompression to stdout is all tar needs).
ensure_xz() {
    command -v xz >/dev/null && return
    local bin="$tools/bin"
    if [ ! -x "$bin/xz" ]; then
        mkdir -p "$bin"
        cat > "$bin/xz" <<'EOF'
#!/usr/bin/env python3
# Minimal xz stand-in for tar: decompresses stdin (or the files given) to stdout.
import lzma, shutil, sys
args = [a for a in sys.argv[1:] if not a.startswith("-")]
if not any(a in ("-d", "--decompress", "-dc", "-cd") for a in sys.argv[1:]):
    sys.exit("xz stand-in: only decompression is supported")
out = sys.stdout.buffer
for src in args or [None]:
    with lzma.open(src if src else sys.stdin.buffer) as f:
        shutil.copyfileobj(f, out, 1 << 20)
EOF
        chmod +x "$bin/xz"
    fi
    PATH="$bin:$PATH"
}

ensure_emsdk() {
    ensure_xz
    local dir="$tools/emsdk"
    if [ ! -d "$dir/.git" ]; then
        step "Cloning emsdk"
        git clone -q https://github.com/emscripten-core/emsdk.git "$dir"
    fi
    local marker="$dir/.mu-active-version"
    if [ "$(cat "$marker" 2>/dev/null)" != "$EMSDK_VERSION" ]; then
        step "Installing emsdk $EMSDK_VERSION"
        git -C "$dir" pull -q --ff-only || true
        "$dir/emsdk" install "$EMSDK_VERSION"
        "$dir/emsdk" activate "$EMSDK_VERSION" >/dev/null
        echo "$EMSDK_VERSION" > "$marker"
    fi
    # emsdk_env.sh prints its PATH changes; keep the output quiet.
    # shellcheck disable=SC1091
    EMSDK_QUIET=1 source "$dir/emsdk_env.sh" >/dev/null
    export EMSDK="$dir"
}

# ---------------------------------------------------------------- build ----
cd "$repo_root"

if [ "$data_only" = 0 ]; then
    ensure_cmake
    ensure_ninja
    ensure_emsdk

    if [ "$reconfigure" = 1 ] || [ ! -f "$build_dir/build.ninja" ]; then
        step "Configuring $build_dir (preset wasm-web)"
        cmake --preset wasm-web -B "$build_dir"
    fi

    # The build runs tools/ResxGen (net9.0); the container only has the .NET 10
    # runtime, so let it roll forward to the newest major version.
    export DOTNET_ROLL_FORWARD="${DOTNET_ROLL_FORWARD:-Major}"

    step "Compiling MuMain to WebAssembly"
    ninja -C "$build_dir" Main
    ok "=== Compilation Successful ==="

    # Main.data only holds the build-generated files (shaders and the
    # config.ini.template that seeds config.ini); Data/ and fonts/ go to the
    # content-addressed buckets below.
    step "Packaging Main.data (shaders, config.ini.template)"
    python3 "$EMSDK/upstream/emscripten/tools/file_packager.py" "$build_dir/src/Main.data" \
        --preload "$build_dir/shaders@shaders" \
        --preload "$build_dir/src/config.ini.template@config.ini.template" \
        --js-output="$build_dir/src/Main.data.js"
else
    printf '\033[33m=== --data-only: skipping compilation and Main.data ===\033[0m\n'
fi

# --------------------------------------------------------------- deploy ----
if [ ! -d "$stack_public" ]; then
    echo "Proxy public directory not found at $stack_public" >&2
    exit 1
fi

step "Packaging data buckets (Data, fonts) into $stack_public/assets"
sources=(--add "src/bin/Data@/Data" --add "src/bin/fonts@/fonts")
if [ -d "$private_data" ]; then
    echo "Adding the private data in $private_data"
    sources+=(--add "$private_data@/Data")
fi
node "$(dirname "$stack_public")/scripts/build-data-buckets.js" --out "$stack_public/assets" "${sources[@]}"

if [ "$data_only" = 0 ]; then
    for f in Main.wasm Main.js Main.data.js Main.data; do
        cp -f "$build_dir/src/$f" "$stack_public/$f"
    done
fi
ok "Staged in $stack_public"

if [ "$publish" = 1 ]; then
    "$repo_root/scripts/publish-wasm-dev.sh" "$stack_public"
fi
