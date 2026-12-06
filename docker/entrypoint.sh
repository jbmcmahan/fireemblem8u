#!/usr/bin/env bash
#
# Entrypoint for the Fire Emblem 8U development container.
#
# Workflows:
#   fe8u-entrypoint vanilla   Build fireemblem8.gba and verify its SHA-1
#                             against checksum.sha1 (requires baserom.gba).
#   fe8u-entrypoint build     Build fireemblem8.gba without checksum
#                             verification (requires baserom.gba).
#   fe8u-entrypoint test      Set up host tools and run `make test` if this
#                             branch defines a test target (no baserom needed).
#   fe8u-entrypoint shell     Interactive development shell; an optional
#                             command may be given instead (no baserom needed).
#
# baserom.gba lives in the bind-mounted repo and is intentionally never part
# of the image.

set -euo pipefail

PROJECT_DIR="${FE8U_PROJECT_DIR:-/work}"
AGBCC_PREFIX="${FE8U_AGBCC_PREFIX:-/opt/agbcc}"
STAMP_FILE="$PROJECT_DIR/.deps/.docker-tools-stamp"

# Host tools produced by build_tools.sh, relative to tools/.
HOST_TOOLS=(
    bin2c/bin2c
    gbagfx/gbagfx
    scaninc/scaninc
    aif2pcm/aif2pcm
    mid2agb/mid2agb
    textencode/textencode
    jsonproc/jsonproc
)

# Files a complete agbcc installation must provide. The Makefile builds
# with both agbcc and old_agbcc (CC1/CC1_OLD) and links libc.a/libgcc.a.
AGBCC_REQUIRED=(
    bin/agbcc
    bin/old_agbcc
    lib/libc.a
    lib/libgcc.a
)

# Marker proving tools/agbcc was installed by this entrypoint (Docker).
# Only Docker-owned installations are ever deleted or replaced; a
# user-managed tools/agbcc (e.g. installed by scripts/quickstart.sh)
# is preserved.
AGBCC_OWNER_MARKER="tools/agbcc/.fe8u-docker"

log() { echo "[fe8u] $*"; }
die() { echo "[fe8u] error: $*" >&2; exit 1; }

# Signature of the active toolchain. A change of CPU architecture, cross
# toolchain version, or pinned agbcc commit invalidates cached tools that
# were built inside the repo (e.g. copied from a host macOS checkout or a
# previous image), forcing a refresh.
tool_signature() {
    local gcc_version
    gcc_version="$(arm-none-eabi-gcc -dumpversion 2>/dev/null || echo none)"
    echo "$(uname -m) gcc-arm-none-eabi-${gcc_version} agbcc-${AGBCC_COMMIT:-unknown}"
}

agbcc_docker_owned() {
    [[ -f "$PROJECT_DIR/$AGBCC_OWNER_MARKER" ]]
}

tools_present() {
    local f tool
    for f in "${AGBCC_REQUIRED[@]}"; do
        [[ -s "$PROJECT_DIR/tools/agbcc/$f" ]] || return 1
    done
    [[ -d "$PROJECT_DIR/tools/agbcc/include" ]] || return 1
    for tool in "${HOST_TOOLS[@]}"; do
        [[ -x "$PROJECT_DIR/tools/$tool" ]] || return 1
    done
    return 0
}

# Host tool binaries are gitignored build outputs (not installations), so
# they are always safe to rebuild. Delete them so build_tools.sh's
# incremental make regenerates them from scratch.
force_rebuild_host_tools() {
    local tool
    for tool in "${HOST_TOOLS[@]}"; do
        rm -f "$PROJECT_DIR/tools/$tool"
    done
}

setup_tools() {
    local signature stamp
    signature="$(tool_signature)"
    stamp="$(cat "$STAMP_FILE" 2>/dev/null || true)"

    if [[ "$stamp" == "$signature" ]] && tools_present; then
        log "Cached tools up to date (${signature})"
        # Still run build_tools.sh incrementally so edits to tool source
        # files are picked up on warm starts.
        (cd "$PROJECT_DIR" && ./build_tools.sh)
        return 0
    fi

    if [[ -z "$stamp" || "$stamp" != "$signature" ]]; then
        if [[ -n "$stamp" ]]; then
            log "Toolchain changed (${stamp} -> ${signature}); force-rebuilding generated host tools"
        else
            log "No tool cache stamp found; force-rebuilding generated host tools"
        fi
        force_rebuild_host_tools
    fi

    if [[ -d "$PROJECT_DIR/tools/agbcc" ]] && ! agbcc_docker_owned; then
        log "Preserving existing user-managed agbcc installation at tools/agbcc"
    else
        command -v arm-none-eabi-gcc >/dev/null 2>&1 \
            || die "arm-none-eabi-gcc not found; run inside the dev container"
        [[ -d "$AGBCC_PREFIX" ]] || die "prebuilt agbcc not found at $AGBCC_PREFIX"

        # Safe to remove: either absent, or previously installed by Docker
        # (confirmed via the ownership marker).
        log "Installing agbcc into tools/agbcc"
        mkdir -p "$PROJECT_DIR/tools"
        rm -rf "$PROJECT_DIR/tools/agbcc"
        cp -a "$AGBCC_PREFIX" "$PROJECT_DIR/tools/agbcc"
        echo "$signature" > "$PROJECT_DIR/$AGBCC_OWNER_MARKER"
    fi

    log "Building host tools"
    (cd "$PROJECT_DIR" && ./build_tools.sh)

    tools_present || die "tool setup incomplete; see messages above"
    mkdir -p "$PROJECT_DIR/.deps"
    echo "$signature" > "$STAMP_FILE"
    log "Tools ready (${signature})"
}

require_baserom() {
    [[ -f "$PROJECT_DIR/baserom.gba" ]] || die "baserom.gba not found in $PROJECT_DIR. Place a legally obtained copy of Fire Emblem: The Sacred Stones (USA) there. The ROM is intentionally kept out of the Docker image."
}

cmd_vanilla() {
    require_baserom
    setup_tools
    (cd "$PROJECT_DIR" && make fireemblem8.gba -j"$(nproc)")
    log "Verifying ROM checksum"
    (cd "$PROJECT_DIR" && make compare)
}

cmd_build() {
    require_baserom
    setup_tools
    (cd "$PROJECT_DIR" && make fireemblem8.gba -j"$(nproc)")
    log "Build complete (checksum not verified; modified branches may differ from checksum.sha1)"
}

cmd_test() {
    setup_tools
    if grep -qE '^test:' "$PROJECT_DIR/Makefile"; then
        (cd "$PROJECT_DIR" && make test)
    else
        log "No 'test' target in the Makefile on this branch; nothing to run."
        log "Host tools (including tools/scaninc/scaninc) are built and ready."
    fi
}

cmd_shell() {
    setup_tools
    if [[ $# -gt 0 ]]; then
        exec "$@"
    fi
    exec /bin/bash
}

main() {
    local cmd="${1:-}"
    [[ $# -eq 0 ]] || shift
    [[ -f "$PROJECT_DIR/Makefile" ]] \
        || die "$PROJECT_DIR does not look like the fireemblem8u repository"
    case "$cmd" in
        vanilla) cmd_vanilla "$@" ;;
        build)   cmd_build "$@" ;;
        test)    cmd_test "$@" ;;
        shell)   cmd_shell "$@" ;;
        *)
            echo "Usage: fe8u-entrypoint {vanilla|build|test|shell} [command...]" >&2
            exit 64
            ;;
    esac
}

main "$@"