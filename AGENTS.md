# Fire Emblem 8U agent guide

## Upstream Relationship

This repository is a fork of the Fire Emblem 8U decompilation
project. Our primary goal is developing reusable engine
extensions and ROM hacks.

- Intentional changes to gameplay and ROM contents are expected.
- Byte-for-byte matching applies only to decompilation tasks.
- CONTRIBUTING.md describes the upstream project's workflow.
  Consult it only when performing decompilation work.
- Follow AGENTS.md for development conventions on this fork.

## Start with the checkout

- Run `git status --short --branch` and inspect relevant staged and unstaged changes.
  Preserve other people's work. Trace the closest existing mechanic before adding code.
- `master` tracks the upstream decompilation. `engine` holds reusable mechanics.
  `hack/<name>` holds a particular game's maps, dialogue, roster, and balance.
- When starting a task, branch from the intended destination using `feat/<topic>`
  or `fix/<topic>`. If a branch is already assigned, work there. Give concurrent
  agents separate checkouts.
- Keep each change focused on one behavior. Leave commits, merges, and pushes to the
  user unless requested. When committing, use a subject like `fix(save): restore bond level`.
- Preserve local work, including ignored saves. Run `make clean_all`, `git clean -fdx`,
  or `git reset --hard` only when explicitly requested. Keep ROMs, saves, and build
  products out of Git.

## Implement the mechanic

- Follow nearby C style. Use four spaces and braces on separate lines. Include
  `global.h` first in engine files that use it. Limit formatting to touched code.
- Keep hooks into the original engine small. Put reusable rules in functions that
  accept explicit inputs. Use existing tables and named IDs for content assignments.
- For example, the engine can implement an adjacency bonus. A hack chooses the
  characters who receive it and the size of the bonus.
- For deterministic bonuses, make the forecast, AI, and actual result use the same
  calculation. Keep random effects in the resolution step. Previewing a result must
  preserve game state and the random number sequence.
- Edit dialogue in `texts/` and chapter settings in `src/data/chapter_settings.json`.
  Check `Makefile` and `json_data_rules.mk` for the source of generated files.
- For a new C file, check that `Makefile` compiles it and `ldscript.txt` places its
  sections. Verify the resulting symbols in `fireemblem8.map` when you can build.

## Protect memory and saves

- Check C and assembly callers before changing a shared structure or reusing padding.
  Verify offsets and sizes for the GBA target. Host pointer sizes can differ.
- For layout changes, document the old and new offsets, field owners, initial values,
  and effect on existing saves. Check `include/bmunit.h`, `include/bmsave.h`,
  `src/bmunit.c`, and `src/bmsave.c` together.
- When integrating Skills and Engage, reconcile their competing uses of unit bytes
  `0x3A` and `0x3B`, regular save byte `0x24`, and suspend save byte `0x34`.
  Confirm which fields each branch reads and writes before resolving conflicts.
- Check new-game initialization, ordinary save/load, and suspend/resume separately.
  Flag incompatible changes before implementation so the user can choose a migration
  or a fresh-save requirement.

## Verify the change

Run applicable checks from the repository root. See [setup](docs/quickstart.md) and
[decompilation guidance](CONTRIBUTING.md) for background.

- **Host tests.** On branches with a `test` target, build the dependency scanner with
  `make -C tools/scaninc` if missing, then run `make test`. For changed logic, cover
  the effect, a case where it should be inactive, and a boundary case. Test the
  production function directly.
- **ROM build.** With a local `baserom.gba`, agbcc, ARM binutils, and project tools
  available, run `make fireemblem8.gba`. The upstream build workflow uses a mock
  ROM, so a passing build still needs a playtest with the real game data.
- **Matching work.** Run `make compare` when the ROM should match `checksum.sha1`.
  An intentional gameplay change can alter the ROM hash. Keep the reference checksum
  intact unless updating the baseline is the task.
- **Playtest.** For a gameplay change, give a reproducible scenario with the chapter,
  unit, action, and expected result. Include a case with the mechanic inactive.
- **Handoff.** Review the diff, run `git diff --check` and `git status --short`, and
  check any staged changes with `git diff --cached --check`. Summarize what changed,
  what passed, what remains unverified, and whether existing saves still work.
