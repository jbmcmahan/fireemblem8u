# Docker development environment

A containerized build environment for this repository that works on Apple
Silicon Macs (and any other `linux/arm64` or `linux/amd64` host) without
installing a toolchain on your machine.

The image contains everything needed to compile the ROM and run host-side
tests:

- `agbcc`, pinned to a specific `pret/agbcc` commit and prebuilt into the image
- the `arm-none-eabi` cross binutils (`cpp`, `as`, `ld`, `objcopy`, `strip`)
- the host tools (`bin2c`, `gbagfx`, `scaninc`, `aif2pcm`, `mid2agb`,
  `textencode`, `jsonproc`), built on first run
- Python 3 with Pillow and numpy for the graphics scripts
- `iconv` for the UTF-8 → CP932 conversion the Makefile performs

Your repository, build artifacts, and `baserom.gba` stay on the host via a
bind mount at `/work`. **The ROM is never baked into the image.**

## Prerequisites

- Docker Desktop (macOS/Windows) or Docker Engine (Linux), with the Compose
  plugin. On Apple Silicon the image runs natively — no emulation.
- A legally obtained copy of **Fire Emblem: The Sacred Stones (USA)** placed
  at the repo root as `baserom.gba` (needed only for ROM builds, not for
  `test` or `shell`).

## Usage

Build the image once:

```bash
docker compose build
```

Then pick a workflow:

```bash
# 1. Vanilla build: compile fireemblem8.gba and verify its SHA-1
#    against checksum.sha1 (prints "fireemblem8.gba: OK")
docker compose run --rm fe8u

# 2. Modified ROM build: compile without checksum verification
#    (for branches that intentionally change the game)
docker compose run --rm fe8u build

# 3. Host-side tests: builds the host tools and runs `make test`
#    (branches without a test target exit successfully after setup)
docker compose run --rm fe8u test

# 4. Interactive development shell (tools are set up first)
docker compose run --rm fe8u shell

# Run an arbitrary command in the shell environment, e.g.:
# (quote so $(nproc) is expanded inside the container, not on the host)
docker compose run --rm fe8u shell sh -c 'make -j"$(nproc)"'
```

Inside the container the repository is at `/work`.

## How tool caching works

Tools are installed into the repository itself (`tools/agbcc/` and the
`tools/*/` binaries, all gitignored), so incremental rebuilds are fast across
container runs. A stamp file (`.deps/.docker-tools-stamp`) records the CPU
architecture, `arm-none-eabi-gcc` version, and pinned agbcc commit:

- **Warm start** (stamp matches and the cached tools are complete — including
  `old_agbcc`, `libc.a`, and `libgcc.a`): `build_tools.sh` still runs
  incrementally, so edits to tool source files are picked up.
- **Missing or incompatible stamp**: the generated host tool binaries are
  rebuilt from scratch.
- **User-managed `tools/agbcc`** (e.g. installed by `scripts/quickstart.sh`)
  is never deleted or replaced. The entrypoint only removes an agbcc
  installation it made itself, confirmed via the ownership marker
  `tools/agbcc/.fe8u-docker`. If a user-managed installation is present and
  incomplete for the current toolchain, the setup fails with an error rather
  than overwriting your files.

To force a refresh manually, delete the stamp file:

```bash
rm .deps/.docker-tools-stamp
```

## Testing the container tooling

The entrypoint logic has a host-side regression suite that needs no Docker
daemon, toolchain, or `baserom.gba` (it runs with stubbed commands):

```bash
bash docker/tests/test_entrypoint.sh
```

## Notes for Apple Silicon / macOS

- **Bind-mount I/O is the main bottleneck.** The build produces thousands of
  small files, and macOS file sharing is slower than native Linux I/O. The
  first full build can take a while; subsequent incremental builds are much
  faster. Docker Desktop's VirtioFS file sharing (the default on Apple
  Silicon) helps considerably.
- Give Docker Desktop enough resources (Settings → Resources; 4+ GB RAM and
  several CPU cores recommended).
- `make clean_fast` removes build artifacts but keeps the extremely slow
  battle-animation compression outputs, which is useful inside the container.
- The image is pinned to `platform: linux/arm64` and will not run natively on
  Intel hosts; remove the `platform:` line from `docker-compose.yml` if you
  need an amd64 image (agbcc builds fine on both).

## Acceptance check

The environment reproduces the upstream acceptance criterion: a successful
compilation of the original game whose ROM matches the reference hash.

```bash
docker compose run --rm fe8u
# expected final output:
# fireemblem8.gba: OK
```

which runs `make fireemblem8.gba` followed by `sha1sum -c checksum.sha1`
(via `make compare`). The expected SHA-1 is
`c25b145e37456171ada4b0d440bf88a19f4d509f`.