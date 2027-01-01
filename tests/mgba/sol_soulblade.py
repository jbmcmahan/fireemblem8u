"""Difficult Prologue checks for default, Sol and Soulblade in the Pi image.

Run python3 tests/mgba/sol_soulblade.py DIR with each ROM and map in DIR.
Use controller input only, with a fresh mGBA process for every trial.
"""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from fe8_playtest import Game, IWRAM, check, trial


CRIT, MISS, FOLLOWUP, COUNTER = 1, 2, 4, 8
END = 16 << 19
UNIT_SIZE, HP = 0x48, 0x13
SETH_TALK, EIRIKA_DEFEAT = 0x913, 0xC23
ONE_ENEMY_LEFT, BOSS_HOLD = 1 << 6, 1 << 7  # Prologue flags 7 and 8.
GAME_OVER = 1  # Permanent flag 101.

# Per enemy, expected effective defense, cumulative RN draws since the start
# of the turn (including AI decisions), and (hit attributes, damage) pairs.
# The control position permits only the first combat.
FIGHTS = {
    "default": [
        (5, 11, [(0, 9), (COUNTER | CRIT, 21), (FOLLOWUP, 1)]),
        (2, 21, [(MISS, 0), (COUNTER, 10), (FOLLOWUP, 10)]),
    ],
    "sol": [
        (5, 13, [(0, 9), (COUNTER | CRIT, 21), (FOLLOWUP | CRIT, 1)]),
        (2, 22, [(MISS, 0), (COUNTER | CRIT, 21)]),
    ],
    "soulblade": [
        (2, 8, [(0, 9), (COUNTER | CRIT, 22)]),
        (1, 13, [(0, 7)]),
    ],
}


def advance(seed, count):
    # src/rng.c NextRN, without writing to the game.
    a, b, c = struct.unpack("<3H", seed)
    for _ in range(count):
        a, b, c = (((b << 11) | (a >> 5)) ^ ((c << 1) | (b >> 15))) & 0xFFFF, a, b
    return struct.pack("<3H", a, b, c)


def move_and_wait(game, start, end):
    game.move(*start)
    game.tap("a", 36)
    game.move(*end)
    game.tap("a", 85)
    game.tap("up", 18)
    game.tap("a", 85)


def enemy_phase(game, build, control, folder):
    game.prologue()
    ram = game.ram
    play, config, hits, iterator = map(game.sym, (
        "gPlaySt", "gBattleStats", "gBattleHitArray", "gBattleHitIterator"))
    seth = game.sym("gUnitArrayBlue")
    eirika = seth + UNIT_SIZE
    first = game.sym("gUnitArrayRed") + UNIT_SIZE
    msg = game.sym("sActiveMsg")
    chapter = game.symbols["gChapterFlagBits"] - IWRAM
    permanent = game.symbols["gPermanentFlagBits"] - IWRAM
    seed = bytes(game.iw[:6])
    expected = FIGHTS[build][:1] if control else FIGHTS[build]
    forecasts = []
    fights = []

    def chapter_flags():
        return game.iw[chapter] & (ONE_ENEMY_LEFT | BOSS_HOLD)

    def word(address):
        return struct.unpack_from("<I", ram, address)[0]

    def observe():
        mode = game.s16(config) & ~0x80  # Ignore the map animation bit.
        if ram[play + 15] != 0x80 or mode not in (0x401, 0x402):
            return
        # Combat generation can straddle frames. Wait for a complete hit list.
        end = word(iterator) - game.symbols["gBattleHitArray"]
        if end not in range(4, 28, 4) or not word(hits + end) & END:
            return
        pair = game.battle()
        if mode == 0x402:
            if pair not in forecasts:
                forecasts.append(pair)
            return
        if fights and fights[-1]["rates"][0]["slot"] == pair[0]["slot"]:
            return
        words = struct.unpack_from(f"<{end // 4}I", ram, hits)
        rounds = [(word & 0x7FFFF, word >> 24) for word in words]
        index = len(fights)
        check(index < len(expected) and (pair[0]["slot"], pair[1]["slot"]) == (130 + index, 2),
              f"Unexpected combat {pair}")
        check(pair in forecasts, f"AI forecast {forecasts} disagrees with {pair}")
        defense, draws, strikes = expected[index]
        check(pair[0]["defense"] == defense and rounds == strikes, f"Unexpected battle {pair}, {rounds}")
        check(bytes(game.iw[:6]) == advance(seed, draws), f"Expected {draws} RN draws after {rounds}")
        fights.append(dict(rates=pair, rounds=rounds, draws=draws))

    def wait_for(condition, label):
        for _ in range(300):
            if condition():
                return
            game.run(10)
        raise RuntimeError(f"Timed out waiting for {label}, fights {fights}")

    check(chapter_flags() == BOSS_HOLD and not game.iw[permanent] & GAME_OVER, "Wrong initial flags")
    game.monitor = observe
    if control:
        move_and_wait(game, (4, 4), (3, 4))  # Seth
        move_and_wait(game, (4, 5), (4, 4))  # Eirika
        check(ram[seth + 16:seth + 18] == [3, 4] and ram[eirika + 16:eirika + 18] == [4, 4],
              "Expected Seth at (3,4) and Eirika at (4,4)")
    else:
        # Reproduce the generic enemy trial exactly through End Turn.
        game.move(5, 5)
        game.tap("a", 35)
        game.tap("up", 20)
        game.tap("a", 55)

    defeat = not control and build == "soulblade"
    talk = not control and build == "sol"
    if talk or defeat:
        quote = SETH_TALK if talk else EIRIKA_DEFEAT
        wait_for(lambda: game.s16(msg) == quote, f"message {quote:#x}")
        game.run(240)
        game.screenshot(folder / "dialogue.png")
        if talk:
            check(chapter_flags() == ONE_ENEMY_LEFT | BOSS_HOLD, "Expected the one-enemy-left event")
        else:
            check(game.iw[permanent] & GAME_OVER, "Expected the lord defeat flag")
        game.tap("start", 180)

    if defeat:
        wait_for(lambda: ram[eirika + HP] == 0, "Eirika's defeat")
        check(game.s16(play + 16) == 1, "Unexpected turn after defeat")
        # The active Game Over proc installs this Thumb callback after fading in.
        idle = struct.pack("<I", game.symbols["GameOverScreen_LoopIdle"] | 1)
        wait_for(lambda: idle in bytes(ram), "the Game Over screen")
    else:
        wait_for(lambda: game.s16(play + 16) == 2 and ram[play + 15] == 0, "player turn 2")
        game.run(180)
        check(chapter_flags() == (ONE_ENEMY_LEFT if talk else BOSS_HOLD), "Wrong Prologue event flags")
        check(not game.iw[permanent] & GAME_OVER and ram[eirika + HP] == 7, "Expected Eirika alive at 7 HP")
        # Turn 2 must actually accept player input.
        x, y = game.cursor()
        game.move(x + 1, y)

    game.screenshot(folder / "after.png")
    check(len(fights) == len(expected), f"Missing combat {fights}")
    second_hp = 21 if control else {"default": 1, "sol": 0, "soulblade": 21}[build]
    check(ram[first + HP] == 0 and ram[first + UNIT_SIZE + HP] == second_hp, "Wrong enemy HP")
    return dict(fights=fights, eirika_hp=ram[eirika + HP], turn=game.s16(play + 16),
                game_over=bool(game.iw[permanent] & GAME_OVER))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--worker", nargs=3, help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.worker:
        build, case, output = args.worker
        folder = Path(output)
        with Game(args.directory / f"{build}.gba") as game:
            if case in ("eirika", "seth"):
                result = trial(game, case, folder)
            else:
                result = enemy_phase(game, build, case == "control", folder)
            (folder / "result.json").write_text(json.dumps(result, indent=2))
        return

    out = Path(tempfile.mkdtemp(prefix="prologue-"))
    print(f"Evidence {out}", flush=True)
    for build in FIGHTS:
        for case in ("eirika", "seth", "control", "exposed"):
            folder = out / build / case
            folder.mkdir(parents=True)
            subprocess.run([sys.executable, __file__, args.directory, "--worker", build, case, folder],
                           check=True)
            print(f"PASS {build} {case}", flush=True)


if __name__ == "__main__":
    main()
