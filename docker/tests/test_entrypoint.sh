#!/usr/bin/env bash
#
# Regression tests for docker/entrypoint.sh.
#
# These run entirely on the host with stubbed toolchain commands, so no
# Docker daemon, compiler toolchain, or baserom.gba is required:
#
#   bash docker/tests/test_entrypoint.sh

set -u

ENTRYPOINT="$(cd "$(dirname "$0")/.." && pwd)/entrypoint.sh"
REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PASS=0
FAIL=0

log_result() {
    if [[ $1 -eq 0 ]]; then
        PASS=$((PASS + 1))
        echo "PASS: $2"
    else
        FAIL=$((FAIL + 1))
        echo "FAIL: $2"
    fi
}

assert() { # assert <description> <condition-exit-code>
    log_result "$2" "$1"
}

# ---------------------------------------------------------------- setup ----
setup_sandbox() {
    SANDBOX="$(mktemp -d)"
    STUBS="$SANDBOX/stubs"
    PREFIX="$SANDBOX/agbcc-prefix"
    mkdir -p "$STUBS" "$PREFIX/bin" "$PREFIX/lib" "$PREFIX/include"

    # Fake prebuilt agbcc satisfying AGBCC_REQUIRED.
    for b in agbcc old_agbcc agbcc_arm; do
        printf '#!/bin/sh\n' > "$PREFIX/bin/$b"
        chmod +x "$PREFIX/bin/$b"
    done
    printf 'stub libc\n' > "$PREFIX/lib/libc.a"
    printf 'stub libgcc\n' > "$PREFIX/lib/libgcc.a"
    printf '/* stdio */\n' > "$PREFIX/include/stdio.h"
    printf 'docker-prefix-marker\n' > "$PREFIX/MARKER"

    # Stubbed toolchain commands.
    cat > "$STUBS/arm-none-eabi-gcc" <<'EOF'
#!/bin/sh
[ "$1" = "-dumpversion" ] && echo 13.2.1 && exit 0
exit 0
EOF
    # Stubbed make: logs invocations and simulates build_tools.sh outputs.
    cat > "$STUBS/make" <<'EOF'
#!/bin/sh
echo "make $*" >> "$FE8U_PROJECT_DIR/make.log"
case "$*" in
    *clean*) rm -f "${FE8U_PROJECT_DIR}"/tools/*/{bin2c,gbagfx,scaninc,aif2pcm,mid2agb,textencode,jsonproc} ;;
    *) for t in bin2c/bin2c gbagfx/gbagfx scaninc/scaninc aif2pcm/aif2pcm \
                   mid2agb/mid2agb textencode/textencode jsonproc/jsonproc; do
           mkdir -p "$FE8U_PROJECT_DIR/tools/$(dirname "$t")"
           printf '#!/bin/sh\n' > "$FE8U_PROJECT_DIR/tools/$t"
           chmod +x "$FE8U_PROJECT_DIR/tools/$t"
       done ;;
esac
exit 0
EOF
    chmod +x "$STUBS/arm-none-eabi-gcc" "$STUBS/make"

    # Minimal repo: real build_tools.sh (invoked by the entrypoint) and a
    # stub Makefile (no `test:` target by default).
    printf 'all:\n\t@echo build\n' > "$SANDBOX/Makefile"
    cp "$REPO_ROOT/build_tools.sh" "$SANDBOX/build_tools.sh"
    chmod +x "$SANDBOX/build_tools.sh"
}

# Fake user-managed agbcc (no Docker ownership marker).
install_user_agbcc() {
    rm -rf "$SANDBOX/tools/agbcc"
    mkdir -p "$SANDBOX/tools/agbcc/bin" "$SANDBOX/tools/agbcc/lib" "$SANDBOX/tools/agbcc/include"
    for b in agbcc old_agbcc; do
        printf '#!/bin/sh\n' > "$SANDBOX/tools/agbcc/bin/$b"
        chmod +x "$SANDBOX/tools/agbcc/bin/$b"
    done
    printf 'stub libc\n' > "$SANDBOX/tools/agbcc/lib/libc.a"
    printf 'stub libgcc\n' > "$SANDBOX/tools/agbcc/lib/libgcc.a"
    printf '/* stdio */\n' > "$SANDBOX/tools/agbcc/include/stdio.h"
    printf 'user-install-marker\n' > "$SANDBOX/tools/agbcc/USER_FILE"
}

run() {
    PATH="$STUBS:$PATH" \
    FE8U_PROJECT_DIR="$SANDBOX" \
    FE8U_AGBCC_PREFIX="$PREFIX" \
    AGBCC_COMMIT="da598c1d918402c42c0c0d7128ba14567f3175e9" \
    "$ENTRYPOINT" "$@"
}

make_log_count() { grep -c "make_tools" "$SANDBOX/make.log" 2>/dev/null || true; }

setup_sandbox

# ------------------------------------------------------- Test 1: cold ------
run test > "$SANDBOX/out.log" 2>&1
rc=$?
assert "cold setup exits 0" "$([[ $rc -eq 0 ]] && echo 0 || echo 1)"
[[ -f "$SANDBOX/tools/agbcc/.fe8u-docker" ]]
assert "cold setup writes Docker ownership marker for agbcc" $?
[[ -f "$SANDBOX/.deps/.docker-tools-stamp" ]]
assert "cold setup writes cache stamp" $?

# --------------------------------------- Test 2: warm start is incremental --
before="$(make_log_count)"
run test > "$SANDBOX/out.log" 2>&1
rc=$?
after="$(make_log_count)"
assert "warm start exits 0" "$([[ $rc -eq 0 ]] && echo 0 || echo 1)"
[[ "$after" -eq $((before + 1)) ]]
assert "warm start still runs build_tools.sh incrementally (one extra make_tools invocation)" $?
grep -q "Cached tools up to date" "$SANDBOX/out.log"
assert "warm start reports cache hit" $?

# ------------------- Test 3: missing old_agbcc invalidates the cache --------
rm "$SANDBOX/tools/agbcc/bin/old_agbcc"
run test > "$SANDBOX/out.log" 2>&1
grep -q "Installing agbcc" "$SANDBOX/out.log"
assert "missing old_agbcc triggers agbcc reinstall (not a cache hit)" $?

# --------------------------- Test 4: missing lib/libc.a invalidates cache ---
rm "$SANDBOX/tools/agbcc/lib/libc.a"
run test > "$SANDBOX/out.log" 2>&1
grep -q "Installing agbcc" "$SANDBOX/out.log"
assert "missing lib/libc.a triggers agbcc reinstall (not a cache hit)" $?
run test > /dev/null 2>&1  # restore a complete state for later tests

# -------------- Test 5: Docker-owned agbcc is replaced on toolchain change --
echo "x86_64 gcc-arm-none-eabi-99 agbcc-old" > "$SANDBOX/.deps/.docker-tools-stamp"
run test > "$SANDBOX/out.log" 2>&1
grep -q "Toolchain changed" "$SANDBOX/out.log" \
    && [[ -f "$SANDBOX/tools/agbcc/.fe8u-docker" ]] \
    && grep -q "docker-prefix-marker" "$SANDBOX/tools/agbcc/MARKER"
assert "Docker-owned agbcc is replaced when the toolchain changes" $?

# --------- Test 6: user-managed agbcc survives a toolchain change -----------
install_user_agbcc
echo "x86_64 gcc-arm-none-eabi-99 agbcc-old" > "$SANDBOX/.deps/.docker-tools-stamp"
printf 'SENTINEL\n' > "$SANDBOX/tools/bin2c/bin2c"  # stale generated tool
chmod +x "$SANDBOX/tools/bin2c/bin2c"
run test > "$SANDBOX/out.log" 2>&1
rc=$?
grep -q "Preserving existing user-managed agbcc" "$SANDBOX/out.log"
assert "user-managed agbcc is preserved on toolchain change" $?
[[ -f "$SANDBOX/tools/agbcc/USER_FILE" ]]
assert "user-managed agbcc contents are untouched" $?
[[ ! -f "$SANDBOX/tools/agbcc/.fe8u-docker" ]]
assert "Docker does not claim ownership of a user-managed agbcc" $?
if ! grep -q "SENTINEL" "$SANDBOX/tools/bin2c/bin2c"; then
    log_result 0 "generated host tools are force-rebuilt on toolchain change"
else
    log_result 1 "generated host tools are force-rebuilt on toolchain change"
fi

# -------- Test 7: missing stamp force-rebuilds generated host tools ---------
rm -f "$SANDBOX/.deps/.docker-tools-stamp"
printf 'SENTINEL\n' > "$SANDBOX/tools/gbagfx/gbagfx"
chmod +x "$SANDBOX/tools/gbagfx/gbagfx"
run test > "$SANDBOX/out.log" 2>&1
rc=$?
grep -q "No tool cache stamp" "$SANDBOX/out.log"
assert "missing stamp is detected" $?
if [[ $rc -eq 0 ]] && ! grep -q "SENTINEL" "$SANDBOX/tools/gbagfx/gbagfx"; then
    log_result 0 "missing stamp force-rebuilds generated host tools (stale binary replaced)"
else
    log_result 1 "missing stamp force-rebuilds generated host tools (stale binary replaced)"
fi

# --------------- Test 8: user-managed agbcc alone is never deleted ----------
rm -rf "$SANDBOX/tools/agbcc"
install_user_agbcc
run test > "$SANDBOX/out.log" 2>&1
[[ -f "$SANDBOX/tools/agbcc/USER_FILE" ]] && [[ ! -f "$SANDBOX/tools/agbcc/.fe8u-docker" ]]
assert "user-managed agbcc is preserved on a warm-looking run too" $?

# ------------------------------------------------- Test 9: baserom guards ---
run vanilla > "$SANDBOX/out.log" 2>&1
rc=$?
[[ $rc -eq 1 ]] && grep -q "baserom.gba not found" "$SANDBOX/out.log"
assert "vanilla refuses to run without baserom.gba" $?
run build > "$SANDBOX/out.log" 2>&1
rc=$?
[[ $rc -eq 1 ]] && grep -q "baserom.gba not found" "$SANDBOX/out.log"
assert "build refuses to run without baserom.gba" $?
run shell sh -c 'exit 0' > "$SANDBOX/out.log" 2>&1
assert "shell passthrough works without baserom.gba" $?

# ---------------------------------------------------------------- summary ---
echo
echo "passed: $PASS, failed: $FAIL"
[[ $FAIL -eq 0 ]]