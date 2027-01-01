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

docker compose run --rm -e SKILL_TEST_HACK=admiration fe8u build

docker compose run --rm -e SKILL_TEST_HACK=alabaster-duty fe8u build

docker compose run --rm -e SKILL_TEST_HACK=aspiring-hero fe8u build

docker compose run --rm -e SKILL_TEST_HACK=big-personality fe8u build

docker compose run --rm -e SKILL_TEST_HACK=blinding-flash fe8u build

docker compose run --rm -e SKILL_TEST_HACK=charmer fe8u build

docker compose run --rm -e SKILL_TEST_HACK=contemplative fe8u build

docker compose run --rm -e SKILL_TEST_HACK=crimson-cheer fe8u build

docker compose run --rm -e SKILL_TEST_HACK=disarming-sigh fe8u build
docker compose run --rm -e SKILL_TEST_HACK=divinely-inspiring fe8u build
docker compose run --rm -e SKILL_TEST_HACK=energized fe8u build
docker compose run --rm -e SKILL_TEST_HACK=expertise fe8u build
docker compose run --rm -e SKILL_TEST_HACK=fair-fight fe8u build

docker compose run --rm -e SKILL_TEST_HACK=fairy-tale-folk fe8u build

docker compose run --rm -e SKILL_TEST_HACK=fell-protection fe8u build

docker compose run --rm -e SKILL_TEST_HACK=generosity fe8u build

docker compose run --rm -e SKILL_TEST_HACK=gentle-flower fe8u build

docker compose run --rm -e SKILL_TEST_HACK=get-behind-me fe8u build

docker compose run --rm -e SKILL_TEST_HACK=knightly-escort fe8u build

docker compose run --rm -e SKILL_TEST_HACK=make-a-killing fe8u build

docker compose run --rm -e SKILL_TEST_HACK=meditation fe8u build

docker compose run --rm -e SKILL_TEST_HACK=chain-attack fe8u build

docker compose run --rm -e SKILL_TEST_HACK=moved-to-tears fe8u build

docker compose run --rm -e SKILL_TEST_HACK=not-quite fe8u build

docker compose run --rm -e SKILL_TEST_HACK=party-animal fe8u build

docker compose run --rm -e SKILL_TEST_HACK=racket-of-solm fe8u build

docker compose run --rm -e SKILL_TEST_HACK=packed-meal fe8u build

docker compose run --rm -e SKILL_TEST_HACK=seconds fe8u build

docker compose run --rm -e SKILL_TEST_HACK=self-improver fe8u build

docker compose run --rm -e SKILL_TEST_HACK=share-spoils fe8u build

docker compose run --rm -e SKILL_TEST_HACK=single-minded fe8u build

docker compose run --rm -e SKILL_TEST_HACK=stunning-smile fe8u build

docker compose run --rm -e SKILL_TEST_HACK=trained-to-kill fe8u build
docker compose run --rm -e SKILL_TEST_HACK=verdant-faith fe8u build
docker compose run --rm -e SKILL_TEST_HACK=weapon-insight fe8u build
docker compose run --rm -e SKILL_TEST_HACK=will-to-win fe8u build
docker compose run --rm -e SKILL_TEST_HACK=air-raid fe8u build
docker compose run --rm -e SKILL_TEST_HACK=allied-defense fe8u build
docker compose run --rm -e SKILL_TEST_HACK=back-at-you fe8u build
docker compose run --rm -e SKILL_TEST_HACK=brave-assist fe8u build
docker compose run --rm -e SKILL_TEST_HACK=careful-aim fe8u build
docker compose run --rm -e SKILL_TEST_HACK=chaos-style fe8u build
docker compose run --rm -e SKILL_TEST_HACK=clear-the-way fe8u build
docker compose run --rm -e SKILL_TEST_HACK=convoy fe8u build
docker compose run --rm -e SKILL_TEST_HACK=diffuse-healer fe8u build
docker compose run --rm -e SKILL_TEST_HACK=divine-spirit fe8u build
docker compose run --rm -e SKILL_TEST_HACK=golden-lotus fe8u build
docker compose run --rm -e SKILL_TEST_HACK=grasping-void fe8u build
docker compose run --rm -e SKILL_TEST_HACK=hobble fe8u build
docker compose run --rm -e SKILL_TEST_HACK=ignis fe8u build
docker compose run --rm -e SKILL_TEST_HACK=luna fe8u build
docker compose run --rm -e SKILL_TEST_HACK=merciless fe8u build
docker compose run --rm -e SKILL_TEST_HACK=no-distractions fe8u build
docker compose run --rm -e SKILL_TEST_HACK=pass fe8u build
docker compose run --rm -e SKILL_TEST_HACK=pincer-attack fe8u build
docker compose run --rm -e SKILL_TEST_HACK=pivot fe8u build
docker compose run --rm -e SKILL_TEST_HACK=reforge fe8u build
docker compose run --rm -e SKILL_TEST_HACK=run-through fe8u build
docker compose run --rm -e SKILL_TEST_HACK=sandstorm fe8u build
docker compose run --rm -e SKILL_TEST_HACK=self-healing fe8u build
docker compose run --rm -e SKILL_TEST_HACK=smash-plus fe8u build
docker compose run --rm -e SKILL_TEST_HACK=sol fe8u build
docker compose run --rm -e SKILL_TEST_HACK=soulblade fe8u build
docker compose run --rm -e SKILL_TEST_HACK=special-dance fe8u build
docker compose run --rm -e SKILL_TEST_HACK=spell-harmony fe8u build
docker compose run --rm -e SKILL_TEST_HACK=swap fe8u build
docker compose run --rm -e SKILL_TEST_HACK=world-tree fe8u build
```

`SKILL_TEST_HACK` unset or `0` uses the default empty catalog. `1` grants
Seth Blood Fury and has no phase-start effect. `alabaster-duty` grants Seth
Alabaster Duty (skill ID 3): +5 raw Crit when Seth or Eirika is adjacent
to the other on the map. The bonus applies in map combat (forecast, AI
simulations, and real attacks) and in on-map unit views. It does not
apply in Link Arena battles, which do not enable the map-combat bonus,
and it is not granted to a dead, not-deployed, or rescued unit; a
temporarily hidden or already-acted unit can still be the partner or
the beneficiary. Switching to `alabaster-duty` alone does not grant
Blood Fury or Curious Dance. `curious-dance` grants
Curious Dance (skill ID 2) to Eirika by character and to Clerics by class:
10% of each recipient's effective maximum HP (rounded down), Manhattan
range 1 to 2 tiles, every eligible wounded ally within range of any owner
is healed, and when several owners are in range of the same ally the
highest-value offer wins (one heal per recipient per phase start). Blood
Fury and Alabaster Duty are not enabled in the Curious Dance build.
`aspiring-hero` grants Aspiring Hero (skill ID 4) to Eirika as Amber's FE8
playtest stand-in, with the owner and both signed modifiers in the catalog
data: when neither combatant has any other unit orthogonally adjacent, Eirika
gains +20 raw Hit and -10 raw Avoid, Avoid floored at zero.

`admiration` grants Admiration (skill ID 9) to Seth as Louis's FE8
playtest stand-in. Two female allies must stand next to each other
orthogonally, with both within two tiles of Seth by Manhattan distance.
Seth then takes two less base damage per hit in either phase. The grant,
range and reduction are in `include/skill_grants_catalog_admiration.h`.

`big-personality` grants Big Personality (skill ID 5) to Moulder as
Hortensia's FE8 playtest stand-in. The catalog sets the owner and the
+1 bonus. The eligible staves are listed in
`include/engine_mechanics/skill_heal_range_items.h`. Heal, Mend, and
Recover reach 1–2 tiles by Manhattan distance, including diagonals.
Physic and Fortify reach `GetUnitMagBy2Range(caster) + 1`. The usual
minimum applies first, so range increases from 5 to 6 at power 8 and
from 7 to 8 at power 14. The bonus applies once per caster in any
faction. All other items retain their usual range.

`blinding-flash` grants Blinding Flash (skill ID 6) to Eirika as
Kagetsu's FE8 playtest stand-in. When the holder initiates map combat,
the foe loses 10 Avoid for that combat, with a minimum of zero. The
penalty applies once across all strikes. A defending holder gets no
benefit when counterattacking.

`charmer` grants Charmer (skill ID 7) to Eirika as Fogado's FE8 playtest
stand-in. When she fights her most recent opponent again, that foe loses
10 raw Crit, floored at zero. The catalog sets the owner and penalty.
Either side can initiate. Each combatant checks their own history before
the fight updates both entries. Forecasts and AI simulations leave those
entries unchanged. Scripted battles, arena, Link Arena and ballista
combat skip both the effect and the history update.

`contemplative` grants Contemplative (skill ID 8) to Eirika as Mauvier's
FE8 playtest stand-in. Choosing Wait, including after moving, grants
+2 Def until the start of her next phase. Ending the turn, attacking,
using an item or finishing Canto does not activate it. Dance leaves an
existing bonus in place and a second Wait cannot stack it. The bonus
applies to physical map combat and the on-map Def display. Magic uses
Res. Scripted battles, arena, Link Arena and ballista combat skip it.

`crimson-cheer` grants Crimson Cheer (skill ID 10) to Seth as Framme's
FE8 stand-in, with Eirika standing in for the Divine Dragon. When they
are on the same side and orthogonally adjacent, each gets +10 Avoid.
The effect applies once per unit, including when more than one partner
qualifies. The grant, partner and amount are in
`include/skill_grants_catalog_crimson_cheer.h`. The default catalog is empty.

`disarming-sigh` grants Disarming Sigh (skill ID 11) to Eirika by
character only, as Goldmary's FE8 stand-in. The grant and the -20 penalty
are in `include/skill_grants_catalog_disarming_sigh.h`. A holder of any
gender reduces the raw Hit of an unflagged foe by 20, floored at zero,
before effective Hit is calculated. FE8 has no gender data beyond the
`CA_FEMALE` flag on character or class data, so eligibility uses
`UNIT_CATTRIBUTES(foe) & CA_FEMALE` after checking both data pointers:
either female flag makes the foe ineligible, and every otherwise valid
unflagged foe, including monsters, is treated as male. Both directions
apply in ordinary map combat whoever initiates, so two male holders
penalize each other while a female holder is not penalized. The effect
does not stack from duplicate grants, follow-ups, Brave hits, or repeated
forecasts, and it does not apply in UI-only stats, scripted battles,
ballista, arena, or Link Arena. Unit, BattleUnit, regular save, and
suspend layouts are unchanged.

`energized` grants Energized (skill ID 13) to Seth by character only.
The grant and the +2 amount are in
`include/skill_grants_catalog_energized.h`. Restoring Seth's own HP
with either Vulnerary variant or an Elixir on the map gives him
+2 temporary Strength until the start of his next phase. Healing
capped to 1 HP counts. Zero healing, staves, terrain, dances, drain
effects, and healing other units do not. The bonus applies once to
physical attacks and counters and is shown in map Str display. Magic,
base Str, and other stats are unchanged. See the Energized playtest
below.

`expertise` grants Expertise (skill ID 14) to Eirika by character only.
The grant and multiplier live in `include/skill_grants_catalog_expertise.h`.
Her next level-up adds one copy of her current class's growth rates to
her personal rates. See the Expertise playtest for the FE8 adaptation.

`fair-fight` grants Fair Fight (skill ID 15) to Eirika by character only.
The grant and the +15 amount are in
`include/skill_grants_catalog_fair_fight.h`. When the holder initiates
ordinary map combat and the prepared defender can counter with a
usable weapon, both combatants gain +15 raw Hit for that battle. A
holder defending against an ordinary attacker gives neither unit a
bonus, and two holders give one bonus per side. Counter eligibility
comes from the engine's prepared `canCounter` and `weapon` fields,
including its range, status, Gorgon egg, and uncounterable-weapon
rules. A legal counter qualifies even when the opening strike is
lethal, and a defender with no usable weapon or no counter gives no
bonus. The bonus is added to raw Hit before Disarming Sigh and before
effective Hit subtracts Avoid and clamps to 0-100, so raw Hit may
exceed 100. It applies in forecast, AI simulation, and real combat
for player, enemy, and NPC initiators, once per battle generation.
It does not apply in UI-only stats, scripted battles, arena,
ballista, or Link Arena. Unit, BattleUnit, regular save, and suspend
layouts are unchanged.

`divinely-inspiring` grants Divinely Inspiring (skill ID 12) to Eirika
by character only, as the Divine Dragon stand-in. The grant and the
attack and defense amounts are in
`include/skill_grants_catalog_divinely_inspiring.h`. In ordinary map
combat, a living deployed ally of the same faction standing on an
orthogonally adjacent tile gains +3 Attack and +1 Defense, including
when the ally cannot counter. The source does not benefit from its own
skill, and the opposing combatant cannot be a source. Each combatant
is evaluated independently from its projected position, so forecast,
AI simulation, and real combat agree. The effect applies once per
combatant, does not stack from duplicate grants or multiple holders,
and does not apply in UI-only stats, scripted battles, ballista,
arena, or Link Arena. Unit, BattleUnit, regular save, and suspend
layouts are unchanged.

`fell-protection` grants Fell Protection (skill ID 17) to Eirika by
character only, as a Prologue stand-in. Its adjacent aura gives each
eligible ally +1 Attack and +3 Defense. The owner and both amounts are in
`include/skill_grants_catalog_fell_protection.h`.

`generosity` grants Generosity (skill ID 18) to Seth by character only.
Like Citrinne in Engage, he shares healing items with adjacent allies.
The FE8 version uses the HP he actually regains from either Vulnerary
or an Elixir. Each eligible ally gains
`floor(actual HP recovered * highest matching percentage / 100)`,
capped at that ally's maximum HP. Seth shares 100%. The amount is
independent for each recipient. Duplicate grants apply once. Recipients
cannot trigger another share.

Check the four tiles around the item-use position after movement.
Living, deployed allies of the same faction qualify even after acting.
Exclude the user, hidden or rescued units, unavailable units and stale
map entries. In fog, an ally absent from the visible unit map needs both
a matching live unit and a fog unit marker. A trap marker alone does
not qualify. Ally healing happens silently during the user's item
action. HP and charges persist normally. Unit, BattleUnit, regular save
and suspend layouts are unchanged.

`gentle-flower` grants Gentle Flower (skill ID 19) to Eirika by character
only, as Céline's FE8 stand-in. The grant and the +50% amount are in
`include/skill_grants_catalog_gentle_flower.h`. When a unit uses either
Vulnerary variant, another living same-faction holder within Manhattan
distance 1 or 2 of the final item-use tile increases the base recovery by
`floor(base * strongest percentage / 100)`, before the normal HP cap. At
+50%, 10 becomes 15 and 9 becomes 13. The strongest eligible percentage is
applied once; duplicate holders and character/class grants do not stack.
A holder does not benefit from their own skill, so a lone holder gains no
self-bonus. Elixirs, staves, phase healing, terrain and status items are
unchanged. The range includes diagonals and uses the tile after movement;
cancelled or unperformed item actions do nothing. Unit, BattleUnit, regular
save and suspend layouts are unchanged.

`get-behind-me` grants Get Behind Me! (skill ID 20) to Eirika by
character only, as Alcryst's Prologue stand-in. The grant and the +3
amount are in `include/skill_grants_catalog_get_behind_me.h`; the default
catalog remains empty. When a foe initiates ordinary real map combat
against an ally, every other living, deployed holder of the defender's
exact faction within Manhattan distance 1 or 2 of the defender gains +3
temporary Strength. Diagonals, acted holders and multiple holders count;
the attacker and defender do not. A foe attacking a holder can still
activate other holders. The trigger does not depend on a hit, damage, a
counter, or survival of the opening strike, and counters, follow-ups and
Brave hits do not retrigger it.

Only real attacks activate the bonus. Forecasts and AI simulations
can read an existing bonus. It affects later physical attacks and
counters in the same phase, survives the holder's next phase start
and expires when that faction finishes its phase. Movement, Wait,
Canto, fighting and the victim's death do not consume it. The bonus
stacks with Energized without changing base Strength or weapon might.
Map Str uses the existing `UnitHasMagicRank` filter. Battle stats and
UI forecasts share Energized's physical weapon check. Tomes, staves,
magical attacks, unarmed attacks and ballistae receive no combat bonus.
Repeated attacks and duplicate grants do not stack.

A red attacker emerging from fog can still carry the fog flag from its
previous tile. An unseen defender is valid when the hidden map marks a
unit on that tile. A trap by itself does not qualify. A normal attack
on someone riding a ballista can trigger a nearby holder's bonus.
Ballista attacks are excluded, as are holders currently riding one.

The temporary flag uses bit 30 of the existing unit state word.
No Unit, BattleUnit or save layout changes are required. The regular
save whitelist omits this flag. Suspend preserves the full state word.
Chapter cleanup clears the flag.

`knightly-escort` grants Knightly Escort (skill ID 21) to Eirika by
character only. The grant and the +5 amount are in
`include/skill_grants_catalog_knightly_escort.h`; the default catalog
remains empty. A holder needs at least two other living, deployed
female allies of the same faction at Manhattan distance 1 or 2
(diagonals included). The holder and all qualifying women gain +5
raw Hit and +5 raw Avoid. The holder can be of either sex and never
counts toward the two. The women can be four tiles apart. The
female test uses `CA_FEMALE` on the character or the class. Acted
allies count, each army is resolved independently, and a unit that
qualifies under several holders gains only the strongest valid amount
once. No counter is required, and the bonus is recomputed for every
combatant from the projected battle positions in forecasts, player and
enemy attacks, counters, and AI simulations, without changing RNG,
permanent stats, or save data. The raw bonus is not capped at 100;
only the displayed Hit is capped. Link Arena, preparations, ballista
attacks, scripted combat, and noncombat views are unchanged.

`make-a-killing` grants Make a Killing (skill ID 22) to Seth by character only,
as Anna's Prologue stand-in. The standalone catalog stores 5 hundreds of gold
(500 gold); the mixed fixture stores 7 (700 gold), and the default catalog is
empty. Only a blue holder's final damaging strike that kills a red foe in
ordinary, unscripted real map combat qualifies. Player initiation and an
enemy-phase counter both qualify, including a follow-up, Brave strike,
critical, or final weapon charge. The unit making the final damaging strike is
the recipient; one roll and at most one award are made for the whole combat,
and duplicate character/class grants never multiply them.

The chance uses the effective pre-level-up Luck on the prepared battle copy.
For Luck 1 through 99, FE8 `Roll1RN` is called exactly once after combat and
level-up resolution, and success means `RN < Luck`. Luck <= 0 makes no reward
roll and pays nothing; Luck >= 100 pays without consuming an RN. Ineligible
combat makes no reward roll. Forecasts, cancellation, reopening, AI simulation,
UI, preparations, scripted fights, arena, Link Arena, ballista fire, staff or
item use, poison ticks, obstacles, misses, self-damage, Devil recoil,
nonlethal Stone, pre-dead participants, invalid units, wrong factions, friendly
victims, and nonholders do not award gold or advance reward RNG. A selected or
hidden holder and a fogged foe do not by themselves invalidate a real attack.

A positive result is added once with the existing `sub_8024E20(amount)` party
gold function after real combat generation. The normal 999999 cap, gold display,
and save handling are used; there is no popup, proc, text, state bit, new field,
or save migration. Party gold changes only for a positive payout (and can stay
unchanged at the cap). Ordinary combat and level-up RNG are otherwise unchanged.
The RAM fixtures below are artificial boundary setups, not promises of normal
Luck values.

The `Makefile` rejects unsupported values. Switching configurations
rebuilds the affected object through the `.dep/skill_hack.flags` stamp,
so no clean build is needed between configurations.

### Combat rate playtests

Each selector below grants Eirika one personal skill by character ID.
The default catalog stays empty. These selectors leave Backup disabled.
The skills change raw combat rates before effective rates are computed
for forecast, AI and resolution. They use no additional random rolls or
saved fields. Existing regular and suspend save layouts are unchanged.

Start a fresh Difficult Prologue on the default and selected builds.
Move Seth to (7,5) and Wait. Move Eirika to (8,5), select the Rapier
against the soldier at (8,6), cancel the forecast, reopen it and attack.
Coordinates start at zero. For a nonholder comparison, start over and
use Seth as the attacker while keeping Eirika outside the effect's range.
Using the same units and positions in both builds should give identical
rates in that comparison.

#### Not Quite

`not-quite` gives Eirika skill 25. When she initiates, her opponent
loses 10 raw Hit on its prepared counter, with a floor of zero. The
soldier's raw Hit goes from 62 to 52 and displayed Hit from 39 to 29.
If the soldier initiates instead, Eirika's grant has no effect.

#### Party Animal

`party-animal` gives Eirika skill 26. On either side of combat she
gets 3 Hit and 3 Avoid per other unit within two tiles by Manhattan
distance. Count the opposing combatant at its projected position and
visible, living, deployed allies and foes, including units that acted.
Ignore hidden, fogged and rescued bystanders. The twelve surrounding
tiles can give a total of 36. Here Seth and two enemies give 9, moving
Eirika's raw Hit from 128 to 137 and Avoid from 23 to 32. Her displayed
Hit remains capped at 100. The soldier's displayed Hit drops to 30.

#### Racket of Solm

`racket-of-solm` gives Eirika skill 27. Each opposing combatant
within three tiles by Manhattan distance loses 5 raw Crit, floored at
zero, even if Eirika watches from the sidelines. Blue and green count as
allies. Multiple sources apply the largest penalty once. A source that
already acted still counts. Hidden, fogged or rescued bystanders do not.
The stock soldier has zero raw Crit so its rate stays zero.

For a visible change use an artificial Difficult Prologue RAM fixture.
Put Seth at (1,4), Eirika at (4,5) with an Iron Sword and the soldier at
(5,5) with an Iron Axe. Give both fighters 60 HP and 6 Speed, Eirika
6 Luck and the soldier 22 Skill. Attack with Eirika. The soldier's raw
Crit falls from 11 to 6 and displayed Crit from 5 to 0. Moving the
grant to a bystander at (3,4) gives the same penalty. Moving that
bystander to (2,4) leaves the soldier's Crit unchanged.

#### Share Spoils

`share-spoils` gives Eirika skill 30 as Lapis’s stand-in. When she
attacks or defends with an ally directly above, below, left or right
of her battle position, she gains 10 raw Hit and 10 Avoid and loses
10 raw Crit, floored at zero. Only the strongest grant applies, once
regardless of the number of allies. Blue and green count as allies.
A living, deployed ally who already acted counts. Hidden, fogged,
rescued and diagonal units do not.

In the Difficult Prologue route above, Seth at (7,5) is adjacent to
Eirika at (8,5). Her raw Hit rises from 128 to 138, Avoid rises from
23 to 33 and raw Crit falls from 14 to 4. Her displayed Hit stays at
100 while the soldier’s displayed Hit drops from 39 to 29. Repeat
the attack in a fresh game with Seth still at (4,4). Both builds
should now give the same forecast and combat rates.

#### Stunning Smile

`stunning-smile` grants Eirika skill 32 as Rosado's stand-in. On
either side of combat she reduces a male foe's raw Avoid by 20,
floored at zero. A female flag (`CA_FEMALE`) on either the foe's
character or class prevents the effect. The holder's gender does
not matter. Only the strongest grant applies, once per combat.

On the Difficult Prologue route above, Eirika's displayed Hit stays
capped at 100. For a visible change, use an artificial RAM fixture.
Move the soldier to (5,5) and have Eirika attack from (4,5). Give
both fighters Iron Swords, 121 sword rank points, 60 HP and 20 Speed.
Set Eirika's Skill to 11 and Luck to 6, and the soldier's Luck to 1.
His Avoid should fall from 41 to 21, raising her Hit from 74 to 94.
Repeat with Vanessa's character data on the soldier while keeping
the same class and stats. His Avoid should stay 41 in both builds.

#### Trained to Kill

`trained-to-kill` gives Eirika skill 33 as Yunaka’s stand-in. The
default catalog remains empty. A positive terrain Avoid bonus for
the holder's class gives +15 raw Crit on attack or defense. The map
status screen, forecasts, AI and real battles use the terrain value
FE8 prepares at the selected tile. Movement can change eligibility.
Speed, Luck, other Avoid bonuses and terrain Defense cannot activate
it. Only the strongest grant applies. Share Spoils and other Crit
penalties apply afterward. Ordinary Dodge, equipment that negates Crit
and special weapon rules still apply. The skill adds no persistent
state and changes no save format.

For a controlled Difficult Prologue RAM fixture, leave Eirika at (4,5)
and put the soldier from slot 130 at (5,5). Give Eirika an Iron Sword
and 16 Skill. Set the terrain at (4,5) to forest (0x0C) before opening
her status screen or the attack forecast. Eirika receives 20 terrain
Avoid. Her raw Crit rises from 8 to 23 in the test ROM. Cancel and
reopen the forecast and expect the same rates. Repeat on plains with
zero terrain Avoid and expect 8 in both builds. The enemy receives
no extra Crit from Eirika's tile.

#### Verdant Faith

`verdant-faith` gives Seth skill 34 as Clanne’s stand-in. Eirika
stands in for the Divine Dragon. When adjacent on the same faction,
either one gets +10 raw Hit in ordinary combat. The holder, partner
and amount are set in `include/skill_grants_catalog_verdant_faith.h`.
Only the strongest qualifying Hit bonus applies. Movement uses the
battle tile. Diagonals, unavailable allies and the opponent do not
count. The default catalog stays empty and save layouts are unchanged.

The stack-local C result `SkillAdjacencyBonuses` grows from 8 to 12 bytes.
Crit and Avoid remain at offsets 0 and 4. Hit occupies offset 8.
`SkillEvalAdjacencyBonuses` initializes all three fields to zero.
No assembly, unit or save field uses this result structure.

In the Difficult Prologue, have Seth move from (4,4) to (7,5) and Wait.
Move Eirika from (4,5) to (8,5) and attack the soldier at (8,6).
Cancel and reopen the forecast before confirming. Eirika's raw Hit
should increase from 128 to 138 in the test build, with both displays
capped at 100. Leave Seth at (4,4) to see no increase. To see the
displayed difference in a controlled RAM fixture, keep Seth at (4,4)
and Eirika at (4,5), move the soldier to (5,5) and equip both fighters
with Iron Swords and sufficient rank. Give them 20 Speed, Eirika 11
Skill and 6 Luck, and the soldier 1 Luck. Eirika's Hit rises from 74
to 84. Repeat with her and Seth's character records swapped to check
the holder's bonus.

#### Weapon Insight

`weapon-insight` grants Eirika skill 35 as Lindon's stand-in. When
her equipped weapon requires a lower rank than the foe's, she gains
20 raw Crit on attack or defense. Compare FE8's weapon ranks E through
S. The units' weapon experience does not enter the comparison. Each
side uses the weapon selected for this combat, even if range prevents
a counter. Equal ranks, missing weapons, unranked items and staves do
not qualify. The effect applies once before Crit penalties and Dodge.
The default catalog stays empty. No unit or save layouts change.

In a controlled Difficult Prologue RAM fixture, move soldier 130 to
(5,5) and keep Eirika at (4,5). Give both 60 HP, 20 Speed and 121
sword experience. Set Eirika to 16 Skill with an Iron Sword (E) and
the soldier to 1 Luck with a Steel Sword (D). Attack, cancel, reopen
and fight. Compare to the default build. Her raw Crit rises from 8
to 28 and effective Crit from 7 to 27. Give the soldier an Iron Sword
instead and expect 7 effective Crit in both builds.

#### Will to Win

`will-to-win` gives Eirika skill 36 as Saphir's stand-in. At the
start of ordinary map combat, a living holder at half their effective
maximum HP or less gains +20 raw Hit and Avoid. Round odd maxima down.
The selected weapon contributes to maximum HP. The bonus applies once
on either side and stays fixed for the entire exchange, even when
damage or healing crosses the threshold. The map status screen does
not include this combat bonus. Unit and save layouts are unchanged.

On the Difficult Prologue, use an artificial RAM fixture. Put the
soldier from slot 130 at (5,5). Give him and Eirika Iron Swords with
121 rank points, 20 Speed and 60 maximum HP. Set Eirika to 30 HP,
11 Skill and 6 Luck and the soldier to 8 Skill and 1 Luck. Attack him
from (4,5). Compared to the default ROM, Eirika's displayed Hit should
rise from 74 to 94 and the soldier's should fall from 60 to 40.
Cancel and reopen the forecast, then confirm the attack. Repeat at
31 HP and expect 74 and 60 in both builds.

#### Air Raid

`air-raid` grants skill 37 by class to Eirika Lord as the Wyvern
Knight stand-in. When initiating from terrain the foe cannot cross,
the holder gains 5 combat Speed, adding 10 Avoid and potentially
changing who follows up. Both the attacker's projected terrain and
the foe's movement costs for the current weather matter. Any positive
cost counts as passable, regardless of distance or occupancy. The
effect lasts for one combat, preserves other bonuses and leaves unit
and save layouts unchanged. The default catalog stays empty.

In a controlled Difficult Prologue RAM fixture, place Eirika on the
river at (3,1) and the soldier in slot 130 on the plains at (3,2).
Give both Iron Swords, 121 sword experience, 60 HP and 20 Speed.
Give Eirika 11 Skill and 6 Luck, and the soldier 8 Skill and 1 Luck.
Initiate with Eirika, cancel and reopen the forecast, then fight.
Compared to default, her combat Speed goes from 20 to 25, Avoid from
46 to 56, and the soldier's Hit from 60 to 50. She gains a follow-up.
Repeat with a Brigand opponent who can cross rivers at cost 5 and
expect no bonus. The ordinary stock attack from (8,5) against the
soldier at (8,6) also leaves all rates unchanged.

#### Allied Defense

`allied-defense` gives skill 38 to the Eirika Lord class as the
Great Knight stand-in. During ordinary combat, when a living ally
of the same faction is immediately behind the holder, opposite the
foe on the same row or column, the holder receives +3 battle Defense.
The opposing unit may be at range. Diagonals do not qualify. The
bonus applies once on either side, using projected positions. It
reduces physical or magical damage before critical multiplication.
FE8 still applies its usual special weapon and damage rules. The
default catalog and unit and save layouts are unchanged.

In the Difficult Prologue, move Eirika to (7,5) and Wait. Move Seth
to (6,5) and Wait. The first soldier attacks from (8,5). With Seth
directly behind her, Eirika takes 6 damage instead of 9 on a normal
hit. On turn 2 attack the surviving soldier. Cancel and reopen the
forecast and verify the same reduction. For the inactive case start
a new game, move Seth to (7,5) and Wait. Attack the soldier at (8,6)
with Eirika from (8,5). Seth is beside her, so the forecast shows
9 counter damage in both builds.

#### Back at You

`back-at-you` gives the Eirika Lord class skill 39 as a stand-in for
Cupido. On each connected counter, including Brave and follow-up
counters, the defender has a Skill-percent chance to return half of
the damage taken in this combat, rounded down. Use the battle copy’s
Skill stat for Engage’s Dexterity. Earlier wounds never count.
Add the flat bonus after ordinary critical damage. Cap at 127 and at
the recipient’s remaining HP. Forecasts and AI simulations show base
damage and consume no extra random numbers.

Count positive HP damage from prior opposing strikes and chain assists.
Misses, Devil recoil and earlier counters are excluded. Great Shield,
Silencer, Stone, HP-halving weapons, failed counters and zero bonuses
do not draw an extra roll. No additional hit slots, persistent state,
unit layout changes or save fields are required. The default catalog
is empty. Backup is disabled in this selector.

For a controlled Difficult Prologue RAM test, keep Eirika at (4,5)
and move soldier 130 to (5,5). Give the soldier Eirika's class only.
Give both units Iron Swords, 121 sword experience, 60 HP, 10 Strength,
16 Skill, 20 Speed, 5 Defense and 6 Luck. Attack with Eirika, cancel
and reopen before confirming. The forecast stays at 10 damage each.
Set the three RNG halfwords to 48504, 41773 and 48011 before the attack
menu. The defender’s activation roll of 15 adds 5 damage after taking
10. Eirika ends at 45 HP instead of 50. Repeat with 11258, 19616 and
46882 for a roll of 16 and 50 HP in both ROMs. Keeping the soldier's
original class also disables the effect.

#### Brave Assist

`brave-assist` enables the same Paladin Backup table as `chain-attack`
and grants skill 40 to that class as a stand-in for Hero. It leaves
Moved to Tears off. A helper at exactly its effective maximum HP makes
a second chain strike immediately after its first. Each strike gets
its own 80% roll and map animation. A first miss permits a second roll.
A lethal strike stops combat. The helper spends no action or weapon uses.

The plan counts strikes, so repeated deployment IDs consume separate
slots in the existing seven-record hit buffer. Ordinary attacks, counters,
follow-ups and END take priority. With only one slot left the helper
still contributes its first strike. In a combined catalog Moved to Tears
applies once regardless of the strike count. Forecast and AI simulation
assume chain hits through the first lethal strike and use no rolls.
Unit and save layouts are unchanged.

For a controlled Difficult Prologue RAM check, use the `hit` setup in
the chain attack playtest below. Give Seth 30/30 HP and set the three
16-bit RN seeds to 51221, 45427 and 10619. Have Eirika attack from (4,5)
against the soldier at (5,5) with Seth at (6,5). Cancel, reopen and
confirm. The forecast shows two assists at 5 damage and 80% Hit each.
Both roll 79. The soldier drops from 59 to 54 to 49 before Eirika deals
10, ending at 39 HP. Repeat with Seth at 29/30. Expect one assist and
44 HP, as in `chain-attack`. The default build leaves 49 HP.

#### Careful Aim

`careful-aim` grants skill 41 to the Eirika Lord class as a Bow Knight
stand-in. Initiating combat without moving grants 40 raw Hit before
Avoid and the ordinary 100 Hit cap. The holder can use any weapon.
Counterattacks receive no bonus. AI previews compare the planned tile
with the live unit. Selected units use the current action's origin and
movement cost. When resuming a player attack, the saved cost suffices.
The default catalog stays empty. No unit or save layout changes.

For a controlled Difficult Prologue test in RAM, put Eirika at (5,5)
and soldier 130 at (6,5). Give both Iron Swords, 121 sword experience,
60 HP, 10 Strength, 20 Speed, 5 Defense and 1 Resistance. Set Eirika
to 2 Skill and 6 Luck and the soldier to 8 Skill and 1 Luck. Set the
RNG halfwords to 64995, 60494 and 3055 before selecting Eirika.
Attack without moving, cancel and reopen the forecast, then confirm.
Eirika's displayed Hit rises from 56 to 96 and her opening miss becomes
a 10-damage hit. The soldier's Hit stays at 60. Repeat from (4,5) and
move to (5,5) before attacking. Both builds give 56 Hit and a miss.

#### Chaos Style

`chaos-style` grants skill 42 to Eirika Lord as the Mage Knight
stand-in. When the holder initiates a physical attack against a foe
armed with magic, or vice versa, the holder gains 3 combat Speed and
6 Avoid. The equipped weapon counts even outside counter range.
Use FE8's prepared attack attributes. Light Brand and Wind Sword are
physical at range 1 and magical at range 2. Runesword stays magical.
An unarmed foe, a staff or Stone cannot qualify. The default catalog,
unit layouts and saves are unchanged.

For a controlled Difficult Prologue RAM test, keep Eirika at (4,5)
with an Iron Sword and move soldier 130 to (5,5) with Fire. Give each
181 sword and anima experience, 60 HP, 10 Strength, 5 Defense and
5 Resistance. Set Eirika to 21 Speed, 11 Skill and 6 Luck. Set the
soldier to 20 Speed, 8 Skill and 1 Luck. Use RNG halfwords 36133,
12068 and 40953 before selecting Eirika. Attack, cancel and reopen
the forecast, then fight. Compared with default, Eirika's battle
Speed rises from 21 to 24 and Avoid from 48 to 54. The counter's
Hit falls from 58 to 52. The follow-up leaves the foe at 40 HP
instead of 50. Give both fighters Iron Swords for an unchanged result.

#### Clear the Way

`clear-the-way` grants skill 43 to Paladins (CLASS_PALADIN), with
Seth standing in for a Griffin Knight. Other units of the same faction
spend 1 movement point to enter the holder's tile or any of its four
cardinal neighbors if the terrain is passable. They can cross a friendly
unit's tile but cannot stop there. The holder gets no discount from
their own skill. Overlapping areas cost 1. Movement range, the path
arrow, actual movement, Canto and AI routes use the same discount.
Terrain, unit layouts, saves and the default catalog are unchanged.

For a controlled Difficult Prologue RAM test, keep Eirika at (4,5).
Move Seth to (6,5), updating both his coordinates and the unit map.
Set (5,5), (6,5) and (7,5) to river (16) in the terrain map. Select
Eirika and move the cursor right three spaces. In the default build,
entering (5,5) spends all 5 movement points. With Clear the Way, the
path passes through Seth and reaches (7,5) with 2 points left.
Cancel, reselect and Wait at (7,5) for a total cost of 3.
Repeat with Seth at his original (4,4). Both builds now stop at (5,5).

#### Convoy

`convoy` gives skill 44 to the male Paladin class (`CLASS_PALADIN`)
as the Enchanter stand-in. Seth can open Supply on his own, even
after moving. Adjacent allies gain no access from the holder.
The route lord and nearby allies keep their ordinary access.
The native chapter and Phantom restrictions, Give and Take commands,
five inventory slots, 100 convoy slots and trading rules still apply.
The default catalog, unit layouts and save formats are unchanged.

In Chapter 2, move Seth at least two tiles away from Eirika. Only the
enabled build should offer Supply. Give his Steel Sword, take it back
and check the remaining uses. Repeat with a Vulnerary. Next to Eirika,
both builds should offer Supply.

In an unmodified Difficult Prologue, walk Seth from (4,4) to (3,4).
Both builds hide Supply. For a controlled RAM check on the same map,
set `gPlaySt.chapterIndex` to 2 before selecting Seth. Repeat the move.
Only the enabled build adds Supply between Item and Wait. Leave Seth
at (4,4) next to Eirika at (4,5) for the native access control.

#### Diffuse Healer

`diffuse-healer` grants skill 45 to Eirika Lord as the Martial Master
stand-in. When Heal, Mend, Recover, Physic, Fortify or Latona restores
HP to a holder, each living same-faction ally one tile north, south,
east or west recovers half the actual gain, rounded down and capped
at maximum HP. An adjacent caster can benefit. Resolve all direct
healing first. Each directly healed holder shares once. Shared HP,
status recovery, items and previews never trigger the skill. There
is no extra animation. Default grants and save formats are unchanged.

For a controlled Difficult Prologue RAM test, keep Seth at (4,4) with
22/60 HP and Eirika at (4,5) with 35/60 HP. Set Seth's Strength to 10
and staff experience to 251. Give him only a Heal staff with four uses.
Choose Staff, target Eirika, cancel, reopen and confirm. Eirika reaches
55 HP in both builds. Seth ends at 32 HP with the skill and 22 HP on
default. Both spend one use. Start Eirika at 51 HP to give Seth 4 HP
instead. At 59 HP she gains one and Seth stays at 22 in both builds.
Changing Eirika's class to Paladin also disables the effect.

#### Divine Spirit

`divine-spirit` enables the Engage meter for eligible player units and
grants skill 46 to Eirika Lord as the Divine Dragon stand-in. All
eligible blue units stand in for Emblem users. Their meters start full.
A holder needs seven combats to refill instead of eight. A catalog opts
into the meter with `SKILL_CATALOG_ENGAGE_METER`. The default catalog
leaves it off. Ring assignments and bonuses during Engage belong to a
hack. Use `SkillEngageTurns` to query the active state.

Select Engage above Wait in the unit menu. This spends a full meter
immediately and leaves the normal action available. The green count
includes this turn. Three player phase transitions later the meter
reads zero. Each completed ordinary map combat that the unit survives
restores one step, attacking or defending, regardless of the number of
strikes. No gain while engaged, in scripted fights, the arena, ballista
battles or previews. A gray fraction shows progress. The menu keeps
Wait last and skips the new row if all eleven slots are occupied.

In Difficult Prologue, open Eirika's menu at (4,5). Press Up to select
Wait, then Up again to reach Engage in the enabled build. Press A.
Expect three turns remaining. Wait, suspend and resume. The count
persists. In a controlled RAM fixture set the three red units' AI bytes
at 0x42..0x45 to 6, 0, 3, 0 to hold them still. End three player turns,
then reselect Eirika. Expect 0/7. Change her class to Paladin before
starting for 0/8. The default build never displays Engage.

The 64-byte `gEngageMeter` table is in IWRAM at 0x030068D0 after
skill history and the forecast buffer. The deployment ID indexes a
byte. Zero means full, 1..8 count missing steps and 9..11 indicate
one to three turns remaining. Unit clear, death, allegiance change,
chapter initialization and restart clear stale state. The Unit size
remains 0x48, including untouched bytes 0x3A and 0x3B. Ordinary packed
units remain 0x24 and suspended units remain 0x34.

The enabled meter uses two 40-byte records in existing SaveBlocks
padding at 0x73A4 and 0x73CC. The SRAM probe at 0x73A0, padding from
0x73F4 and extra map at 0x7400 stay intact. Each record binds to its
suspend slot with a tag, saved time and block checksum. It stores the
51 saved blue slots as nibbles plus a checksum. Existing suspend data
with missing, stale or invalid records starts with full meters. The
disabled catalog leaves the records untouched. Ordinary saves need no
migration. Check allocation before combining with another SRAM hack.

#### Golden Lotus

`golden-lotus` grants skill 47 to Eirika Lord as the Avenir stand-in.
Each damaging physical strike against a holder has a Skill% chance to
halve its damage, rounded down. Make one roll per eligible strike in
real map combat, including counters, follow-ups and Brave strikes.
Apply it after critical damage and Back at You, before the HP cap.
Misses, blocked hits, Devil recoil, chain attacks, Silencer, magic,
Stone and HP-halving effects never roll. Forecasts and AI simulations
keep ordinary damage. Default grants and save formats are unchanged.

For a controlled Difficult Prologue RAM check, move red unit 130
to (5,5), updating the unit map too. Give it Eirika Lord and change
Eirika at (4,5) to Ephraim Lord. Set both units to 60/60 HP, 10
Strength, 16 Skill, 20 Speed, 5 Defense, 5 Resistance, 6 Luck and
a Constitution bonus of 16. Give each one Iron Sword with 20 uses
and 121 sword experience. Before selection set the three RNG words
to (27334, 2300, 47669). Attack, cancel the forecast and reopen it.
Both forecasts show 10 damage each. On confirmation the holder rolls
15 and takes 5 instead of 10, ending at 55 HP. Eirika ends at 50 HP
in both builds. With RNG (41579, 34821, 34971) the holder rolls 16
and both units end at 50 HP. Restore the red unit’s original class
to remove the roll entirely.

#### Grasping Void

`grasping-void` gives Eirika Lord the Lindwurm skill for testing. When
a tome strike hits, the holder rolls raw Skill as a percentage. Success
adds half the opponent’s raw Power, rounded down. FE8 uses Power for
both Strength and Magic. The bonus applies once per eligible strike
after critical multiplication and other damage bonuses, before HP
clamping and drain. Counters and follow-ups qualify. Magic swords,
monster attacks, Eclipse, misses, shielded hits and zero bonuses use
no skill roll. Forecasts and AI predictions keep ordinary damage and
preserve RNG. The default catalog and save formats are unchanged.

For a controlled Difficult Prologue RAM check, leave Eirika at (4,5)
and put the red Soldier from (8,6) at (5,5). Set both to 60 maximum HP,
10 Power, 16 Skill, 20 Speed, 5 Defense, 5 Resistance, 6 Luck and
12 bonus Constitution. Start Eirika at 30 HP with Fire and the Soldier
at 60 HP with an Iron Sword. Set both weapon ranks to 181 and both
weapons to five uses. Seed the three RNG halfwords with 11514, 24051,
26066 before selecting Eirika. Attack, cancel the forecast, reopen
and confirm. Both forecasts show 10 damage each. The skill roll of 15
raises Fire damage to 15, leaving the Soldier at 45 HP instead of 50.
Eirika ends at 20 HP in both games. With seed 35203, 30905, 27933
the roll of 16 fails. Both builds leave the Soldier at 50 HP.

#### Hobble

`hobble` grants the Wolf Knight skill to Eirika Lord. Initiating real
map combat with a knife reduces the surviving foe’s movement by two
through the end of that foe’s next phase. The attempt counts even on
a miss, on the last use, or for zero damage. Counters, chain assists
alone, scripted battles, arena combat, ballista combat and forecasts
cannot apply it. It cannot stack. The movement floor is zero. AI,
player ranges, path arrows, Canto and stat displays use the reduced
movement. Status and permanent movement bonuses remain intact.

`ITEM_KNIFE_IRON` (0xCF) is available to hacks in every build. It uses
sword rank and experience, has the `IA_KNIFE` attribute (item flags
bit 22), and deals physical damage at range 1–2. Ranged knife combat
uses map animations. No class receives a new item by default. Keep
the item definition in builds that load inventories containing 0xCF.

Hobble uses bit 31 of Unit.state at 0x0C. The attack marks the target
battle copy and the ordinary battle update transfers the bit. It
starts clear. The end of that unit’s faction phase, death, allegiance
change and chapter cleanup clear it. The existing suspend state at
0x04 preserves it. Ordinary saves discard it like other temporary
combat flags. Unit size remains 0x48 and packed sizes remain 0x24
and 0x34. No migration is needed. Check other hacks for use of bit 31.

For a controlled Difficult Prologue RAM check, make row 5 plains.
Put the Fighter (slot 130) at (5,5) beside Eirika at (4,5), updating
occupancy. Set both to 60 HP, 10 Power, 16 Skill, 20 Speed, 5 Defense,
6 Luck and sword rank 121. Give Eirika an Iron Knife and the Fighter
an Iron Sword, both with 25 uses. Seed the three RNG halfwords with
31132, 63065, 7326. Attack, cancel the forecast, reopen and confirm.
Each takes 10 damage. Inspect the Fighter. With Hobble, Mov is 3
and the eastward range ends at (8,5). With the default build or
an Iron Sword on Eirika, Mov is 5 and the range ends at (10,5).
Let the Fighter’s phase finish to restore full movement.

#### Ignis

`ignis` gives the Vidame skill to the Eirika Lord class for testing.
A physical or magical hit has a raw Skill percent chance to add half
the striker’s raw Power, rounded down. FE8 uses one Power stat for
Strength and Magic. Each strike, including counters and repeat attacks,
rolls independently after critical damage and Grasping Void, before
HP clamping and drain. Misses, chain assists, Great Shield, Silencer,
Devil recoil, Stone, Eclipse and zero bonuses skip the roll. Forecasts
and AI predictions preserve RNG. Default grants and saves are unchanged.

For a controlled Difficult Prologue RAM check, leave Eirika at (4,5)
and move the red Soldier from (8,6) to (5,5). Correct map occupancy.
Set both units to 60 maximum HP, 10 Power, 16 Skill, 20 Speed, 5 Defense,
5 Resistance, 6 Luck and 12 bonus Constitution. Give each an Iron Sword
with five uses and sword rank 181. Start Eirika at 30 HP and the Soldier
at full HP. Set the three RNG halfwords to 11514, 24051, 26066 before
selecting Eirika. Attack the Soldier, cancel the forecast, reopen and
confirm. Both forecasts show 10 damage each. A roll of 15 adds 5 to
Eirika’s strike, leaving the Soldier at 45 HP and Eirika at 20. With
the default build the Soldier has 50 HP. Repeat with Fire and Anima
rank 181 on Eirika for the same result. With Fire and seed 35203,
30905, 27933 the roll of 16 fails and the Soldier keeps 50 HP in both
builds.

#### Luna

`luna` grants the Tireur d’élite skill to Eirika Lord for testing.
On each eligible landed strike, raw Skill gives a percentage chance
to ignore half the foe’s resolved Defense or Resistance, rounding
the ignored amount down. A strike with 15 Attack against 20 Defense
can therefore deal 5 damage. Against 30 Defense it still deals zero
and consumes no skill roll. Critical hits triple the new damage.
Counters, follow-ups and Brave strikes roll separately. Existing
defense bypasses, including Pierce and the dark tome Luna, do not
trigger this skill. Forecasts and AI predictions retain ordinary
damage and preserve RNG. Default grants and save layouts are unchanged.

For a controlled Difficult Prologue RAM check, leave Eirika at (4,5)
and place the Soldier from (8,6) at (5,5). Give both 60 maximum HP,
10 Power, 16 Skill, 20 Speed, 6 Luck, 16 bonus Constitution, sword
rank 181 and an Iron Sword with five uses. Set Eirika’s current HP to
30 and her Defense and Resistance to 5. Give the Soldier 60 HP,
6 Defense and 8 Resistance. Seed the RNG halfwords with 11514, 24051,
26066. Have Eirika attack, cancel the forecast, reopen and confirm.
Both builds forecast 9 damage and a 10-damage counter. A roll of 15
in the enabled build lowers Defense to 3 for one strike. The Soldier
ends at 48 HP instead of 51 and Eirika at 20 HP in both games. Use
35203, 30905, 27933 to get a roll of 16. Both Soldiers finish at 51 HP.

#### Merciless

`merciless` grants skill 52 to Eirika Lord for testing. Add half of positive
damage, rounded down, against a broken foe. The bonus applies to subsequent
strikes and to the next combat. The strike that first inflicts Break has
normal damage.

Including Merciless in a catalog enables triangle Break for both sides. In
unscripted map combat a damaging initiation with positive FE8 triangle
advantage breaks a surviving foe. The existing triangle table handles
Reavers and magical matchups. Armor Knights, Generals and bosses are immune.
A broken unit shakes on the map and cannot counter for the rest of combat or
the next combat. The marker expires after that next combat or at the start
of the unit's phase. The forecast assumes hits connect. A miss or zero
damage can still allow a real counter.

Unit.state bit 24 at 0x0C now names the existing sprite shake flag
US_BROKEN. It starts clear. The packed suspend state at 0x04 preserves it. A
regular load, death or faction change clears it. Unit size stays 0x48 and
packed save sizes stay 0x24 and 0x34. No new save fields are required.

Difficult Prologue RAM check. Give Eirika at (4,5) an Iron Sword and the
Fighter at (5,5) an Iron Axe. Use plains, 60 HP, 10 Power, 16 Skill, 20
Speed, 5 Defense and 6 Luck on both units. Give Eirika 26 Speed for a
follow-up. With two hits, she deals 11 then 16 damage without a counter.
With the grant off, she deals 11 twice and the Fighter can counter.

#### No Distractions

`no-distractions` grants skill 53 to Eirika Lord for testing. Add 10 raw
Crit when the opponent cannot counter at the start of combat. Check actual
counter availability after range and weapon restrictions. A fresh Break
inflicted during a strike does not retroactively modify its Crit.

Difficult Prologue RAM check. Have Eirika use Fire from two tiles against an
Iron Sword user. With 16 Skill versus 6 Luck, expect Crit 12 instead of 2.
Give the foe Fire and a usable rank to restore the counter and remove the
bonus.

#### Pass

`pass` grants skill 54 to Eirika Lord for testing. Traverse hostile occupied
tiles while moving. A unit must still stop on an open tile. Movement cost,
terrain, traps and rescue restrictions remain in effect. AI movement,
reachable tiles and the on-map path use the same rule.

Difficult Prologue RAM check. Put a Soldier at (6,5) and Eirika at (4,5) on
a plains corridor with walls above and below. She can cross to (8,5) for
four movement points. She cannot end at (6,5). With the skill off she cannot
cross.

#### Pincer Attack

`pincer-attack` grants skill 55 to Eirika Lord for testing. Guarantee the
initiator's follow-up when a same-faction ally stands one tile past the
target on the same row or column. A natural double does not add another
follow-up. Preserve weapon restrictions and reserve space for all ordinary
rounds before generating chain strikes.

Difficult Prologue RAM check. Put Eirika at (4,5), a Soldier at (5,5) and
Seth at (6,5). Give the combatants Iron Swords, equal Speed and enough HP to
survive. Expect two Eirika strikes. Move Seth to (5,4) for one.

#### Pivot

`pivot` grants skill 56 to Eirika Lord for testing. Pivot moves the user two
tiles through an adjacent same-faction ally. The far tile must be free and
traversable. The ally keeps its action. The command consumes the user's
action and uses action ID 0x23.

Difficult Prologue RAM check. Select Eirika at (4,5) and Pivot through Seth
at (4,4) to (4,3). Occupy (4,3) to disable this target.

#### Reforge

`reforge` grants skill 57 to Eirika Lord for testing. Including Reforge also
enables triangle Break. After combat, one adjacent allied holder with at
least 11 HP spends 10 HP to clear a surviving ally's new Break. Resolve ties
in ascending deployment order. The payment cannot kill the helper and does
not restore HP to the broken ally.

Difficult Prologue RAM check. Use the Merciless setup with equal Speed and
give a second enemy at (6,5) the test class and 11 HP. After the Fighter is
broken that helper has 1 HP and the Fighter can counter next combat. At 10
HP the helper pays nothing and the Fighter remains broken.

#### Run Through

`run-through` grants skill 58 to Eirika Lord for testing. Choose Run Thru, a
usable weapon and an adjacent foe with a legal landing tile behind it.
Resolve ordinary combat with that weapon, including quotes and death events.
Move the surviving user to the intended tile only if it is still free and
traversable. The forecast uses a copy with the selected weapon equipped.
Action ID 0x24 and existing xOther and yOther fields preserve the selection
on resume.

Difficult Prologue RAM check. Put a Soldier at (5,5) on plains next to
Eirika at (4,5). Attack with an Iron Sword using Run Thru. Eirika should
finish at (6,5). Ordinary Attack leaves her at (4,5).

#### Sandstorm

`sandstorm` grants skill 59 to Eirika Lord for testing. On a physical
strike, roll the attacker's Skill percent to replace the Power contribution
with 150 percent of Defense, rounded down. Keep weapon and terrain effects.
Roll only when the substitution can increase damage. Resolve before Luna.
Forecasting does not roll.

Difficult Prologue RAM check. Give Eirika an Iron Sword, 10 Power, 11
Defense and 16 Skill against a Soldier with 6 Defense. With the initial RNG
halfwords 11514, 24051, 26066 expect 15 damage. With 35203, 30905, 27933
expect 9.

#### Self-Healing

`self-healing` grants skill 60 to Eirika Lord for testing. Add the caster as
an eligible recipient of Heal, Mend, Recover and Physic. Fortify and Latona
can also include the caster. A direct self-heal can trigger Diffuse Healer.
Calculate shares from the actual direct gains before spreading any HP. A
self cast uses one map actor. Staff range displays and AI include the
caster.

Difficult Prologue RAM check. Give Eirika 10/60 HP, 10 Power, staff rank 251
and a four-use Heal. With Seth at full HP, target herself to reach 30 HP
with three uses left. With the skill off she cannot select herself.

#### Smash+

`smash-plus` grants skill 61 to Eirika Lord for testing. A successful Smash
pushes a surviving foe two tiles. The Heavy Blade (ITEM_HEAVY_BLADE, 0xD0)
enables ordinary one-tile Smash in every build. No unit receives one by
default. Keep the item definition when loading saves with this weapon. It
uses sword rank and IA_SMASH (bit 23).

When initiating, a Smash weapon lets the opponent counter first and prevents
the user's follow-up, including Pincer Attack. Use map animations. Check
each tile for the defender, including terrain, hidden units and traps. Stop
at the first obstruction and attempt Break at the landing tile. A blocked
second step still allows the first. Preserve an opening counter's weapon
use. A miss, death or counter with a heavy weapon does not push.

Difficult Prologue RAM check. Place Eirika at (4,5) with the Heavy Blade,
attacking an Iron Sword user at (5,5). Give both 60 HP. On a hit with open
plains the foe lands at (7,5) or (6,5) without the skill. A blocker at (6,5)
prevents movement and can cause Break.

#### Sol

`sol` grants skill 62 to Eirika Lord for testing. A successful Skill percent
roll heals half the HP actually removed, rounded down and capped at the
user's maximum. Skip full HP, zero healing, HP-halving and drain weapons.
Use map animations for partial healing and keep the forecast free of rolls.

Difficult Prologue RAM check. Start Eirika at 30/60 HP with Skill 16. Use an
Iron Sword for 9 damage against a Soldier who counters for 10. Use the
Sandstorm success seed for 24 HP after combat and the failure seed for 20.

#### Soulblade

`soulblade` grants skill 63 to Eirika Lord for testing. With a sword,
replace the defender's base defensive stat with the floor of the average of
Defense and Resistance. Retain applicable terrain and other bonuses. This
also works for a counter. Knives and attacks that ignore defense are
excluded.

Difficult Prologue RAM check. Give Eirika 15 Attack with an Iron Sword
against a Soldier with 10 Defense and 3 Resistance on plains. Expect 9
damage with the skill and 5 without it.

##### Prologue checks for Sol and Soulblade

In the Pi development container, run these commands from `/work` with a
fresh output directory. The test uses the image's `fe8_playtest` module
and matching ROMs and linker maps. It uses controller input only.

```bash
fe8-build --out /tmp/check-prologue default sol soulblade
python3 tests/mgba/sol_soulblade.py /tmp/check-prologue
```

The generic `fe8-playtest` enemy trial ends turn 1 on the starting tiles
and expects turn 2 without further input. For these two selectors use the
command above. It keeps the Eirika and Seth forecast, cancel, reopen and
combat checks. It compares each enemy's AI forecast with combat and checks
the strikes, RNG state and outcome on two Difficult Prologue routes.

- **Control.** Move Seth to (3,4) and Wait. Move Eirika to (4,4) and Wait.
  Only one enemy can attack. All three builds reach a playable turn 2 with
  Eirika at 7 HP.
- **Starting tiles.** Choose End Turn immediately. In the default build,
  Eirika reaches turn 2 at 7 HP and the second enemy survives at 1 HP.
  With Sol, two failed healing rolls change later strikes. Both enemies
  fall. Advance Seth's one-enemy-left dialogue to reach turn 2 at 7 HP.
  With Soulblade the first foe's effective Defense falls from 5 to 2.
  Eirika's critical counter kills him in one hit, skipping her follow-up
  and its rolls. The next attack takes her last 7 HP. Expect her defeat
  quote and the Game Over screen on this route only.

#### Special Dance

`special-dance` grants skill 64 to Dancer for testing. Dance refreshes its
target and grants +3 Skill, Speed and Luck until the start of the
recipient's next faction phase. Repeated Dance refreshes the effect. It
never changes base stats. The marker is bit 7 of Unit.aiFlags at 0x0A,
preserved by suspend byte 0x11. A regular load, chapter cleanup, death or
allegiance change clears it. AI bits 0 through 6 are unchanged. No save
layout changes.

Difficult Prologue RAM check. Set Seth's class to Dancer and have Eirika
Wait beside him. Dance for Eirika and check 8/9/5 Skill, Speed and Luck
become 11/12/8. A Bard or the default catalog gives only the refresh.

#### Spell Harmony

`spell-harmony` grants skill 65 to Eirika Lord for testing. When initiating
with a tome, gain one Attack per orthogonally adjacent same-faction unit
carrying a tome. Count each ally once, even if several inventory slots
contain tomes. A counter does not gain the bonus.

Difficult Prologue RAM check. Attack with Fire as Eirika at (4,5). Give Seth
at (4,4) a Fire tome. Expect Attack 16 versus 15 with no tome. A second tome
on Seth gives no additional bonus.

#### Swap

`swap` grants skill 66 to Eirika Lord for testing. Swap exchanges tiles with
an adjacent same-faction ally. Each unit must be able to stand on its
destination. The user spends its action and the ally retains its prior
action state. Action ID 0x25 uses the existing suspend data.

Difficult Prologue RAM check. Have Eirika at (4,5) Swap with Seth at (4,4).
Expect their positions to reverse. Seth should still be available. A wall on
the ally's tile prevents the exchange.

#### World Tree

`world-tree` grants skill 67 to Eirika Lord for testing. At actual staff
use, roll the caster's Skill percent once to keep the current use. This
includes a staff's last use. Preserve normal healing, target effects and
staff experience. Opening a menu or cancelling takes no roll.

Difficult Prologue RAM check. Give Eirika Skill 15, Power 10, staff rank 198
and one Heal use. Heal Seth at 17/60 HP. With RNG halfwords 0, 0, 4770 the
roll of 14 retains the staff. With 0, 0, 4916 the roll of 15 consumes it.
Seth reaches 37 HP either way.

### Packed Meal and Seconds?

`ITEM_PACKED_MEAL` (0xCE) is a one-use map recovery item. It heals up
to 20 HP, uses the recovery animation and participates in the existing
item-healing skills. AI units can select it for self-healing.
Only the `packed-meal` and `seconds` test selectors
give Eirika a meal at the start of the Prologue. The former has an empty
skill catalog. The latter grants Eirika Bunet's Seconds? (skill 28).
Other builds have no starting meal or Seconds? grant.

With Seconds?, consuming a meal has a chance equal to effective Luck
as a percentage to replace it in the slot just freed. One random roll
is made at 1–99 Luck. Zero and guaranteed chances skip the roll.
Character and class grants never give extra rolls. A full inventory
works. The menu, cancellation and ordinary recovery items make no roll.

For a manual comparison, start Difficult Prologue and let a soldier
wound Eirika. On her turn use Item, Packed Meal, Use. Both selectors
heal her. With `packed-meal` the meal disappears. With `seconds` a
successful roll leaves one fresh meal. A Vulnerary loses one use in
both builds. For reproducible RAM tests in the Prologue, give Eirika
20 of 60 HP and 20 Luck. A first RN of 19 should leave 40 HP and a
meal. An RN of 20 should leave 40 HP without the meal.

No unit or save fields change. Existing saves load with their original
items. Keep saves containing the new item on builds with its item data.
Older ROMs have no entry for item 0xCE.

### Chain attack and Moved to Tears playtest

`chain-attack` enables the reusable chain-attack engine with an empty skill
catalog. Its test-only Backup class table contains only `CLASS_PALADIN`;
Seth is therefore the helper in the Prologue, and any other qualifying
Paladin can assist. `moved-to-tears` uses the same Backup table and adds
skill 24, a single +2 `CHARACTER_EIRIKA` grant as Boucheron's stand-in.
The mixed test fixture separately stores skill 24 with bonus 4 and grants
to Eirika and the Eirika Lord class. These are test content assignments,
not permanent character or class edits.

For the native Pi workflow, the three fresh ROMs can be built together:

```bash
fe8-build default chain-attack moved-to-tears
fe8-playtest DIR/default.gba --compare DIR/chain-attack.gba
fe8-playtest DIR/chain-attack.gba --compare DIR/moved-to-tears.gba
```

`DIR` is the directory printed by `fe8-build`; keep each ROM beside its
matching map. The Docker equivalents are the two `SKILL_TEST_HACK` commands
above, with an unset selector for the default build.

#### Activation, timing, and limits

A chain is planned only for ordinary, unscripted map combat with exactly
the real or simulate map-combat configuration. UI, generic simulation,
items, staves, obstacles, arena, Link Arena, preparations, ballista, and
event battles are excluded. An adjacent initiator with a triangle-attack
attribute keeps the vanilla triangle resolution. A nearby ally,
triangle partner, ordinary counter, or follow-up alone does not create a
chain.

Eligible helpers are distinct living allied Backup units in ascending
unsigned deployment-slot order. They must be present on their own map
tile, away from both combatants, visible and available, not asleep,
berserk, petrified, rescued, unavailable, or mounted in a ballista. Their
current usable equipped weapon must cover the foe from that tile by
Manhattan distance, including item rank, silence/seal, and range rules.
The planner does not move a helper or search the inventory for a better
weapon. Already-acted helpers are allowed. The initiator and target are
validated against live roster identity and deployment data; a selected or
projected actor tile is supported for forecast and AI use.

Each admitted strike gets one separate `BattleHit` with an 80% hit check
in real combat and no critical hit. Damage is `max(1, floor(target maxHP /
10))`, capped to the target's remaining HP. A miss still counts as
participation. Simulation assumes hits and consumes no rolls. Helpers
spend no action, item use, EXP, or weapon charge and produce no on-hit
procs. Chain records come before ordinary strikes; a lethal helper ends
the remaining attacks. The map animation uses a dedicated assist cue and
HP-change or MISS presentation before the ordinary swings.

`BATTLE_HIT_MAX` remains 7 including END. Planning reserves ordinary
attacks, armed counters, Brave strikes, and possible follow-ups before
admitting at most five assists; it never enlarges the hit buffer or
truncates vanilla rounds. If there is no space, there is no assist and no
Moved to Tears bonus. Forecasts and AI simulations use the same
deterministic plan, while real combat resolves the helper rolls in order.
The forecast separately shows the assist count, per-hit damage, and 80%
hit without changing ordinary damage or multiplier badges.

Moved to Tears adds its strongest valid catalog bonus once to the
initiating holder's prepared attack for the whole battle, not once per
helper or strike. It remains active when helpers miss. It does not alter
base stats, the stat screen, helper damage, defense, critical rules, or
weapon EXP. Chain finishers are excluded from Make a Killing rewards;
ordinary finishers remain eligible.

There are no new unit flags, stored chain state, unit/save structure layout,
padding, or save-format changes. The two forecast text workspaces are
UI-only IWRAM BSS; the existing fixed EWRAM overlay offsets are unchanged.
Meditation's Wait bit and the skill/Engage bytes are untouched. New games,
existing ordinary saves, and suspend saves are compatible by layout and
state inspection; no save/load replay was run for this feature, so that
compatibility is not claimed as an emulator-tested load.

#### Reproducible Difficult Prologue scenarios

Start a fresh Difficult Prologue for each case. Except for `stock`, the
following are **artificial emulator RAM fixtures**, not normal chapter
content and not injected skill flags or battle results. Coordinates are
zero-based. When relocating a unit, also clear the old occupancy tile
and set the new tile in `gBmMapUnit` to its deployment ID.

For `hit`, keep Eirika (blue slot 2) at (4,5). Set her HP to 60/60,
Pow 9, Skl 24, Spd 6, Def 6, Luck 21 and sword rank 121. Give her
only an Iron Sword with 25 uses. Move soldier 130 to (5,5) with HP
59/59, Pow 6, Skl 34, Spd 4, Def 5, Luck 20, axe rank 181 and an
Iron Axe with 25 uses. Move Seth (slot 1) to (6,5) with his original
Steel Sword equipped. Before selecting Eirika, set the three 16-bit
RN seeds at 0x03000000 to 1, 0 and 26000 for roll 79. For `miss`,
change the third seed to 26300 for roll 80. Attack from Eirika's
current tile. Cancel and reopen the forecast to check that previewing
does not change the roster or RNG, then confirm the attack.

To test switching targets, start a separate artificial fixture. Place
Eirika at (8,5) with an Iron Sword and rank 121, soldiers 130 and 131 at
(9,5) and (7,5), and Seth at (6,5). Start with the right-hand soldier
selected and switch left. The panel stays on the left. Assist text must
appear to its right without covering the panel, then clear when switching
back. Repeat with Seth at (10,5) to reverse which soldier gets an assist.
Try both standard and extended forecasts. Neither target gets an assist
in the default build.

| case | default HP loss | chain-attack HP loss | moved-to-tears HP loss |
| --- | ---: | ---: | ---: |
| hit | 10 | 15 | 17 |
| miss | 10 | 10 | 12 |
| two | 10 | 20 | 22 |
| followup | 20 | 25 | 29 |
| brave | 28 | 33 | 37 |
| full | 40 | 40 | 40 |
| lethal | 3 | 3 | 3 |
| ranged, acted, moving | 10 | 15 | 17 |
| nonholder, counterholder | 10 | 15 | 15 |
| wrong-range, wrong-class, unarmed, asleep | 10 | 10 | 10 |
| stock | 22 | 22 | 22 |
| ai | 14 | 20 | 22 |

For the active `hit` case, the soldier has 59 maximum HP and the main
attack is 15/15/17 against 5 Def; each successful helper deals 5. The
`two` case adds a second qualifying helper and still applies only one
skill bonus. `miss` uses the 80% boundary and still projects a hit in the
forecast. `wrong-range` leaves Seth at (4,4) with a Steel Sword equipped
and a Javelin behind it, so neither enabled build assists. `full` reserves
all six ordinary slots. `lethal` verifies that only helper strikes occur,
with 32 kill EXP, zero weapon EXP, and no weapon use.

For `stock`, move Seth to (7,5), Wait, then move Eirika to (8,5) and attack
the soldier at (8,6) with a Rapier. This unmodified Prologue route
includes the vanilla critical.

For `ai`, start a fresh artificial fixture. Move Seth to (1,4) and
swap only the character pointers of blue 2 and red 130. Give blue 2
60/60 HP, Spd 2 and Luck 16. Give red 130 at (8,6) 60/60 HP, Pow 10,
Skl 30, Spd 4, Def 11, Anima rank 181 and Fire with 30 uses. Move red
131 to (4,6) and set its class to Paladin, its AI bytes to 6,0,3,0,
its lance rank to 181 and its first item to an Iron Lance with 30 uses.
End the turn. Red 130 should simulate moving to (6,5) and attack from
there. The Fire attack leaves blue 2 at 46/40/38 HP respectively. Check
the projected HP and adjusted attack against actual combat for this seed.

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

### Admiration playtest

Compare a default build and an `admiration` build in the Difficult
Prologue. Use temporary emulator RAM edits for this setup. Coordinates
start at zero in the top left. Vanessa is an extra unit for this test.

1. Put Seth at (4,4), Eirika at (3,4), Vanessa at (2,4) and an enemy
   Soldier with an Iron Axe at (5,4). Give Seth an Iron Sword, 60 HP and
   4 Def. Set up a single counterattack with 12 Atk, 100 Hit and zero Crit.
2. Have Seth attack. The forecast should show 8 incoming damage by
   default and 6 with Admiration. Cancel, reopen and confirm the fight.
   Seth should finish at 52 or 54 HP respectively. His base Def stays 4.
3. Move the allies to (2,4) and (4,2) and repeat. Both are in range,
   but they are separated. Both builds should show and deal 8 damage.
4. With the original pair, add Neimi at (3,5). Two pairs still give
   a single reduction. A rescued, dead or undeployed ally cannot
   complete a pair. An ally who has already acted can.

The game checks the holder's projected position in forecasts, AI
simulations and actual combat. Both allies must belong to the holder's
faction and have `CA_FEMALE` on their character or class. A unit hidden
by fog can support its own faction. The effect adds to physical or
magical battle defense before critical damage is tripled. FE8 attacks
that override defense still do so. Scripted battles, arena, Link Arena
and ballista combat skip the effect. No unit or save layout changes.

### Crimson Cheer playtest

Compare default and `SKILL_TEST_HACK=crimson-cheer` builds in the
Difficult Prologue. Start each case from the original positions with
the original equipment. Coordinates start at zero in the top left.

1. Check the equipment pages before moving. Seth's Avoid changes from
   37 to 47 and Eirika's from 23 to 33. Select one unit, then inspect the
   other. The bonus remains visible. Moving the units apart removes it.
2. Have Eirika Wait at (7,5). Move Seth to (8,5) and attack the Soldier
   at (8,6). The Soldier's Hit changes from 25 to 15. Cancel and reopen
   the forecast, then fight. The same rates apply throughout.
3. Instead, have Eirika Wait at (6,5) and repeat Seth's attack. At two
   tiles apart the Soldier has 25 Hit in both builds.
4. Reverse the roles. Have Seth Wait at (7,5) and Eirika attack from
   (8,5). The Soldier's Hit changes from 39 to 29. Ending the first
   turn without moving either ally also gives Eirika the bonus when
   the Soldier attacks her.

The shared adjacency check uses projected positions in forecasts and
AI simulations. It includes allies who have acted and verifies the
identity of fog-hidden allies against their faction's roster. A trap
marker alone cannot supply a partner. Carried, dead and undeployed units
cannot give or receive the bonus. Link Arena, arena, scripted battles
and ballista combat skip it. The game still clamps effective Hit to
0–100 after applying Avoid. No unit or save layout changes are needed.

`SkillAdjacencyEffect.bonus` replaces `.rawCritBonus` at the same offset.
The effect kind selects Crit or Avoid. Positional initializers retain
their layout. Custom catalogs using the old field name should use
`.bonus` for adjacency effects. `SkillCritEffect.rawCritBonus` is unchanged.

### Alabaster Duty playtest

The checks below are expected behaviour, covered by the host test suite
and not replayed in an emulator. Build the `alabaster-duty`
configuration and start a fresh new game on Difficult.

#### Prologue: forecast, real combat, and inactive cases (expected)

- Move Eirika to (7, 5) and Wait, then attack the adjacent Soldier with
  Seth from (8, 5). Forecast, reopened forecast, and actual combat
  should agree at 11 Crit compared with 6 in the default build.
- Attack the same Soldier from a non-adjacent tile, or use the default
  build: the bonus does not appear.
- Enemy-phase simulations and real attacks against an adjacent Eirika
  should agree at 19 Crit compared with 14 in the default build.
- Select Eirika without moving, then view Seth (or the reverse): the
  hidden, selected partner still counts, so the same 11/19 Crit values
  are expected. Cancelling the selection restores the map entry.

#### Chapter 2: rescued beneficiary (expected)

- Move Eirika to (1, 2) and Wait. Have Franz at (1, 1) rescue her and
  Wait in place next to Seth at (0, 1). Open Franz's equipment page,
  then press A to view Eirika: her Crit should be 14 while carried,
  not 19.

#### Chapter 7, Preparations: first R inspection (expected, not verified)

These checks describe expected behaviour after the Preparations
first-inspection fix. They are covered by the host test suite and
were not replayed in an emulator; before the fix, the first
inspection showed the default-ROM values and reopening showed the
bonus. Build the `alabaster-duty` configuration, reach Chapter 7
Preparations, use Check Map and Formation, place Seth at (2, 16)
beside Eirika at (2, 17), then return to View Map:

- Select Eirika with A to show range, hover Seth, press R and open
  Items on the first inspection: Seth should show 11 Crit, matching
  the value at rest and the default-ROM comparison of 6 without the
  bonus. Close and reopen R without cancelling: the value should
  stay 11, and after cancelling it should still be 11.
- Reverse the roles: select Seth with A, hover Eirika, press R and
  open Items. Eirika should show 19 Crit on first inspection, on
  reopening, and after cancellation, compared with 14 in the
  default build. Neither unit's position changes during the check.

#### Link Arena Practice: adjacency excluded (expected, not verified)

These checks describe expected behaviour after the Link Arena
fix. They are covered by the host test suite and were not replayed
in an emulator; before the fix, the Items pages showed the
adjacency bonus. In a single-console Link Arena Practice match,
put Eirika and Seth in the first two team slots at (7, 9) and
(8, 9):

- Their Items pages should show 14 and 6 Crit respectively, the
  same values as the default ROM, not 19 and 11 with the bonus.
- Seth attacking Franz with an Iron Sword should use 6 raw Crit and
  4 effective Crit in both forecast and real combat, as in the
  default ROM.

### Big Personality playtest

These checks passed in mGBA 0.10.2 on Difficult in Chapter 2 using the
default and `SKILL_TEST_HACK=big-personality` builds. Coordinates are
zero-based. Use temporary emulator RAM edits to set up each case.

1. Set Eirika at (2, 2) to 11 of 16 HP and keep Moulder at (3, 3)
   with a Heal staff. Only the enabled build should show Eirika in
   range and offer Heal on her. Cancel and reopen targeting. HP, EXP,
   staff uses, and the random number sequence should stay unchanged.
   Casting Heal restores Eirika to 16 HP, gives Moulder 11 EXP, and
   spends one charge.
2. Repeat with only Gilliam at (0, 3) wounded, Moulder still at (3, 3)
   (distance 3). Neither build should reach him. Move Moulder adjacent
   to Gilliam and verify both builds can heal him.
3. Give Moulder 8 power and Fortify. Wound Eirika as in step 1 so he
   can open the staff menu. With the menu open, place 65 allies at 7
   of 50 HP within 1–6 tiles, including some at distance 6. In the
   enabled build, all 65 should reach 25 HP even though the UI list
   holds only 64 targets. The default build leaves allies at distance
   6 untouched. Both casts spend one charge, give Moulder 60 EXP,
   and leave his own HP unchanged.

### Aspiring Hero playtest

These checks passed in mGBA 0.10.2 on Difficult in the Prologue.
Compare the default and `SKILL_TEST_HACK=aspiring-hero` builds using
the same positions and weapons. Coordinates are zero-based.

The forecast shows effective Hit. To inspect raw stats in a debugger,
read signed halfwords in `gBattleActor` and `gBattleTarget` at offsets
`0x60` for Hit and `0x62` for Avoid. Effective Hit is at `0x64`.
In isolation, Eirika gains 20 raw Hit and loses 10 raw Avoid, with a
floor of zero Avoid. Her displayed Hit can already be capped at 100%.

#### Controller-only isolation check

The two starting soldiers are adjacent, so moving Seth away alone
cannot isolate Eirika’s opening attack.

1. Move Seth to (2, 4), choose Wait and end the turn. Leave Eirika
   at (4, 5). On turn 2, have her attack the survivor at (5, 5).
2. The soldier shows 51% Hit with Aspiring Hero and 41% in the
   default build. Eirika has 148 raw Hit and 13 Avoid with the
   skill, compared with 128 and 23 in the default build. Cancel,
   reopen the forecast and resolve the attack. The values stay
   the same across all three calculations.
3. For a blocked case, start fresh and end turn with Seth at (4, 4).
   In the first enemy attack, the soldier has 39% effective Hit in
   both builds. Check this in battle memory during enemy phase.

#### Fog regression

1. Start fresh. Before moving Seth, set `gPlaySt.chapterVisionRange`
   at offset `0x0D` to 5 in temporary emulator RAM. Move Seth to
   (2, 4) and choose Wait. Have Eirika attack the soldier at (8, 6)
   from (8, 5). The enemy at (9, 6) is hidden but still blocks the
   skill because it stands beside the target.
2. Check the forecast, cancel, reopen and resolve. The soldier
   shows 39% Hit. Eirika has 128 raw Hit and 23 Avoid in memory.
3. Repeat from a fresh start with vision 6. The enemy at (9, 6)
   is visible and the same values apply in both builds.

### Blinding Flash playtest

These checks passed in mGBA 0.10.2 on Difficult in the Prologue with
the default and `SKILL_TEST_HACK=blinding-flash` builds. Start a fresh
game for each case. Coordinates are zero-based. In player combat,
cancel and reopen the forecast, then resolve the attack. The raw Hit,
raw Avoid and effective Hit values should agree across all three
calculations. See the Aspiring Hero playtest above for memory offsets.

1. Move Seth to (2, 4) and Wait. Have Eirika attack the enemy at (8, 6)
   from (8, 5). The foe has 2 Avoid by default and 0 with the skill,
   even with another enemy at (9, 6). Eirika's Hit stays capped at
   100% in both forecasts.
2. End turn with Eirika at (4, 5) and Seth at (4, 4). The enemy
   initiates with 39% Hit in both builds. Eirika's counterattack
   leaves the enemy's Avoid at 2.
3. Move Seth to (2, 4), Wait and end turn. On turn 2,
   verify the surviving enemy at (5, 5). In temporary emulator RAM,
   give Eirika a Light Brand in slot two and A swords, and the foe a
   Hand Axe in slot one and A axes. Attack with the Light Brand from
   (4, 4). Eirika has 88 raw Hit in both builds. With 6 Avoid by
   default and 0 with the skill, displayed Hit rises from 82% to 88%.

### Charmer playtest

Compare the default and `SKILL_TEST_HACK=charmer` builds in mGBA 0.10.2.
Start the Prologue on Difficult with a disposable save. Coordinates are
zero-based. These temporary emulator edits keep the combatants alive and
give the enemy enough Crit to show the difference.

1. Give Eirika (slot `0x02`) and the enemy at (8, 6) (slot `0x82`) 60
   current and maximum HP and 11 Def. Give the enemy 40 Skl. Mark the
   enemy at (9, 6) hidden and undeployed and clear its map occupancy.
2. Move Seth to (2, 4), Wait and end the turn with Eirika at (4, 5).
   The enemy attacks her from (5, 5). Its raw Crit is 20 and effective
   Crit is 15 in both builds. Inspect the enemy's battle unit at offsets
   `0x66` and `0x6A`, respectively.
3. On turn 2 restore the enemy's Skl to 40 after the game caps it.
   Attack from (4, 5), cancel the forecast, reopen it and resolve the
   fight. The enemy keeps 20 raw and 15 effective Crit by default.
   Charmer lowers those values to 10 and 5 in both previews and combat.
4. Repeat from a fresh game and end turn 2 instead of attacking. The AI
   simulation and enemy attack show the same reduction. Fighting another
   unit before the rematch restores the first enemy's usual Crit.
5. Try Suspend on turn 2 before editing Skl. Reset, choose Resume Chapter
   and repeat step 3. The reduction survives. Resuming a suspend created
   before Charmer starts with empty history and requires a new fight
   before the reduction applies.
6. Choose Restart Chapter after the first fight. Reapply the temporary
   stat edits and repeat steps 2 and 3. The first fight again shows
   15 effective Crit and the rematch shows 5.

### Single-Minded playtest

`single-minded` grants Ivy's Single-Minded (skill 31) to Eirika for
testing. She gains 20 raw Hit against the last opponent she fought.
The bonus applies whether she initiates or counters. It uses deployment
IDs, so two opponents with the same character data are distinct. Each
holder checks their own history. An opponent attacking somebody else
does not erase Eirika's memory of that opponent.

Use the Difficult Prologue setup in the Charmer playtest above. Give
Eirika an Iron Sword and the soldier an Iron Sword, both with sufficient
rank. Use 60 HP on both units to keep them alive. End turn 1 with
Eirika at (4,5) and Seth at (2,4). The first attack gives no bonus.
On turn 2 attack the same soldier. Check Eirika's raw Hit against the
default ROM. It should increase by 20 in both forecasts and in combat.
Displayed Hit still caps at 100. Cancel and reopen to confirm the same
result. End the turn without attacking for an enemy-initiated rematch.
Fighting a different unit replaces the remembered opponent. Previewing
a different unit leaves it intact.

The skill shares Charmer's history, exclusions and suspend limit below.
There are no new unit or save fields. Chapter starts, restarts and
ordinary loads clear history. A suspend without a saved entry starts
that holder with no remembered opponent.


### Charmer memory and saves

The current link map places the 256-byte opponent table at
`0x030067B0–0x030068AF` in IWRAM. A deployment ID indexes the table
and zero means no opponent. The unit-loading buffer stays at
`0x0203EFB8`, outside the table. Chapter starts, restarts and ordinary
loads clear history. Changing factions moves references to the new slot.
Retiring a unit clears its entry and every reference to that slot.

The unit and packed unit layouts are unchanged. Each suspend block
remains `0x1F78` bytes. Its former `wmMonsterUnit` area at `0xAE0` now
has the name `mapRecords`. The two dungeon records still occupy the first
`0x18` bytes. The previously unused `0xAF8–0xB13` holds a `CHR1` tag, the
save time and up to ten pairs of holder and opponent IDs. A missing tag
or mismatched time clears history. Only living holders and opponents
present in the suspend qualify. If more than ten holders qualify, the
current action's participants have priority, followed by ascending
deployment ID. Other holders resume with empty history.

### Contemplative playtest

Compare the default and `SKILL_TEST_HACK=contemplative` builds in mGBA
0.10.2. Start a fresh Difficult Prologue for each case. Coordinates are
zero-based. All three cases use the original unit stats and equipment.

1. Have Eirika Wait at (4, 5). Open her stat screen with R. The default
   build shows 3 Def. Contemplative shows 3 Def with a green +2. Close
   the screen, move Seth to (2, 4) and Wait. Both enemy attacks use 12
   Atk against 3 or 5 Def. In the tested sequence the first attack hits
   for 9 or 7 damage and the second misses. Eirika starts turn 2 with
   7/16 HP by default or 9/16 HP with the skill. Her Def returns to 3.
2. Leave Eirika idle, move Seth to (2, 4) and Wait. Use End from an
   empty square. Both builds use 3 Def and Eirika ends at 7/16 HP.
3. Repeat case 1 and Suspend after Eirika waits, before moving Seth.
   Resume Chapter preserves the bonus. Restart Chapter clears it.

### Contemplative state and catalog

`US_WAIT_DEFENSE` uses previously unused bit 28 of `Unit.state` at
`0x0C`. The Wait menu sets it only for a qualifying holder. It expires
at the start of the holder's next phase, even while rescued. New units,
ordinary loads and chapter restarts begin with the bit clear. Suspend
already copies the entire state word at packed unit offset `0x04`.
Existing saves keep their layouts and pre-skill suspends grant no bonus.
The unit's base Def, item bonuses and status slot are unchanged.

`SkillDef.bonus` is the signed byte at offset 3 previously named
`rangeBonus`. Heal range and Wait defense interpret it according to
their effect kind. Positional initializers retain the same layout.
Custom catalogs using `.rangeBonus` should use `.bonus` instead.

### Divinely Inspiring playtest

Compare default and `SKILL_TEST_HACK=divinely-inspiring` builds in
mGBA. Start a fresh Difficult Prologue for each case. Coordinates are
zero-based. Memory offsets are signed halfwords in `gBattleActor` and
`gBattleTarget`: `0x5A` raw Attack, `0x5C` raw Defense.

1. Have Eirika Wait at (7, 5). Attack the Soldier at (8, 6) with Seth
   from (8, 5). With the skill, Seth's Attack and Defense should read
   26 and 12 instead of 23 and 11, his hits should deal 21 instead of
   18, and the Soldier's hits should deal 0 instead of 1. Hit, Avoid,
   and Crit should match the default build. Cancel, reopen the
   forecast and resolve.
2. Start fresh and have Eirika Wait at (6, 5), two tiles from Seth.
   Repeat the attack: both builds should show Seth at 23 Attack and 11
   Defense, dealing 18 and taking 1.
3. Have Seth Wait at (7, 5) and attack with Eirika from (8, 5). The
   holder does not benefit from her own skill, so Eirika should stay at
   12 Attack and 3 Defense in both builds.
4. In a temporary RAM fixture that makes an enemy initiate against an
   ally adjacent to Eirika, the AI simulation and real combat should
   show the same modified stats, and a controlled noncritical hit with
   sufficient HP and positive baseline damage should lose 1 less HP.
   Move the source away for the control. Previewing must not alter
   RNG sequence, live units, grids, inventory, or Charmer history
   beyond normal first-equip reordering.

For a disposable build in the upgraded Pi container, run
`fe8-build --playtest default divinely-inspiring`. The built-in trials
cover cases 1 and 3. Compare the attack and defense fields in the two
`seth.json` and `eirika.json` files. Cases 2 and 4 need separate setups.
In a controlled enemy-phase test at (4, 4), Seth began with 60 HP and
4 Defense. With a 13 Attack enemy at (5, 4), a guaranteed noncritical
hit left Seth at 51 HP by default and 52 HP with Eirika at (3, 4).
Moving Eirika to (2, 4) left Seth at 51 HP in both builds.

For a Stone regression, give the opponent Stone and put an allied
aura source next to that opponent. With zero Resistance on the unit
facing Stone, the forecast and actual damage must both stay at zero.
The Stone wielder still gets the defensive bonus.

The modifier is applied to raw Attack and Defense after normal raw
stats and before effective stats, special overrides, and critical
damage, so FE8 damage flooring, caps, effectiveness, crit
multiplication, and no-counter sentinels are preserved. Hit, Avoid,
Crit, attack speed, range, inventory, live stats, RNG, and history
are unaffected by the aura itself.

### Disarming Sigh playtest

Compare default and `SKILL_TEST_HACK=disarming-sigh` builds in mGBA.
Start a fresh Difficult Prologue for each case. Coordinates are
zero-based. Memory offsets are signed halfwords in `gBattleActor` and
`gBattleTarget`: `0x60` raw Hit, `0x62` Avoid, `0x64` effective Hit.

1. Have Seth Wait at (7, 5). Attack the Soldier at (8, 6) with Eirika
   from (8, 5) using her Rapier. The Soldier's raw Hit should fall from
   62 to 42. Eirika's 23 Avoid brings the displayed Hit from 39 to 19.
   Cancel, reopen the forecast and resolve. Allow for the normal
   weapon slot reordering on first equip.
2. Start fresh and end the first turn without moving either ally.
   Compare the Soldier's AI simulation and real attack against Eirika:
   the same penalty should apply on the enemy phase.
3. Have Eirika Wait at (7, 5) and attack with Seth from (8, 5). Neither
   combatant holds the skill, so the Soldier's Hit should remain 25 in
   both builds. In a separate temporary fixture, give Eirika's opponent
   the female flag on the character or class and compare against the
   matching default control: the skill should have no effect.
4. Check a ranged male attacker against a holder who cannot counter.
   The penalty still applies, native no-counter `0xFF` display values
   are preserved, and forecast cancellation and reopening leave state
   and RNG identical.

The modifier is applied to raw Hit after normal raw stats and other raw
Hit bonuses and before effective Hit subtracts Avoid and clamps to
0-100, so 130 raw Hit against 15 Avoid gives 100 by default and 95 with
the skill, not 80. A raw Hit of 12 falls to 0 without underflow.

### Energized playtest

Compare default and `SKILL_TEST_HACK=energized` builds in a fresh
Difficult Prologue. Seth starts at (4, 4) with 13/30 HP and a
Vulnerary (3 uses) in his third item slot. His base Str is 14.
Coordinates are zero-based.

1. Move Seth to (7, 5), use the Vulnerary on himself, then Wait to
   finish Canto at (7, 5). He heals 13 to 23 HP and the Vulnerary
   falls to 2 uses in both builds. His status screen shows 22 Attack
   by default and 24 with Energized. Have Eirika Wait at (2, 4). During the enemy
   phase the Soldier at slot `0x82` initiates against Seth (slot `0x01`)
   with 12 Attack / 5 Defense by default, Seth showing 23 Attack / 11
   Defense by default and 25 Attack / 11 Defense with Energized. His
   counter hits deal 18 by default and 20 with Energized. Hit, Avoid,
   and Crit are unchanged. On player turn 2 the bonus is gone and
   Attack is 22 again.
2. Choose Wait directly. Seth stays at 13 HP with 3 uses,
   and the enemy phase shows 23 Attack in both builds.
3. Suspend after the item use and Canto, before Eirika acts. Resume
   Chapter preserves the bonus. Restart Chapter clears it. An ordinary
   save and load also clears it (the packed save only restores a fixed
   set of state flags).
4. Zero healing, a staff or a Refresh grants no bonus. A refreshed
   holder keeps an existing bonus. Light Brand and Wind Sword show
   their melee Attack in the status screen. Their ranged attacks and
   Runesword gain nothing. A unit with a Magic label shows its normal
   Magic on both the stat screen and the sorted unit list.

For a disposable build in the upgraded Pi container, run
`fe8-build --playtest default energized`. The built-in smoke tests
skip healing items. Run the cases above separately using the two
ROMs and their matching maps from the printed output directory.

Energized uses previously unused bit 29 of `Unit.state` at `0x0C`,
set on the `gBattleActor` copy during item use so the normal state
copy-back preserves it. It expires at the start of the holder's next
phase, even while rescued. No `Unit`, `BattleUnit`, or packed save
layout changes. New units, ordinary loads, and chapter restarts begin
with the bit clear, and suspend copies the state word verbatim.
Base Str, caps, level-ups, staff amount and range, and status slots
are unchanged.

### Expertise playtest

[Jean's Expertise](https://fe17.triangleattack.com/characters/jean)
doubles the class contribution to growths in Engage. Regular FE8 level-ups
use personal growths alone. This adaptation adds only the extra class
contribution to a holder's rates. The formula for each stat is
`max(0, personal + (multiplier - 1) * current class growth)`. With a
multiplier of 2, Eirika's starting rates are as follows, in roll order.

| Growth (%) | HP | Power | Skill | Speed | Defense | Resistance | Luck |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Personal | 70 | 40 | 60 | 60 | 30 | 30 | 60 |
| Lord | 90 | 45 | 40 | 45 | 15 | 20 | 40 |
| With Expertise | 160 | 85 | 100 | 105 | 45 | 50 | 100 |

In Pi, run `make test TEST=test_bmskills_adapter_expertise` and
`fe8-build --playtest default expertise` separately. The built-in smoke
checks cover combat and AI. To exercise a level-up, use the two ROMs and
their matching maps in mGBA. Start a fresh Difficult Prologue with a
disposable save for each run. Coordinates are zero-based.

1. At the first player phase, set only Eirika's EXP byte to 99 (`0x63`)
   at `gUnitArrayBlue + 0x48 + 0x09`. Have Seth Wait at (7, 5).
   Move Eirika to (8, 5) and attack the Soldier at (8, 6) with her
   Rapier. Cancel and reopen the forecast. Both previews should match
   and leave EXP, stats, and the random number state unchanged.
2. Confirm the attack. In the tested opening sequence Eirika gains
   32 EXP and reaches level 2 with 31 EXP in both builds. With rolls
   of 26, 34, 3, 59, 21, 88, 87, she ends with 17 HP and 5 Luck by
   default and 18 HP and 6 Luck with Expertise. Both runs end with
   5 Power, 9 Skill, 10 Speed, 4 Defense, and 1 Resistance.
3. For a control, restart and set only Seth's EXP to 99 at
   `gUnitArrayBlue + 0x09`. Have Eirika Wait at (7, 5) and attack the
   same Soldier with Seth from (8, 5). His gains should match across
   builds. Giving another character Eirika's class alone grants no bonus.

Battle and direct level-ups use the same rolls. Growth above 100% can
give multiple points before stat caps apply. Metis's Tome adds five
points to the first pass only. A blank level gets the usual two retries,
each stopping at the first gain. The highest granted multiplier wins.
Repeated grants do not stack. Link Arena and generic class-based enemy
autoleveling are unaffected. Existing levels and stats are preserved.
Unit, BattleUnit, regular save, and suspend layouts are unchanged.

### Fair Fight playtest

In Pi, run `fe8-build --playtest default fair-fight`. The command prints
the path to the screenshots and combat JSON. Compare `1/eirika.json`
(default) with `2/eirika.json` (Fair Fight). The first entry is the
initiator and the second is the defender. Check both `raw` and `hit`.
The standard smoke test checks forecast consistency but does not assert
the skill-specific numbers.

Start each case in a fresh Difficult Prologue. Coordinates are zero-based.

1. Have Seth Wait at (7, 5). Eirika attacks the Soldier at (8, 6)
   from (8, 5) with her Rapier. Her raw Hit rises from 128 to 143
   while effective Hit stays at 100. The Soldier's raw Hit rises from
   62 to 77 and effective Hit from 39 to 54 against Eirika's 23 Avoid.
   Cancel, reopen and confirm. Both forecasts and real combat should
   agree. Preserve preview RNG and live state apart from normal
   first-equip reordering.
2. Swap roles. Have Eirika Wait at (7, 5) and attack with Seth
   from (8, 5). The Soldier stays at 25 effective Hit in `seth.json`.
   Separately, end turn without moving either ally. The Soldier
   attacking Eirika stays at 39 Hit in `enemy.json`. Compare the AI
   simulation with real combat.
3. For a no-counter control, remove the Soldier's weapons in temporary
   RAM before the first forecast in both ROMs. Check that the defender
   has no counter, both raw Hit values match between builds and the
   defender's forecast shows dashes.
4. To see the bonus on both sides without the 100 Hit cap, repeat the
   enemy-phase check with a temporary copy of the Soldier's character
   data in RAM. Set only the copy's character ID to Eirika's, then give
   the Soldier 20 Speed and 10 Luck in the unit record. The Soldier's
   effective Hit rises from 44 to 59 and Eirika's from 78 to 93. Both
   have the skill, so this also checks that the bonus applies only once.

For memory checks during the forecast, use the matching linker map.
In each of `gBattleActor` and `gBattleTarget`, read `weapon` at `0x48`
as an unsigned halfword and `canCounter` at `0x52` as one byte. The
next byte holds the weapon triangle Hit modifier. Raw Hit, Avoid and
effective Hit are signed halfwords at `0x60`, `0x62` and `0x64`.

### Fairy-Tale Folk playtest

`fairy-tale-folk` grants skill 16 to Seth by character. The two-tile range
and +2 Attack are in `include/skill_grants_catalog_fairy_tale_folk.h`.
Two distinct living, deployed allies of Seth's faction must each be one
or two tiles from his combat position by Manhattan distance. They must
share an edge with each other. Exactly one needs `CA_FEMALE` on the
character or class. An unflagged ally counts as male. The holder's own
gender is irrelevant. Already-acted allies count. Rescued allies do not.

In Pi, run `fe8-build --playtest default fairy-tale-folk`. The stock
Difficult Prologue has only two blue units, so the builds should agree.
Use temporary RAM fixtures in a fresh Prologue for the following checks.

1. Have Eirika wait at (7, 5). Give the Soldier at (8, 6) 60 HP and
   place an already-acted blue Franz at (6, 5) on both the roster and
   unit map. Attack from (8, 5) with Seth's Steel Sword. Attack should
   rise from 23 to 25 and first-hit damage from 18 to 20. Seth's
   Defense stays 11 and the Soldier keeps 12 Attack and 5 Defense.
   Cancel and reopen the forecast. Check live units and RNG for changes,
   then confirm actual damage. A second male ally at (7, 4) adds nothing.
2. With just one extra ally, put Franz at (8, 4) instead for a diagonal
   pair. Or move Eirika to (6, 5) and Franz to (5, 5) so Franz is out
   of range. Test two female allies and two male allies separately.
   Each control should give 23 Attack and 18 damage.
3. Repeat on enemy phase with Seth able to counter. Confirm the AI
   forecast and real combat use the same +2. Try moving a holder into
   and out of range. In fog, a hidden red ally with a live unit marker
   still counts. A trap marker alone or a stale occupant must fail.
4. Check physical and magical attacks, an unarmed foe and a follow-up.
   Each legal strike uses the modified Attack once, including both Brave
   strikes. Check normal critical multiplication, damage limits and
   durability. Stone, HP-halving weapons and no-counter sentinels keep
   their original results. Staff actions, map-only stats, scripted
   battles, obstacles, ballista, arena and Link Arena are excluded.

The bonus uses temporary battle data. Unit, save and suspend layouts
are unchanged.

### Fell Protection playtest

`fell-protection` grants skill 17 to Eirika by character. An ally on
the same faction one orthogonal tile away gains +1 Attack and +3
Defense in ordinary map combat. Use the combatants' projected positions.
The holder cannot benefit from her own aura or supply it to her opponent.
Multiple grants or holders of one aura give one bonus. Distinct aura IDs
add once each.

Already-acted sources count. Dead, rescued, undeployed, unavailable and
stale map entries do not. In fog a hidden source needs both a unit marker
and a live ally at the same coordinates. A trap marker alone fails.

Run these commands separately from `/work` in Pi.

```bash
make test TEST=test_bmskills_adapter_fell_protection
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default fell-protection
```

To replay a build, use the printed ROM directory for `DIR` and keep
each ROM with its matching map.

```bash
fe8-playtest DIR/default.gba --compare DIR/fell-protection.gba
```

The smoke check prints Soldier Hit values. For this skill, compare
`attack` and `defense` in the first entry of `1/seth.json` and
`2/seth.json` in the printed screenshot directory. Check the same
fields in `1/eirika.json` and `2/eirika.json` for the self control.

Start a fresh Difficult Prologue for each case. Coordinates are zero-based.

1. Have Eirika wait at (7, 5). Use Seth's Steel Sword from (8, 5)
   against the Soldier at (8, 6). Seth's Attack / Defense should change
   from 23 / 11 to 24 / 14. The Soldier stays at 12 / 5. Normal damage
   per hit changes from 18 to 19 outgoing and from 1 to 0 incoming.
   Cancel, reopen and resolve. In the stock replay the Soldier missed
   and lost all 22 HP in both builds.
2. Have Eirika wait at (6, 5) instead. At distance two, Seth stays at
   23 / 11 in both builds. A diagonal source should also give no bonus.
3. Have Seth wait at (7, 5) and Eirika attack from (8, 5). Eirika
   stays at 12 / 3 because she cannot grant herself the aura.
4. For a controlled damage check, use temporary RAM changes. Place Seth
   at (4, 4) with an Iron Sword, the Soldier at (5, 4) with an Iron Axe
   and Eirika at (3, 4). Remove the enemy at (9, 6) from play. Update
   the unit map for all four changes. Give both combatants
   60 HP, 6 Str, 30 Skl, 1 Spd, 4 Def, 3 Res and 16 Lck. Set Seth's
   sword rank to A. Check for one hit per side at 100 Hit and 0 Crit.
   In the default build Seth has 12 / 4 and the Soldier has 13 / 6.
   Seth should lose 9 HP and the Soldier 6. With Fell Protection Seth
   loses 6 and the Soldier 7. For enemy phase, set the Soldier's movement
   bonus to −5 so he stays in place. End the turn and compare the AI
   simulation with the real attack. Moving Eirika to (2, 4) should
   restore the original damage in either phase.

The mixed host fixture uses test amounts. From a base of 20 / 10, Seth
gets 22 / 14 with Knoll or a Shaman, 25 / 12 with Eirika and 27 / 16
with both auras. A second Shaman adds nothing.

A defender unable to counter keeps the Defense bonus. Stone, Luna and
HP-halving weapons retain their special damage rules. The aura leaves
map stats, staves, scripted battles, Link Arena, ballista, arena and
obstacle combat alone. It uses temporary battle data. Unit, BattleUnit,
regular save and suspend layouts are unchanged.

### Generosity playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_generosity
make test TEST=test_bmskills_adapter_energized
make test TEST=test_bmskills_adapter_mixed_full
make test TEST=test_skill_phase_start
fe8-build --playtest default generosity
```

Use the printed directory for `DIR` to repeat the combat smoke checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/generosity.gba
```

To check item sharing, start a fresh Difficult Prologue in each build.
Coordinates are zero-based. These steps use normal play.

1. Have Eirika Wait at (4, 5). Move Seth to (2, 4) and Wait. In the
   tested sequence one enemy attack hits and one misses. Eirika starts
   turn 2 at 7/16 HP. Seth is at 13/30 HP.
2. Move Seth to (4, 4), choose Item, use his Vulnerary and Wait in place
   after Canto. Check Eirika's HP by moving the cursor over her. She
   stays at 7/16 by default and reaches 16/16 with Generosity. Seth
   reaches 23/30 and the Vulnerary drops from 3 uses to 2 in both builds.
3. Repeat from a fresh start, using the item at (3, 4) on turn 2.
   Eirika is diagonal and stays at 7/16 in both builds. Cancelling
   before use or choosing Wait instead leaves HP and charges unchanged.

For a controlled turn 1 check, move Eirika to (6, 5) and Wait. Set
her current HP to 3 in emulator RAM. Move Seth from (4, 4) to (7, 5)
and use his Vulnerary. Eirika stays at 3 by default and reaches 13
with Generosity. Repeat with Seth starting at 29/30. His gain of 1
raises Eirika to 4 with Generosity. Without the HP edit Eirika starts
at 16/16 and cannot recover any HP.

The mixed host fixture grants 50% through both Seth and the Paladin
class. A gain of 9 heals each eligible ally for 4 once. A gain of 1
heals for 0. Seth keeps Energized's +4 Attack. Other Paladins share
healing without gaining Energized.

### Gentle Flower playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_gentle_flower
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default gentle-flower
```

Use the printed directory for `DIR` to repeat the standard smoke checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/gentle-flower.gba
```

Start a fresh Difficult Prologue in each build for every route below.
Coordinates are zero-based. Have Eirika Wait on her tile, then move Seth
to the indicated tile, choose Item, use his Vulnerary and Wait after
Canto. Seth starts at 13/30 HP. These routes use only controller inputs.

| Distance | Eirika | Seth | Default HP | Gentle Flower HP |
| --- | --- | --- | --- | --- |
| 1 | (6, 5) | (7, 5) | 23 | 28 |
| 2 straight | (5, 5) | (7, 5) | 23 | 28 |
| 2 diagonal | (4, 5) | (3, 4) | 23 | 28 |
| 3 | (4, 5) | (7, 5) | 23 | 23 |

Both builds spend one charge, leaving two. Waiting without using the
item or cancelling before use leaves Seth at 13 HP with three charges.

For controlled checks, use temporary RAM changes on the adjacent route.
With Seth at 18/30 HP, the default reaches 28 and Gentle Flower reaches
30. At 29/30 both reach 30. The alternate Vulnerary or a second nearby
holder gives the same 23/28 result as the first route. Using the last
charge removes the item. An Elixir restores 30 HP in both builds. With
no holder or only Seth holding the skill, a Vulnerary heals him to 23.

For the enemy phase, give enemy slot 130 at (8, 6) a Vulnerary and
4/20 HP. Give enemy slot 131 Eirika's character identity to grant the
skill and update the unit map when repositioning it. With the holder
at (9, 6), the item user stays in place. With the holder at (9, 8),
allow the item user to move to (9, 7) before healing. Both cases end
at 14 HP by default and 19 with Gentle Flower. Keep the user at (8, 6)
and the holder at (7, 8) for a distance-three control. Both end at 14.

### Knightly Escort playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_knightly_escort
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default knightly-escort
```

Substitute the printed directory for `DIR` to repeat the combat checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/knightly-escort.gba
```

Start a fresh Difficult Prologue for each route in each build. Use
zero-based coordinates. As an inactive control, have Seth Wait at (7,5)
and Eirika attack the Soldier at (8,6) from (8,5). The Soldier shows
39 Hit in both builds.

Vanessa and Tana are absent from the Prologue. For the following RAM
fixtures use a disposable game. After the first Wait, copy Eirika's
unit into each unused blue slot indicated below. Set the character
pointer, deployment ID, coordinates, acted flag and unit-map entry.
Keep the copied class and stats. Leave combat stats and RNG untouched.

- Holder route. After Seth waits at (7,5), add Vanessa in slot 3 at
  (8,4) and Tana in slot 4 at (9,4). Repeat Eirika's attack. Her raw
  Hit/Avoid changes from 128/23 to 133/28. Her displayed Hit stays
  at 100 and the Soldier's Hit falls from 39 to 34. With Vanessa
  alone the bonus disappears.
- Recipient route. Have Eirika Wait at (6,5). Replace only the character
  pointer in Seth's slot with Vanessa's and add Tana in slot 3 at (4,5).
  Move Vanessa from (4,4) to (8,5) and attack the Soldier. Her raw
  Hit/Avoid changes from 122/37 to 127/42. Both women are two tiles
  from Eirika. With Tana at (3,5) the bonus disappears.

Cancel and reopen each forecast. Check for unchanged live units and RNG
and confirm real combat matches the forecast. See
`tests/test_bmskills_adapter_knightly_escort.c` for fog and movement tests.

### Get Behind Me! playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_get_behind_me
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default get-behind-me
```

Substitute the printed directory for `DIR` to repeat the combat checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/get-behind-me.gba
```

Start a fresh Difficult Prologue in each build for every route. Use
zero-based coordinates. Have Seth Wait at (7,5), then have Eirika Wait
on the indicated tile. Two enemies attack Seth. Check Eirika's Atk on
the Items page of the status screen on turn 2.

| Eirika | Distance | Default | Get Behind Me! |
| --- | ---: | ---: | ---: |
| (6,5) | 1 | 11 | 14 |
| (5,5) | 2 | 11 | 14 |
| (4,5) | 3 | 11 | 11 |

Eirika's base Strength remains 4. Ending the phase without another
attack leaves turn-3 Atk at 11 in both builds. To test a direct attack
on the holder, swap the first route's positions. With Seth at (6,5)
and Eirika at (7,5), the enemies attack Eirika. Her Atk stays at 11.

On the adjacent route, reset at the start of blue turn 2 and choose
Resume Chapter. The enabled build should still show 14 Atk. End the
phase and verify normal expiry. Restart Chapter should return to turn 1
with the flag clear. Use a disposable save for this check.

For controlled RAM checks, repeat the adjacent route from a fresh start.

- Set `gPlaySt.chapterVisionRange` to 1 before either unit moves.
  The enemies move out of fog to attack Seth. Expect the same turn-2
  result as in clear weather. For a same-phase counter, also move
  enemy 131 from (9,6) to (5,6) before acting. Update the old and new
  unit-map cells when moving any unit. Enemy 130 attacks Seth first.
  Eirika counters enemy 131 with 12 Atk by default and 15 with the skill.
- In clear weather, move the boss from (10,8) to (6,6) on turn 2. Attack
  from (6,5). Eirika has 12 Atk by default and 15 with the skill before
  the boss's 4 Def. Cancel and reopen. Check that the forecast and RNG
  remain stable and that real combat agrees.

### Make a Killing playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_make_a_killing
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default make-a-killing
```

Substitute the printed directory for `DIR` to repeat the paired combat checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/make-a-killing.gba
```

Start a fresh Difficult Prologue in each build for each route. Use a disposable
save and zero-based coordinates. These **artificial RAM fixtures** start with
1234G and 100 Luck on the attacker or counterattacker unless specified. The
high Luck guarantees a payout for an eligible kill.

- Give the Soldier at (8,6) 1 HP. Move Seth from (4,4) to (8,5) and attack.
  Expect 1734G with the skill and 1234G by default. Repeat with 0 Luck or
  with the Soldier at 60/60 HP. Both builds should stay at 1234G. To check a
  nonholder, equip Eirika's Rapier before moving her from (4,5) instead.
- Repeat Seth's 1 HP target route with an occupied regular ballista at (8,6).
  Set the Soldier's `US_IN_BALLISTA` bit and ballista index to match the trap.
  His inability to counter does not prevent a payout. Firing a ballista does.
- Starting at 999850G reaches the 999999G cap. A full purse stays full.
- For the counter kill, clear Soldier 131 and the unit-map cell at (9,6).
  Set Soldier 130 at (8,6) to 12 HP and 75 Skill so he attacks despite Seth's
  high Luck. Have Seth wait at (7,5), then Eirika at (5,5). Expect 1734G
  after Seth's counter in the enabled build and 1234G by default.
- Preview, cancel, reopen and AI simulation never change gold or advance
  reward RNG. An eligible real kill at 1 through 99 Luck consumes one RN
  after normal combat and level-up rolls. Luck <= 0 and Luck >= 100 consume
  no reward RN.

See `tests/test_bmskills_adapter_make_a_killing.c` for the active/inactive
adapter cases and whole-state preservation checks.

`meditation` grants Meditation (skill ID 23) to Eirika by character only,
as Jade's FE8 playtest stand-in. The catalog stores +2 Res in
`include/skill_grants_catalog_meditation.h`; the default catalog is empty.
Choosing Wait in place or after movement, without attacking or using an
item, sets the shared `US_WAIT_DEFENSE` marker (bit 28 of `Unit.state`)
for one turn, through the intervening enemy phase and any combats,
counters, follow-ups, Dance, or refreshed action. End Turn, cancel,
attack, staff or item use, trading alone, automatic action completion,
and post-action Canto Wait do not activate it. A second Wait cannot
stack it, and it expires at the start of the holder's next faction tick,
even while rescued or unavailable.

The bonus applies only to effective map Res: it stacks once with an
equipped item's Res, Barrier/Pure Water, and normal terrain, and the
usual damage floor, special weapon overrides, and Barrier decay still
apply. Physical defense, raw unit stats, growths, caps, HP apart from
normal damage, equipment, and RNG are unchanged. Offensive staff
accuracy uses effective target Res, so +2 Res lowers unclamped accuracy
by 10 percentage points; staff range, healing, existing immunities, and
hit rolls are unchanged. Arena, Link Arena, preparations, ballista fire,
and scripted combat do not get the combat bonus. Contemplative alone
gives Def; Meditation alone gives Res; both can coexist with different
amounts. The marker is shared, so a preexisting Contemplative flag can
qualify if the loaded catalog now grants Meditation to that holder.
No layout or migration is needed: new games, ordinary loads, and
chapter restarts start clear, while suspend/resume copies the full
state word and retains a qualifying Wait.

### Meditation playtest

In Pi, run each command separately from `/work`.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_meditation
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default meditation
```

Substitute the printed directory for `DIR` to repeat the paired checks.

```bash
fe8-playtest DIR/default.gba --compare DIR/meditation.gba
```

The paired Prologue replay script (15 cases: wait, moving, physical,
barrier, double, end, cancel, attack, item, canto, nonholder, dance,
rewait, suspend, restart) is supplied with the acceptance kit and is
run against the same `DIR`.

Start a fresh Difficult Prologue in each build for each route. Use a
disposable save and zero-based coordinates. The active fixture is an
**artificial RAM fixture**: Eirika waits at (4, 5), Seth retreats to
(2, 4) and waits, and slot 130 at (8, 6) has Fire with Anima rank, 10
Pow, 30 Skl, 4 Spd and 11 Def, with its companion removed. Both
combatants have 60 HP, Eirika has 2 Spd and 16 Luck. Check +2 magic
defense in AI and actual combat and two fewer HP lost per hit; turn 2
expires it. The Barrier fixture starts at four and decays to three.
Follow-up, moving Wait, Dance, re-Wait and suspend/resume each test a
separate failure mode. The Dance case refreshes a waiting Eirika to
attack a relocated Fire user and checks forecast, cancel, reopen, live
state, RNG and actual counter.

Inactive controls: End Turn without Wait, cancel, nonholder, attack
without Wait, Vulnerary use and post-item Canto Wait must show no
difference. With untouched physical enemies, Eirika waits at (4, 5)
and Seth waits at (2, 4). Expect 3 physical Def and 7/16 HP on turn 2
in both ROMs. Restart clears the flag.

See `tests/test_bmskills_adapter_meditation.c` for the active/inactive
adapter cases and whole-state preservation checks.

### Self-Improver playtest

`SKILL_TEST_HACK=self-improver` grants Alfred's Self-Improver (skill ID
29) to Eirika by character for testing. The default catalog stays empty.
The +2 Strength amount is in `include/skill_grants_catalog_self_improver.h`.

Self-Improver shares Meditation's Wait trigger, expiration and
`US_WAIT_DEFENSE` marker. A second Wait cannot stack it. The holder keeps
the bonus through a refresh, combat and suspend/resume until the start of
their next faction phase. Contemplative, Meditation and Self-Improver
read the same bit and supply their own stats independently. A suspended
unit with an existing Wait marker can qualify when the catalog changes.
Ordinary loads and chapter restarts start clear. No unit or save layout
changes are required.

The stat screen and unit list show +2 Str for physical units. Forecasts,
AI and ordinary map combat add it once to physical Attack after effective
weapon might, including counters and follow-ups. Light Brand and Wind
Sword use their melee value in the status screen. Their ranged attacks,
Runesword, tomes, staff use and healing receive no bonus. Base power,
growths and equipment are unchanged. Preparations, arena, Link Arena,
ballista fire and scripted fights are excluded.

Run the following checks separately in the development container.

```bash
make test TEST=test_skill_condition
make test TEST=test_bmskills_adapter_self_improver
make test TEST=test_bmskills_adapter_mixed_full
fe8-build --playtest default self-improver
```

Compare fresh Difficult Prologue runs with the two ROMs. Use zero-based
coordinates. Move Eirika to (4, 5) and choose Wait. Before Seth acts,
inspect Eirika's Str and physical Attack. Both should be two points
higher in the test ROM. Move Seth to (2, 4) and Wait. Eirika's physical
counter should gain two Attack without changing Hit, Avoid or Crit.
In the stock replay, the first critical counter defeats the soldier
in one hit instead of two. This changes the subsequent RNG sequence.
The second soldier hits and defeats Eirika in the enabled build.
Use a controlled 60 HP fixture to check that the bonus expires on
player turn 2. Repeat with End Turn instead of Eirika's Wait and
expect matching stats in that fixture. Using an
item, attacking, or choosing Wait after a Canto action cannot trigger
Self-Improver.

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
