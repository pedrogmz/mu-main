#!/usr/bin/env bash
# Copies the staged web client (open-mu-browser-proxy/public: page files,
# Main.*, assets/ buckets) into the folder the development proxy serves.
#
#   scripts/publish-wasm-dev.sh [SOURCE_PUBLIC] [DEST]
#
# DEST defaults to $WASM_CLIENT_DIR, else /wasm-client. In the Coolify dev setup
# that folder is a host directory mounted in both the claude-docker container
# (read-write) and the kryonmu-dev proxy (read-only, with WEB_PUBLIC_DIR
# pointing at it), so the proxy serves the new client on the next page load,
# without rebuilding its image or restarting it.
#
# Only changed files are copied (compared by size and content), each through a
# temporary file and a rename so the proxy never serves half a file. Order:
# data buckets and big binaries first, then Main.js / Main.data.js / pages, and
# assets/data-manifest.json last, so a page loaded mid-publish sees either the
# old manifest or a complete new set. Files no longer in SOURCE are removed.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
src="${1:-$(dirname "$repo_root")/open-mu-browser-proxy/public}"
dest="${2:-${WASM_CLIENT_DIR:-/wasm-client}}"
src="$(cd "$src" && pwd)"

if [ ! -d "$dest" ] || [ ! -w "$dest" ]; then
    cat >&2 <<EOF
$dest does not exist or is not writable by $(id -un) ($(id -u):$(id -g)).
It must be the folder shared with the dev proxy. On the Docker host, once:
  mkdir -p /data/kryonmu-dev/wasm-client && chown 1000:1000 /data/kryonmu-dev/wasm-client
and mount it in this container at $dest (see claude-docker docker-compose.coolify.yml).
EOF
    exit 1
fi
if [ ! -f "$src/Main.wasm" ] || [ ! -f "$src/assets/data-manifest.json" ]; then
    echo "$src has no built client (Main.wasm, assets/data-manifest.json): run scripts/build-wasm.sh first." >&2
    exit 1
fi

copied=0
skipped=0
copy_one() {
    local rel="$1" from="$src/$1" to="$dest/$1"
    if [ -f "$to" ] && [ "$(stat -c %s "$from")" = "$(stat -c %s "$to")" ] && cmp -s "$from" "$to"; then
        skipped=$((skipped + 1))
        return
    fi
    mkdir -p "$(dirname "$to")"
    cp "$from" "$to.publish-tmp"
    mv -f "$to.publish-tmp" "$to"
    copied=$((copied + 1))
    echo "  $rel"
}

cd "$src"
manifest="assets/data-manifest.json"
late_re='^(Main\.js|Main\.data\.js|[^/]+\.html)$'
mapfile -t all < <(find . -type f ! -name '*.publish-tmp' -printf '%P\n' | sort)

echo "Publishing $src -> $dest"
for rel in "${all[@]}"; do
    [ "$rel" = "$manifest" ] && continue
    [[ "$rel" =~ $late_re ]] && continue
    copy_one "$rel"
done
for rel in "${all[@]}"; do
    [[ "$rel" =~ $late_re ]] && copy_one "$rel"
done
copy_one "$manifest"

# Remove what the source no longer has (old buckets, leftovers).
removed=0
declare -A keep=()
for rel in "${all[@]}"; do keep["$rel"]=1; done
while IFS= read -r rel; do
    if [ -z "${keep[$rel]:-}" ]; then
        rm -f "$dest/$rel"
        removed=$((removed + 1))
        echo "  removed $rel"
    fi
done < <(cd "$dest" && find . -type f -printf '%P\n')
find "$dest" -mindepth 1 -type d -empty -delete

printf '\033[32mPublished: %d copied, %d unchanged, %d removed.\033[0m\n' "$copied" "$skipped" "$removed"
