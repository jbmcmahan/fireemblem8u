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

## Skill test hacks

`SKILL_TEST_HACK` selects the skill catalog compiled into the ROM. Each
configuration below produces `fireemblem8.gba`:

```bash
docker compose run --rm fe8u build

docker compose run --rm -e SKILL_TEST_HACK=1 fe8u build

docker compose run --rm -e SKILL_TEST_HACK=curious-dance fe8u build
```

`SKILL_TEST_HACK` unset or `0` uses the default empty catalog. `1` grants
Seth Blood Fury and has no phase-start effect. `curious-dance` grants
Curious Dance (skill ID 2) to Eirika by character and to Clerics by class:
10% of each recipient's effective maximum HP (rounded down), Manhattan
range 1 to 2 tiles, every eligible wounded ally within range of any owner
is healed, and when several owners are in range of the same ally the
highest-value offer wins (one heal per recipient per phase start). Blood
Fury is not enabled in the Curious Dance build. Any other value is
rejected by the `Makefile` with an error. Switching configurations
rebuilds the affected object through the `.dep/skill_hack.flags` stamp, so
no clean build is needed between configurations.

### Curious Dance playtest

Phase-start healing runs in `gProc_BMapMain` after the phase intro, turn
tick, status decay display, and terrain healing, and before the phase's
units can act. HP is resolved first and the native healing animation is
then displayed once for each recipient that actually gained HP. Rounding
down and the highest-value overlap policy are project decisions for this
fork; the original Engage behaviour is unconfirmed here.

Checks below are separated by verification status. "Verified in mGBA"
marks behaviour observed in the emulator during earlier playtest passes;
no emulator was run while this section was last edited. "Expected"
marks behaviour derived from the chapter and event data and the
phase-start code, covered by the host test suite, and not replayed in an
emulator.

Setup notes: jumping to Chapters 2 and 5 and the recipients' wounded HP
values were set with temporary emulator memory edits. Starting positions
and classes came from the game itself, so no scenario required moving a
unit or changing a class to set it up; Natasha is a Cleric in her base
class. The Prologue needs no memory edits at all: its opening event on
Hard difficulty places the units and wounds Seth.

#### Prologue: first heals (verified in mGBA)

Build the `curious-dance` configuration, start a fresh new game on Hard
so the Prologue takes the non-tutorial path, and load `fireemblem8.gba`
in an emulator. The opening event places Eirika at (4, 5) and Seth at
(4, 4) with 13/30 HP, one tile apart. Seth's level-1 maximum is 30 HP,
so 10% of that rounded down is 3 HP. With no additional damage or other
healing:

- Seth heals 13 to 16 HP on the first player phase, 16 to 19 on the
  second, and 19 to 22 on the third, one healing animation per heal,
  each before any player action. (Verified in mGBA.)
- Moving Eirika to (6, 5), three tiles from Seth, means the next player
  phase produces no heal and no animation. (Verified in mGBA.)
- Suspending and resuming after the first heal keeps Seth at 16 HP with
  no re-heal on resume. (Verified in mGBA.)
- With `SKILL_TEST_HACK` unset (default catalog) or `1` (Blood Fury),
  Seth stays at 13 HP across the first two player phases. (Verified in mGBA.)

#### Chapter 2: multiple recipients (verified in mGBA with memory adjustments)

Jump to Chapter 2 with a memory edit and set the wounded HP values with
further memory edits; the game supplies the starting positions and
classes. Eirika stands at (2, 2), Franz at (1, 1) with 10/20 HP,
Moulder at (3, 3) with 10/20 HP, and Seth at (0, 1) with 13/30 HP.
Franz is a Cavalier and Moulder a Priest, so neither class grant
applies and Eirika is the only Curious Dance owner. At the next player
phase, with no intervening HP changes, the verified run recorded:

- Franz recovers 2 HP (10/20 to 12/20) and Moulder recovers 2 HP
  (10/20 to 12/20), one animation each in deployment order.
- Seth stays at 13 HP: he is three tiles from Eirika, the only owner,
  outside the 1-to-2 tile range.
- Both HP commits land before the first healing animation.

#### Chapter 5: overlapping owners (verified in mGBA with memory adjustments)

Jump to Chapter 5 with a memory edit and set the wounded HP values with
further memory edits; the game supplies the starting positions and
classes, and Natasha is a Cleric in her base class, so the class grant
applies to her with no reclass. Eirika (character grant) and Natasha
(class grant) are both owners. The verified placement was Eirika at
(5, 18) with 10/16 HP, Natasha at (4, 17) with 10/18 HP, Seth at (5, 16)
with 13/30 HP, and Gilliam at (6, 17) with 24/25 HP. At the next player
phase, the verified run recorded:

- Eirika and Natasha heal each other, one animation each: Natasha
  10/18 to 11/18 and Eirika 10/16 to 11/16 (10% of each recipient's
  maximum, rounded down).
- Seth receives a single 3 HP heal (13/30 to 16/30): both owners are in
  range, and the highest offer wins rather than the sum.
- Gilliam recovers only 1 HP (24/25 to 25/25): the 2 HP offer caps at
  his missing HP.
- All four HP commits land before the healing animations.

#### Expected behaviour (host tests only)

1. Healing at phase start: wound an ally within 1 to 2 tiles of Eirika
   or a deployed Cleric, end the player phase, and watch the next player
   phase. The heal is expected before the first player action, not
   during combat.
2. Cap at maximum HP: arrange a recipient missing fewer HP than 10% of
   its maximum. The heal is expected to stop at maximum HP rather than
   exceed it.
3. Fully healed recipient: if every in-range ally is at maximum HP, no
   recipient is selected and no healing animation is expected; the phase
   proceeds normally.
4. Beyond two tiles: leave a wounded ally more than 2 tiles (Manhattan
   distance) from every Curious Dance owner. No healing or animation is
   expected at the next player phase. An owner also does not heal
   itself, since the minimum range is 1 tile.
5. Multiple recipients beyond two owners: wound several allies clustered
   within 2 tiles of the owners, end the phase, and watch the next
   player phase. Each wounded ally within 2 tiles of any owner is
   expected to recover 10% of its own maximum HP (rounded down, capped
   at missing HP), with one healing animation per healed ally, in
   deployment order.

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