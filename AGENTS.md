# Fire Emblem 8U agent guide

## Upstream Relationship

This repository is a fork of the Fire Emblem 8U decompilation
project. Our primary goal is developing reusable engine
extensions and ROM hacks.

- Intentional changes to gameplay and ROM contents are expected.
- Check for a byte-for-byte match only when reproducing the original game.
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

## Build and test with Docker

From a Mac terminal, run Docker Compose from the repository root. Run
`docker compose build` before first use and after changes to `docker/Dockerfile`
or `docker/entrypoint.sh`.
The container mounts this checkout at `/work`, so source edits take effect without
rebuilding the image. See [Docker setup](docs/docker.md) for details.

| Task | Command |
| --- | --- |
| Build a modified ROM for engine or hack work | `docker compose run --rm fe8u build` |
| Run the branch's tests | `docker compose run --rm fe8u test` |
| Reproduce the original ROM and check its SHA-1 | `docker compose run --rm fe8u` |
| Open a shell in the build environment | `docker compose run --rm fe8u shell` |

Both ROM commands require a local `baserom.gba` and write `fireemblem8.gba`.
Tests and shell access work without a ROM. Keep `checksum.sha1` intact unless
updating the baseline is the task.

### Inside the Pi development container

While editing skill conditions, run the focused host test from `/work`.

    make test TEST=test_skill_condition

Before reporting completion, run the full host suite.

    make test

Give Pi's Bash tool each `make` command on its own. Piping the output to `tail`
or appending `echo $?` can turn a failed test into a successful shell status.
A nonzero exit means the test failed. These tests use the C compiler, Make and Python 3.
Use the Mac-side Compose commands above for ROM builds.

## Verify the change

- **Tests.** Run the test command for logic changes. If the branch has no `test`
  target, report that no tests ran even if the command succeeds. Test the production
  function directly. Cover the effect, an inactive case, and a boundary case.
- **Docker changes.** Run `bash docker/tests/test_entrypoint.sh` on the host.
  This suite uses stubs. Verify image and ROM builds separately when applicable.
- **Blocked checks.** If Docker or the base ROM is unavailable, run the remaining
  applicable checks and report the blocked commands and why they could not run.
- **Playtest.** The upstream workflow uses a mock ROM, so playtest gameplay changes
  with real game data. Give a reproducible scenario with the chapter, unit, action,
  and expected result. Include a case with the mechanic inactive.
- **Handoff.** Review the diff, run `git diff --check` and `git status --short`, and
  check any staged changes with `git diff --cached --check`. Summarize what changed,
  what passed, what remains unverified, and whether existing saves still work.
