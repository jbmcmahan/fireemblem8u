# Fire Emblem: The Sacred Stones

[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg?style=flat-square)](http://makeapullrequest.com)

[FE Decomp Portal](https://laqieer.github.io/fe-decomp-portal/)

This is a disassembly of Fire Emblem: The Sacred Stones (U)[!]

It builds the following ROM:
* fireemblem8.gba `sha1: c25b145e37456171ada4b0d440bf88a19f4d509f`

### Quick Start

If you just want to get the repo building quickly (Ubuntu/WSL, Arch Linux, or macOS/Homebrew), drop your legally obtained ROM at the repo root as `baserom.gba` and run:

```
./scripts/quickstart.sh [--rom /path/to/baserom.gba] [--refresh-agbcc]
```

See [`docs/quickstart.md`](docs/quickstart.md) for full details, flags, and troubleshooting tips.

### Building

To build the ROM:
```bash
make fireemblem8.gba -j$(nproc)
```
To clean all build artifacts:
```bash
make clean
```
To clean all build artifacts **except** the extremely slow battle animation compression outputs:
```bash
make clean_fast
```

### Testing

Host-side unit tests live under `tests/`. Each `tests/test_*.c` is a standalone
executable that links against the vendored [Unity](https://www.throwtheswitch.org/unity)
test framework in `tests/vendor/unity/` and against the pure-logic sources in
`src/engine_mechanics/`. No GBA toolchain, `baserom.gba`, or agbcc is needed.

The primary workflow runs tests in the Docker development container (see
[`docs/docker.md`](docs/docker.md)):

```bash
docker compose run --rm fe8u test
```

You should see `== tests/build/test_dummy ==` followed by Unity's per-test
report, then `ALL TESTS PASSED`.

As an alternative, with any host C compiler available, run natively:

```bash
make test
```

To run a single test without rebuilding the others:

```bash
make test TEST=test_dummy
```

Selected test binaries are always recompiled, so header changes never leave
stale binaries behind (and binaries built on a different OS are never reused).

`make test` exits nonzero if no tests are found or a requested test does not
exist.

#### Adding a test

1. Copy `tests/test_dummy.c` to `tests/test_<thing>.c`.
2. Replace the body with your assertions. Keep your own `setUp` / `tearDown`
   as needed; both must be defined even if empty.
3. `make test` will auto-discover and run it — no central registry to edit.

#### Pure-logic rule

Tested code must be host-portable. Concretely:

- Include only `gba/types.h` (or `<stdint.h>`) from `include/`. **Never**
  `global.h`, `gba/gba.h`, `hardware.h`, register macros, IWRAM globals,
  or `extern` engine symbols.
- Pass engine state in as function parameters or structs. No reaching
  into globals.

Violating this either fails to compile on the host or silently couples
tests to engine state and is treated as a bug in the test.

Note: a future `src/engine_mechanics/*.c` module that is wired into the game
will also need to be registered in the ROM build (compiled via `Makefile`
`CFILES` and placed by `ldscript.txt`). The test harness only globs and links
the sources; ROM registration is handled separately.

### Setting up the repository manually

1. You must have a copy of the Fire Emblem: The Sacred Stones ROM named `baserom.gba` in the repository directory.
2. Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) or [GNU Arm Embedded Toolchain](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm).
```
# for Ubuntu/WSL users
apt install binutils-arm-none-eabi
```
3. Install [agbcc](https://github.com/pret/agbcc) to this project.
```
cd /path/to/agbcc
./build.sh
./install.sh /path/to/fireemblem8u
```
4. Build tools.
```
cd /path/to/fireemblem8u
./build_tools.sh
```
5. Build the project.
```
make
```
6. You will see this for success.
```
fireemblem8.gba: OK
```

Q: `fatal error: png.h: No such file or directory`

A: Install [libpng](http://www.libpng.org/pub/png/libpng.html) to build `tools/gbagfx`.

Q: `make: *** No rule to make target 'baserom.gba', needed by 'xxx'.  Stop.`

A: You must place a copy of the Fire Emblem: The Sacred Stones ROM named `baserom.gba` in the repository directory.

Q: `unrecognized option '--add-symbol'`

A: Update your devkitPro or embedded toolchain. Read [this](https://github.com/bminor/binutils-gdb/blob/3451a2d7a3501e9c3fc344cbc4950c495f30c16d/binutils/ChangeLog-2015#L120) for more info.

Q: `.dep/src/xxx.d:2: *** missing separator.  Stop.`

A: `rm -rf .dep` or disable [VSCode Extension: Makefile Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.makefile-tools) if installed.

Check [INSTALL.md](https://github.com/pret/pokeruby/blob/master/INSTALL.md) and [INSTALL.md](https://github.com/pret/pokeemerald/blob/master/INSTALL.md) if you have trouble in setting up.

Check [remove_tools](https://github.com/laqieer/fireemblem8u/tree/remove_tools) branch if you don't want to build agbcc and other tools by yourself. It uses docker to make setting up easier. Follow its [README.md](https://github.com/laqieer/fireemblem8u/blob/remove_tools/README.md) instead.
