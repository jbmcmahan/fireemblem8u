#include "global.h"
#include "bmbattle.h"
#include "bmskills.h"
#include "bmunit.h"
#include "bmitem.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_history.h"
#include "engine_mechanics/engage_meter.h"
#include "engine_mechanics/skill_adjacency.h"
#include "engine_mechanics/skill_aura.h"
#include "engine_mechanics/skill_isolation.h"
#include "engine_mechanics/skill_roster.h"
#include "engine_mechanics/skill_heal_range.h"
#include "engine_mechanics/skill_heal_range_items.h"
#include "constants/skill_ids.h"
#include "bmmap.h"
#include "engine_mechanics/skill_phase_start.h"
#include "engine_mechanics/skill_phase_display.h"
#include "bmusailment.h"
#include "variables.h"
#include "constants/classes.h"
#include "constants/items.h"
#include "constants/terrains.h"

#if defined(MIXED_FULL_TEST_HACK)
#include "fixtures/skill_grants_catalog_mixed_full.h"
#define SKILL_CATALOG_DEFS_COUNT SKILL_MIXED_FULL_DEFS_COUNT
#define SKILL_CATALOG_CRIT_COUNT SKILL_MIXED_FULL_CRIT_COUNT
#define SKILL_CATALOG_PHASE_COUNT SKILL_MIXED_FULL_PHASE_COUNT
#define SKILL_CATALOG_ADJACENCY_COUNT SKILL_MIXED_FULL_ADJACENCY_COUNT
#define SKILL_CATALOG_PAIR_GUARD_COUNT SKILL_MIXED_FULL_PAIR_GUARD_COUNT
#define SKILL_CATALOG_PAIR_ATTACK_COUNT SKILL_MIXED_FULL_PAIR_ATTACK_COUNT
#define SKILL_CATALOG_ISOLATION_COUNT SKILL_MIXED_FULL_ISOLATION_COUNT
#define SKILL_CATALOG_INITIATOR_COUNT SKILL_MIXED_FULL_INITIATOR_COUNT
#define SKILL_CATALOG_AURA_COUNT SKILL_MIXED_FULL_AURA_COUNT
#define SKILL_CATALOG_GRANTS_COUNT SKILL_MIXED_FULL_GRANTS_COUNT
#define sSkillDefs sMixedFullDefs
#define sSkillCritEffects sMixedFullCritEffects
#define sSkillPhaseEffects sMixedFullPhaseEffects
#define sSkillAdjacencyEffects sMixedFullAdjacencyEffects
#define sSkillPairGuardEffects sMixedFullPairGuardEffects
#define sSkillPairAttackEffects sMixedFullPairAttackEffects
#define sSkillIsolationEffects sMixedFullIsolationEffects
#define sSkillInitiatorEffects sMixedFullInitiatorEffects
#define sSkillAuraEffects sMixedFullAuraEffects
#define sSkillGrants sMixedFullGrants
#elif defined(EXPERTISE_TEST_HACK)
#include "skill_grants_catalog_expertise.h"
#elif defined(ENERGIZED_TEST_HACK)
#include "skill_grants_catalog_energized.h"
#elif defined(GET_BEHIND_ME_TEST_HACK)
#include "skill_grants_catalog_get_behind_me.h"
#elif defined(KNIGHTLY_ESCORT_TEST_HACK)
#include "skill_grants_catalog_knightly_escort.h"
#elif defined(MAKE_A_KILLING_TEST_HACK)
#include "skill_grants_catalog_make_a_killing.h"
#elif defined(GENEROSITY_TEST_HACK)
#include "skill_grants_catalog_generosity.h"
#elif defined(GENTLE_FLOWER_TEST_HACK)
#include "skill_grants_catalog_gentle_flower.h"
#elif defined(MEDITATION_TEST_HACK)
#include "skill_grants_catalog_meditation.h"
#elif defined(MOVED_TO_TEARS_TEST_HACK)
#include "skill_grants_catalog_moved_to_tears.h"
#elif defined(NOT_QUITE_TEST_HACK)
#include "skill_grants_catalog_not_quite.h"
#elif defined(PARTY_ANIMAL_TEST_HACK)
#include "skill_grants_catalog_party_animal.h"
#elif defined(RACKET_OF_SOLM_TEST_HACK)
#include "skill_grants_catalog_racket_of_solm.h"
#elif defined(SECONDS_TEST_HACK)
#include "skill_grants_catalog_seconds.h"
#elif defined(SELF_IMPROVER_TEST_HACK)
#include "skill_grants_catalog_self_improver.h"
#elif defined(SHARE_SPOILS_TEST_HACK)
#include "skill_grants_catalog_share_spoils.h"
#elif defined(SINGLE_MINDED_TEST_HACK)
#include "skill_grants_catalog_single_minded.h"
#elif defined(STUNNING_SMILE_TEST_HACK)
#include "skill_grants_catalog_stunning_smile.h"
#elif defined(TRAINED_TO_KILL_TEST_HACK)
#include "skill_grants_catalog_trained_to_kill.h"
#elif defined(VERDANT_FAITH_TEST_HACK)
#include "skill_grants_catalog_verdant_faith.h"
#elif defined(WEAPON_INSIGHT_TEST_HACK)
#include "skill_grants_catalog_weapon_insight.h"
#elif defined(WILL_TO_WIN_TEST_HACK)
#include "skill_grants_catalog_will_to_win.h"
#elif defined(AIR_RAID_TEST_HACK)
#include "skill_grants_catalog_air_raid.h"
#elif defined(ALLIED_DEFENSE_TEST_HACK)
#include "skill_grants_catalog_allied_defense.h"
#elif defined(BACK_AT_YOU_TEST_HACK)
#include "skill_grants_catalog_back_at_you.h"
#elif defined(BRAVE_ASSIST_TEST_HACK)
#include "skill_grants_catalog_brave_assist.h"
#elif defined(CAREFUL_AIM_TEST_HACK)
#include "skill_grants_catalog_careful_aim.h"
#elif defined(CHAOS_STYLE_TEST_HACK)
#include "skill_grants_catalog_chaos_style.h"
#elif defined(CLEAR_THE_WAY_TEST_HACK)
#include "skill_grants_catalog_clear_the_way.h"
#elif defined(CONVOY_TEST_HACK)
#include "skill_grants_catalog_convoy.h"
#elif defined(DIFFUSE_HEALER_TEST_HACK)
#include "skill_grants_catalog_diffuse_healer.h"
#elif defined(DIVINE_SPIRIT_TEST_HACK)
#include "skill_grants_catalog_divine_spirit.h"
#elif defined(GOLDEN_LOTUS_TEST_HACK)
#include "skill_grants_catalog_golden_lotus.h"
#elif defined(GRASPING_VOID_TEST_HACK)
#include "skill_grants_catalog_grasping_void.h"
#elif defined(HOBBLE_TEST_HACK)
#include "skill_grants_catalog_hobble.h"
#elif defined(IGNIS_TEST_HACK)
#include "skill_grants_catalog_ignis.h"
#elif defined(LUNA_TEST_HACK)
#include "skill_grants_catalog_luna.h"
#elif defined(MERCILESS_TEST_HACK)
#include "skill_grants_catalog_merciless.h"
#elif defined(NO_DISTRACTIONS_TEST_HACK)
#include "skill_grants_catalog_no_distractions.h"
#elif defined(PASS_TEST_HACK)
#include "skill_grants_catalog_pass.h"
#elif defined(PINCER_ATTACK_TEST_HACK)
#include "skill_grants_catalog_pincer_attack.h"
#elif defined(PIVOT_TEST_HACK)
#include "skill_grants_catalog_pivot.h"
#elif defined(REFORGE_TEST_HACK)
#include "skill_grants_catalog_reforge.h"
#elif defined(RUN_THROUGH_TEST_HACK)
#include "skill_grants_catalog_run_through.h"
#elif defined(SANDSTORM_TEST_HACK)
#include "skill_grants_catalog_sandstorm.h"
#elif defined(SELF_HEALING_TEST_HACK)
#include "skill_grants_catalog_self_healing.h"
#elif defined(SMASH_PLUS_TEST_HACK)
#include "skill_grants_catalog_smash_plus.h"
#elif defined(SOL_TEST_HACK)
#include "skill_grants_catalog_sol.h"
#elif defined(SOULBLADE_TEST_HACK)
#include "skill_grants_catalog_soulblade.h"
#elif defined(SPECIAL_DANCE_TEST_HACK)
#include "skill_grants_catalog_special_dance.h"
#elif defined(SPELL_HARMONY_TEST_HACK)
#include "skill_grants_catalog_spell_harmony.h"
#elif defined(SWAP_TEST_HACK)
#include "skill_grants_catalog_swap.h"
#elif defined(WORLD_TREE_TEST_HACK)
#include "skill_grants_catalog_world_tree.h"
#elif defined(CONTEMPLATIVE_TEST_HACK)
#include "skill_grants_catalog_contemplative.h"
#elif defined(CHARMER_TEST_HACK)
#include "skill_grants_catalog_charmer.h"
#elif defined(BLINDING_FLASH_TEST_HACK)
#include "skill_grants_catalog_blinding_flash.h"
#elif defined(ASPIRING_HERO_TEST_HACK)
#include "skill_grants_catalog_aspiring_hero.h"
#elif defined(BIG_PERSONALITY_TEST_HACK)
#include "skill_grants_catalog_big_personality.h"
#elif defined(ALABASTER_DUTY_TEST_HACK)
#include "skill_grants_catalog_alabaster_duty.h"
#elif defined(DIVINELY_INSPIRING_TEST_HACK)
#include "skill_grants_catalog_divinely_inspiring.h"
#elif defined(FELL_PROTECTION_TEST_HACK)
#include "skill_grants_catalog_fell_protection.h"
#elif defined(FAIR_FIGHT_TEST_HACK)
#include "skill_grants_catalog_fair_fight.h"
#elif defined(DISARMING_SIGH_TEST_HACK)
#include "skill_grants_catalog_disarming_sigh.h"
#elif defined(CRIMSON_CHEER_TEST_HACK)
#include "skill_grants_catalog_crimson_cheer.h"
#elif defined(FAIRY_TALE_FOLK_TEST_HACK)
#include "skill_grants_catalog_fairy_tale_folk.h"
#elif defined(ADMIRATION_TEST_HACK)
#include "skill_grants_catalog_admiration.h"
#elif defined(CURIOUS_DANCE_TEST_HACK)
#include "skill_grants_catalog_curious_dance.h"
#elif defined(BLOOD_FURY_TEST_HACK)
#include "skill_grants_catalog_seth.h"
#else
#include "skill_grants_catalog.h"
#endif

#ifndef SKILL_CATALOG_ENGAGE_METER
#define SKILL_CATALOG_ENGAGE_METER 0
#endif

#ifndef SKILL_CATALOG_PAIR_GUARD_COUNT
#define SKILL_CATALOG_PAIR_GUARD_COUNT 0
#define sSkillPairGuardEffects ((const struct SkillPairGuardEffect *)NULL)
#endif

#ifndef SKILL_CATALOG_PAIR_ATTACK_COUNT
#define SKILL_CATALOG_PAIR_ATTACK_COUNT 0
#define sSkillPairAttackEffects ((const struct SkillPairAttackEffect *)NULL)
#endif

#ifndef SKILL_CATALOG_AURA_COUNT
#define SKILL_CATALOG_AURA_COUNT 0
#define sSkillAuraEffects ((const struct SkillAuraEffect *)NULL)
#endif

static u8 SkillAdjacencyStateFromUnitState(u32 state)
{
    u8 result = SKILL_ROSTER_STATE_NONE;

    if ((state & US_DEAD) != 0)
        result |= SKILL_ROSTER_STATE_DEAD;
    if ((state & US_NOT_DEPLOYED) != 0)
        result |= SKILL_ROSTER_STATE_NOT_DEPLOYED;
    if ((state & US_RESCUED) != 0)
        result |= SKILL_ROSTER_STATE_RESCUED;
    if ((state & US_BIT16) != 0)
        result |= SKILL_ROSTER_STATE_UNAVAILABLE;

    return result;
}


s8 SkillUnitHasBigPersonality(struct Unit * unit)
{
    if (unit == NULL || unit->pCharacterData == NULL)
        return 0;

    return SkillHasHealRangeSkill(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY,
        UNIT_CHAR_ID(unit),
        (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE);
}

// Effective maximum Manhattan range for one item carried by unit, using the
// same value for forecast, target lists, overlays, and AI. Items outside the
// Big Personality staff set keep their vanilla range. Physic and Fortify have
// no fixed item range; their base reach is GetUnitMagBy2Range, and the bonus
// applies after the usual minimum so Power 8 (5) reaches 6 and Power 14 (7)
// reaches 8.
s32 SkillStaffRangeBonus(struct Unit * unit, u16 item)
{
    if (unit == NULL || unit->pCharacterData == NULL || item == 0)
        return 0;

    return SkillHealRangeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY,
        UNIT_CHAR_ID(unit),
        (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE,
        (u16)GetItemIndex((int)item),
        gSkillHealRangeEligibleStaffIds,
        SKILL_HEAL_RANGE_ELIGIBLE_STAFF_COUNT);
}

s32 SkillStaffEffectiveMaxRange(struct Unit * unit, u16 item)
{
    s32 minRange;
    s32 maxRange;

    if (unit == NULL || unit->pCharacterData == NULL || item == 0)
        return 0;

    SkillComputeStaffRangeInterval(
        (u8)GetItemEncodedRange((int)item), SkillStaffRangeBonus(unit, item),
        GetUnitMagBy2Range(unit), &minRange, &maxRange);

    (void)minRange;
    return maxRange;
}

static s8 SkillRosterFactionSlots(int faction, int * firstId, s32 * slotCount);
static s8 SkillPositionOnMap(const struct Unit * unit);
static s8 SkillAllyOnMap(const struct Unit * ally, int id);

static u8 SkillFogAllyAt(int faction, int x, int y)
{
    int first;
    s32 slots;
    int id;

    if (!gPlaySt.chapterVisionRange || !gBmMapHidden || !gBmMapHidden[y]
        || !(gBmMapHidden[y][x] & HIDDEN_BIT_UNIT)
        || !SkillRosterFactionSlots(faction, &first, &slots))
        return 0;

    for (id = first; id < first + slots; id++)
    {
        const struct Unit * ally = GetUnit(id);

        if (UNIT_IS_VALID(ally) && (u8)ally->index == id && ally->xPos == x && ally->yPos == y
            && (ally->state & US_BIT9) && !(ally->state & (US_HIDDEN | US_UNAVAILABLE | US_RESCUED))
            && ally->curHP > 0)
            return id;
    }

    return 0;
}

static s8 SkillAdjacencyNeighborAlreadyCollected(const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount, u16 depId)
{
    s32 i;

    for (i = 0; i < neighborCount; i++)
    {
        if (neighbors[i].depId == depId)
            return 1;
    }

    return 0;
}

static void SkillAdjacencyCollectNeighbors(const struct BattleUnit * bu, const struct BattleUnit * other, struct SkillAdjacencyNeighbor * neighbors, s32 neighborCapacity, s32 * outNeighborCount)
{
    static const s8 offsets[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    s32 neighborCount = 0;
    s32 i;

    if (outNeighborCount != NULL)
        *outNeighborCount = 0;
    if (bu == NULL || neighbors == NULL || outNeighborCount == NULL || neighborCapacity <= 0)
        return;

    if (gBmMapUnit != NULL && gBmMapSize.x > 0 && gBmMapSize.y > 0
        && bu->unit.xPos >= 0 && bu->unit.xPos < gBmMapSize.x
        && bu->unit.yPos >= 0 && bu->unit.yPos < gBmMapSize.y)
    {
        for (i = 0; i < 4 && neighborCount < neighborCapacity; i++)
        {
            s32 nx = (s32)bu->unit.xPos + offsets[i][0];
            s32 ny = (s32)bu->unit.yPos + offsets[i][1];
            u8 * row;
            u8 depId;
            struct Unit * unit;

            if (nx < 0 || nx >= gBmMapSize.x || ny < 0 || ny >= gBmMapSize.y)
                continue;
            row = gBmMapUnit[ny];
            if (row == NULL)
                continue;
            if (other != NULL && other->unit.xPos == nx && other->unit.yPos == ny)
                continue;
            depId = row[nx];
            if (depId == 0)
                depId = SkillFogAllyAt(UNIT_FACTION(&bu->unit), nx, ny);
            if (depId == 0 || depId == 0xFF || depId == (u8)bu->unit.index)
                continue;
            if (other != NULL && other->unit.index != 0 && depId == (u8)other->unit.index)
                continue;
            if (SkillAdjacencyNeighborAlreadyCollected(neighbors, neighborCount, depId))
                continue;
            unit = GetUnit((int)depId);
            if (!UNIT_IS_VALID(unit) || (u8)unit->index != depId || unit->curHP <= 0)
                continue;
            if (unit->xPos != (s8)nx || unit->yPos != (s8)ny)
                continue;

            neighbors[neighborCount].depId = depId;
            neighbors[neighborCount].charId = UNIT_CHAR_ID(unit);
            neighbors[neighborCount].classId = (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE;
            neighbors[neighborCount].x = (s16)nx;
            neighbors[neighborCount].y = (s16)ny;
            neighbors[neighborCount].faction = (u8)UNIT_FACTION(unit);
            neighbors[neighborCount].state = SkillAdjacencyStateFromUnitState(unit->state);
            neighbors[neighborCount].isValid = 1;
            neighborCount++;
        }
    }

    if (other != NULL && other != bu && other->unit.pCharacterData != NULL && other->unit.curHP > 0
        && other->unit.index != 0 && (u8)other->unit.index != 0xFF && other->unit.index != bu->unit.index
        && SkillPositionOnMap(&other->unit) && neighborCount < neighborCapacity
        && !SkillAdjacencyNeighborAlreadyCollected(neighbors, neighborCount, (u8)other->unit.index))
    {
        neighbors[neighborCount].depId = (u8)other->unit.index;
        neighbors[neighborCount].charId = UNIT_CHAR_ID(&other->unit);
        neighbors[neighborCount].classId = (other->unit.pClassData != NULL) ? UNIT_CLASS_ID(&other->unit) : CLASS_NONE;
        neighbors[neighborCount].x = other->unit.xPos;
        neighbors[neighborCount].y = other->unit.yPos;
        neighbors[neighborCount].faction = (u8)UNIT_FACTION(&other->unit);
        neighbors[neighborCount].state = SkillAdjacencyStateFromUnitState(other->unit.state);
        neighbors[neighborCount].isValid = 1;
        neighborCount++;
    }

    if (gActiveUnit != NULL && gActiveUnitId != 0 && (u8)gActiveUnit->index == gActiveUnitId
        && UNIT_IS_VALID(gActiveUnit) && gActiveUnit->curHP > 0 && gActiveUnitId != 0xFF
        && (other == NULL || (other->unit.index != gActiveUnit->index
            && (other->unit.xPos != gActiveUnit->xPos || other->unit.yPos != gActiveUnit->yPos)))
        && gActiveUnit->index != 0 && gActiveUnit->index != bu->unit.index
        && neighborCount < neighborCapacity
        && !SkillAdjacencyNeighborAlreadyCollected(neighbors, neighborCount, (u8)gActiveUnit->index)
        && gBmMapUnit != NULL && gBmMapSize.x > 0 && gBmMapSize.y > 0
        && bu->unit.xPos >= 0 && bu->unit.xPos < gBmMapSize.x && bu->unit.yPos >= 0 && bu->unit.yPos < gBmMapSize.y
        && gActiveUnit->xPos >= 0 && gActiveUnit->xPos < gBmMapSize.x && gActiveUnit->yPos >= 0 && gActiveUnit->yPos < gBmMapSize.y
        && gBmMapUnit[gActiveUnit->yPos] != NULL
        && ((gActiveUnit->state & US_HIDDEN) != 0
            || ((gBmSt.gameStateBits & BM_FLAG_PREPSCREEN) != 0
                && gActiveUnit->xPos == gActiveUnitMoveOrigin.x
                && gActiveUnit->yPos == gActiveUnitMoveOrigin.y
                && gBmMapUnit[gActiveUnit->yPos][gActiveUnit->xPos] == 0)))
    {
        neighbors[neighborCount].depId = (u8)gActiveUnit->index;
        neighbors[neighborCount].charId = UNIT_CHAR_ID(gActiveUnit);
        neighbors[neighborCount].classId = (gActiveUnit->pClassData != NULL) ? UNIT_CLASS_ID(gActiveUnit) : CLASS_NONE;
        neighbors[neighborCount].x = gActiveUnit->xPos;
        neighbors[neighborCount].y = gActiveUnit->yPos;
        neighbors[neighborCount].faction = (u8)UNIT_FACTION(gActiveUnit);
        neighbors[neighborCount].state = SkillAdjacencyStateFromUnitState(gActiveUnit->state);
        neighbors[neighborCount].isValid = 1;
        neighborCount++;
    }

    *outNeighborCount = neighborCount;
}

static s8 SkillIsolationCombatantHasSkill(const struct BattleUnit * bu)
{
    s32 i;
    s32 j;

    for (i = 0; i < SKILL_CATALOG_ISOLATION_COUNT; i++)
    {
        const struct SkillIsolationEffect * effect = &sSkillIsolationEffects[i];
        const struct SkillDef * def;

        if (effect->skillId == 0)
            continue;

        def = NULL;
        for (j = 0; j < SKILL_CATALOG_DEFS_COUNT; j++)
        {
            if (sSkillDefs[j].skillId == effect->skillId)
            {
                def = &sSkillDefs[j];
                break;
            }
        }
        if (def == NULL || def->effectKind != SKILL_EFFECT_ISOLATION)
            continue;
        if (SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, UNIT_CHAR_ID(&bu->unit), (bu->unit.pClassData != NULL) ? UNIT_CLASS_ID(&bu->unit) : CLASS_NONE, effect->skillId))
            return 1;
    }

    return 0;
}

static s8 SkillIsolationNeighborAlreadyCollected(const struct SkillIsolationNeighbor * neighbors, s32 neighborCount, u16 depId)
{
    s32 i;

    for (i = 0; i < neighborCount; i++)
    {
        if (neighbors[i].depId == depId)
            return 1;
    }

    return 0;
}

static s8 SkillIsolationCollectNeighbors(const struct BattleUnit * bu, const struct BattleUnit * other, struct SkillIsolationNeighbor * neighbors, s32 neighborCapacity, s32 * outNeighborCount, s8 * outHiddenBlocked)
{
    static const s8 offsets[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const struct BattleUnit * centers[2];
    struct Unit * liveFighters[2];
    s32 neighborCount = 0;
    s32 centerIndex;
    s32 i;

    if (outNeighborCount != NULL)
        *outNeighborCount = 0;
    if (outHiddenBlocked != NULL)
        *outHiddenBlocked = 0;
    if (bu == NULL || other == NULL || neighbors == NULL || outNeighborCount == NULL || outHiddenBlocked == NULL || neighborCapacity <= 0)
        return 0;

    centers[0] = bu;
    centers[1] = other;
    liveFighters[0] = GetUnit((int)(u8)bu->unit.index);
    liveFighters[1] = GetUnit((int)(u8)other->unit.index);

    for (centerIndex = 0; centerIndex < 2; centerIndex++)
    {
        const struct BattleUnit * center = centers[centerIndex];
        const struct BattleUnit * otherCenter = centers[centerIndex ^ 1];

        for (i = 0; i < 4; i++)
        {
            s32 nx = (s32)center->unit.xPos + offsets[i][0];
            s32 ny = (s32)center->unit.yPos + offsets[i][1];
            u8 depId;
            struct Unit * unit;

            if (nx < 0 || nx >= gBmMapSize.x || ny < 0 || ny >= gBmMapSize.y)
                continue;
            if (gBmMapUnit[ny] == NULL || gBmMapHidden[ny] == NULL)
                continue;
            depId = gBmMapUnit[ny][nx];
            if (depId != 0)
            {
                if (depId == (u8)bu->unit.index || depId == (u8)other->unit.index)
                    continue;
                if (depId == 0xFF)
                    return 1;
                unit = GetUnit((int)depId);
                if (unit == NULL || !UNIT_IS_VALID(unit))
                    return 1;
                if (unit->xPos != (s8)nx || unit->yPos != (s8)ny)
                    continue;
                if (SkillIsolationNeighborAlreadyCollected(neighbors, neighborCount, depId))
                    continue;
                if (neighborCount >= neighborCapacity)
                    continue;
                neighbors[neighborCount].depId = depId;
                neighbors[neighborCount].charId = UNIT_CHAR_ID(unit);
                neighbors[neighborCount].classId = (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE;
                neighbors[neighborCount].x = (s16)nx;
                neighbors[neighborCount].y = (s16)ny;
                neighbors[neighborCount].faction = (u8)UNIT_FACTION(unit);
                neighbors[neighborCount].state = SkillAdjacencyStateFromUnitState(unit->state);
                neighbors[neighborCount].isValid = 1;
                neighborCount++;
            }
            else if ((gBmMapHidden[ny][nx] & HIDDEN_BIT_UNIT) != 0)
            {
                if (nx == otherCenter->unit.xPos && ny == otherCenter->unit.yPos)
                    continue;
                if ((liveFighters[0] != NULL && liveFighters[0]->xPos == (s8)nx && liveFighters[0]->yPos == (s8)ny)
                    || (liveFighters[1] != NULL && liveFighters[1]->xPos == (s8)nx && liveFighters[1]->yPos == (s8)ny))
                    continue;
                *outHiddenBlocked = 1;
                *outNeighborCount = neighborCount;
                return 0;
            }
        }
    }

    if (gActiveUnit != NULL && gActiveUnitId != 0 && (u8)gActiveUnit->index == gActiveUnitId
        && UNIT_IS_VALID(gActiveUnit)
        && gActiveUnit->index != 0 && (u8)gActiveUnit->index != (u8)bu->unit.index && (u8)gActiveUnit->index != (u8)other->unit.index
        && neighborCount < neighborCapacity
        && !SkillIsolationNeighborAlreadyCollected(neighbors, neighborCount, (u8)gActiveUnit->index)
        && gActiveUnit->xPos >= 0 && gActiveUnit->xPos < gBmMapSize.x && gActiveUnit->yPos >= 0 && gActiveUnit->yPos < gBmMapSize.y
        && gBmMapUnit[gActiveUnit->yPos] != NULL
        && ((gActiveUnit->state & US_HIDDEN) != 0
            || ((gBmSt.gameStateBits & BM_FLAG_PREPSCREEN) != 0
                && gActiveUnit->xPos == gActiveUnitMoveOrigin.x
                && gActiveUnit->yPos == gActiveUnitMoveOrigin.y
                && gBmMapUnit[gActiveUnit->yPos][gActiveUnit->xPos] == 0)))
    {
        neighbors[neighborCount].depId = (u8)gActiveUnit->index;
        neighbors[neighborCount].charId = UNIT_CHAR_ID(gActiveUnit);
        neighbors[neighborCount].classId = (gActiveUnit->pClassData != NULL) ? UNIT_CLASS_ID(gActiveUnit) : CLASS_NONE;
        neighbors[neighborCount].x = gActiveUnit->xPos;
        neighbors[neighborCount].y = gActiveUnit->yPos;
        neighbors[neighborCount].faction = (u8)UNIT_FACTION(gActiveUnit);
        neighbors[neighborCount].state = SkillAdjacencyStateFromUnitState(gActiveUnit->state);
        neighbors[neighborCount].isValid = 1;
        neighborCount++;
    }

    *outNeighborCount = neighborCount;
    return 0;
}

static void SkillApplyIsolationBonus(struct BattleUnit * bu, const struct BattleUnit * other)
{
    struct SkillIsolationContext combatant;
    struct SkillIsolationContext opponent;
    struct SkillIsolationNeighbor neighbors[12];
    struct SkillIsolationDelta delta;
    struct Unit * liveBu;
    struct Unit * liveOther;
    s8 hiddenBlocked;
    s32 neighborCount;
    s32 avoid;
    s32 i;
    s32 dy;

    if (SKILL_CATALOG_ISOLATION_COUNT <= 0 || other == NULL || other == bu)
        return;
    if ((gBmSt.gameStateBits & BM_FLAG_LINKARENA) != 0)
        return;
    if (bu->unit.index == 0 || other->unit.index == 0)
        return;
    if ((u8)bu->unit.index == 0xFF || (u8)other->unit.index == 0xFF)
        return;
    if ((u8)bu->unit.index == (u8)other->unit.index)
        return;
    if (bu->unit.pCharacterData == NULL || other->unit.pCharacterData == NULL)
        return;
    if ((SkillAdjacencyStateFromUnitState(bu->unit.state) & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return;
    if ((SkillAdjacencyStateFromUnitState(other->unit.state) & SKILL_ROSTER_STATE_EXCLUDED) != 0)
        return;
    if (bu->unit.xPos == other->unit.xPos && bu->unit.yPos == other->unit.yPos)
        return;
    if (!SkillIsolationCombatantHasSkill(bu))
        return;
    if (gBmMapUnit == NULL || gBmMapHidden == NULL || gBmMapSize.x <= 0 || gBmMapSize.y <= 0)
        return;
    if (bu->unit.xPos < 0 || bu->unit.xPos >= gBmMapSize.x || bu->unit.yPos < 0 || bu->unit.yPos >= gBmMapSize.y)
        return;
    if (other->unit.xPos < 0 || other->unit.xPos >= gBmMapSize.x || other->unit.yPos < 0 || other->unit.yPos >= gBmMapSize.y)
        return;
    liveBu = GetUnit((int)(u8)bu->unit.index);
    liveOther = GetUnit((int)(u8)other->unit.index);
    if (liveBu == NULL || !UNIT_IS_VALID(liveBu) || liveOther == NULL || !UNIT_IS_VALID(liveOther))
        return;
    for (i = 0; i < 2; i++)
    {
        s32 cy = (i == 0) ? bu->unit.yPos : other->unit.yPos;
        for (dy = -1; dy <= 1; dy++)
        {
            s32 row = cy + dy;
            if (row < 0 || row >= gBmMapSize.y)
                continue;
            if (gBmMapUnit[row] == NULL || gBmMapHidden[row] == NULL)
                return;
        }
    }

    combatant.depId = (u16)(u8)bu->unit.index;
    combatant.charId = UNIT_CHAR_ID(&bu->unit);
    combatant.classId = (bu->unit.pClassData != NULL) ? UNIT_CLASS_ID(&bu->unit) : CLASS_NONE;
    combatant.x = bu->unit.xPos;
    combatant.y = bu->unit.yPos;
    combatant.state = SkillAdjacencyStateFromUnitState(bu->unit.state);
    combatant.isValid = 1;

    opponent.depId = (u16)(u8)other->unit.index;
    opponent.charId = UNIT_CHAR_ID(&other->unit);
    opponent.classId = (other->unit.pClassData != NULL) ? UNIT_CLASS_ID(&other->unit) : CLASS_NONE;
    opponent.x = other->unit.xPos;
    opponent.y = other->unit.yPos;
    opponent.state = SkillAdjacencyStateFromUnitState(other->unit.state);
    opponent.isValid = 1;

    if (SkillIsolationCollectNeighbors(bu, other, neighbors, 12, &neighborCount, &hiddenBlocked) != 0)
        return;
    if (hiddenBlocked)
        return;

    SkillEvalIsolationDelta(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        &combatant, &opponent, neighbors, neighborCount, &delta);

    if (delta.hitDelta != 0)
        bu->battleHitRate += (short)delta.hitDelta;
    if (delta.avoidDelta != 0)
    {
        avoid = (s32)bu->battleAvoidRate + delta.avoidDelta;
        bu->battleAvoidRate = (short)(avoid < 0 ? 0 : avoid);
    }
}

static s8 SkillValidMapUnit(const struct Unit * unit)
{
    const struct Unit * deployed;

    if (!UNIT_IS_VALID(unit) || unit->pClassData == NULL
        || UNIT_CHAR_ID(unit) == 0 || UNIT_CLASS_ID(unit) == CLASS_NONE
        || (u8)unit->index == 0 || (u8)unit->index == 0xFF
        || (unit->state & (US_UNAVAILABLE | US_RESCUED)))
        return FALSE;

    deployed = GetUnit((u8)unit->index);
    return UNIT_IS_VALID(deployed);
}

static s8 SkillValidBattleUnit(const struct BattleUnit * bu)
{
    return bu != NULL && SkillValidMapUnit(&bu->unit);
}

static s8 SkillPairCatalogValid(void);
static s8 SkillCombatRateReady(const struct BattleUnit * actor,
    const struct BattleUnit * target, u8 kind);
static s8 SkillMapDeploymentValid(u8 id);

static s32 SkillWaitDefenseForUnit(const struct Unit * unit, s8 waited)
{
    if (!waited || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillValidMapUnit(unit))
        return 0;

    return SkillWaitDefenseBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), waited);
}

static s32 SkillWaitStatForUnit(const struct Unit * unit, u8 kind)
{
    const struct Unit * live;

    if (SKILL_CATALOG_DEFS_COUNT == 0
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillValidMapUnit(unit) || unit->curHP <= 0 || !SkillMapDeploymentValid((u8)unit->index))
        return 0;

    // Battle copies can have different movement flags, but must still represent this holder.
    live = GetUnit((u8)unit->index);
    if (live->index != unit->index || live->pCharacterData != unit->pCharacterData
        || live->pClassData != unit->pClassData || live->curHP <= 0
        || (live->state & (US_UNAVAILABLE | US_RESCUED)) || !SkillPairCatalogValid())
        return 0;

    if (kind == SKILL_EFFECT_WAIT_STRENGTH)
        return SkillWaitStrengthBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
            sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), TRUE);

    return SkillWaitResistanceBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), TRUE);
}

void SkillOnUnitWait(struct Unit * unit)
{
    if (unit == NULL || (unit->state & US_CANTOING) || GetUnit((u8)unit->index) != unit)
        return;

    if (SkillWaitDefenseForUnit(unit, TRUE) > 0
        || SkillWaitStatForUnit(unit, SKILL_EFFECT_WAIT_RESISTANCE) > 0
        || SkillWaitStatForUnit(unit, SKILL_EFFECT_WAIT_STRENGTH) > 0)
        unit->state |= US_WAIT_DEFENSE;
}

void SkillExpireWaitDefense(struct Unit * unit)
{
    unit->state &= ~US_WAIT_DEFENSE;
}

s32 SkillUnitWaitDefenseBonus(const struct Unit * unit)
{
    return SkillWaitDefenseForUnit(unit, unit != NULL && (unit->state & US_WAIT_DEFENSE));
}

s32 SkillUnitWaitResistanceBonus(const struct Unit * unit)
{
    if (unit == NULL || !(unit->state & US_WAIT_DEFENSE) || SKILL_CATALOG_DEFS_COUNT == 0)
        return 0;
    return SkillWaitStatForUnit(unit, SKILL_EFFECT_WAIT_RESISTANCE);
}

s32 SkillUnitWaitStrengthBonus(const struct Unit * unit)
{
    if (unit == NULL || !(unit->state & US_WAIT_DEFENSE) || SKILL_CATALOG_DEFS_COUNT == 0)
        return 0;
    return SkillWaitStatForUnit(unit, SKILL_EFFECT_WAIT_STRENGTH);
}

void SkillGetLevelUpGrowths(const struct Unit * unit, s16 rates[UNIT_GROWTH_COUNT])
{
    const struct CharacterData * character;
    const struct ClassData * klass;
    int extra;
    int i;

    if (!rates)
        return;

    if (!UNIT_IS_VALID(unit))
    {
        for (i = 0; i < UNIT_GROWTH_COUNT; i++)
            rates[i] = 0;
        return;
    }

    character = unit->pCharacterData;
    rates[UNIT_GROWTH_HP]  = character->growthHP;
    rates[UNIT_GROWTH_POW] = character->growthPow;
    rates[UNIT_GROWTH_SKL] = character->growthSkl;
    rates[UNIT_GROWTH_SPD] = character->growthSpd;
    rates[UNIT_GROWTH_DEF] = character->growthDef;
    rates[UNIT_GROWTH_RES] = character->growthRes;
    rates[UNIT_GROWTH_LCK] = character->growthLck;

    klass = unit->pClassData;
    if (!klass || SKILL_CATALOG_GRANTS_COUNT == 0 || (gBmSt.gameStateBits & BM_FLAG_LINKARENA))
        return;

    extra = SkillClassGrowthMultiplier(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, character->number, klass->number) - 1;
    if (!extra)
        return;

    rates[UNIT_GROWTH_HP]  += extra * klass->growthHP;
    rates[UNIT_GROWTH_POW] += extra * klass->growthPow;
    rates[UNIT_GROWTH_SKL] += extra * klass->growthSkl;
    rates[UNIT_GROWTH_SPD] += extra * klass->growthSpd;
    rates[UNIT_GROWTH_DEF] += extra * klass->growthDef;
    rates[UNIT_GROWTH_RES] += extra * klass->growthRes;
    rates[UNIT_GROWTH_LCK] += extra * klass->growthLck;

    for (i = 0; i < UNIT_GROWTH_COUNT; i++)
        if (rates[i] < 0)
            rates[i] = 0;
}

static s32 SkillSelfHealPower(const struct Unit * unit)
{
    return SkillEnergizedBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), TRUE);
}

static void SkillShareItemHeal(struct BattleUnit * bu, struct Unit * live, s32 hpGain)
{
    struct SkillAdjacencyNeighbor neighbors[6];
    s32 share;
    s32 neighborCount;
    s32 i;

    if (hpGain <= 0)
        return;
    share = SkillSharedItemHealAmount(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(live), UNIT_CLASS_ID(live), hpGain);
    if (share <= 0)
        return;
    if (live->xPos != bu->unit.xPos || live->yPos != bu->unit.yPos)
        return;

    SkillAdjacencyCollectNeighbors(bu, NULL, neighbors, 6, &neighborCount);
    for (i = 0; i < neighborCount; i++)
    {
        struct Unit * ally;
        int depId = (int)neighbors[i].depId;
        s32 dx;
        s32 dy;
        s32 missing;
        s32 amount;

        if (depId == 0 || depId == 0xFF || depId == (int)(u8)live->index)
            continue;
        ally = GetUnit(depId);
        if (!SkillAllyOnMap(ally, depId))
            continue;
        if ((u8)ally->index == (u8)live->index
            || UNIT_FACTION(ally) != UNIT_FACTION(live)
            || ally->xPos != neighbors[i].x || ally->yPos != neighbors[i].y)
            continue;

        dx = (s32)ally->xPos - (s32)live->xPos;
        dy = (s32)ally->yPos - (s32)live->yPos;
        if (!((dx == 0 && (dy == 1 || dy == -1))
            || (dy == 0 && (dx == 1 || dx == -1))))
            continue;

        missing = GetUnitMaxHp(ally) - ally->curHP;
        if (missing <= 0)
            continue;
        amount = share < missing ? share : missing;
        if (amount > 0)
            AddUnitHp(ally, (int)amount);
    }
}

void SkillOnPackedMealConsumed(struct BattleUnit * bu, s8 (*roll)(int))
{
    struct Unit * live;
    int slot;
    u8 id;
    s32 chance;

    if (!bu || !roll || SKILL_CATALOG_DEFS_COUNT == 0
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillMapDeploymentValid((u8)bu->unit.index) || !SkillValidBattleUnit(bu)
        || bu->hpInitial <= 0 || bu->unit.curHP <= bu->hpInitial || bu->weapon != 0)
        return;

    // The live inventory still holds the meal until UpdateUnitFromBattle.
    // Only fill the slot that the one-use item just vacated.
    id = (u8)bu->unit.index;
    live = GetUnit(id);
    slot = bu->weaponSlotIndex;
    if (slot >= (int)ARRAY_COUNT(bu->unit.items) || bu->unit.items[slot] != 0
        || live->items[slot] != (ITEM_PACKED_MEAL | (1 << 8))
        || (u8)live->index != id || live->pCharacterData != bu->unit.pCharacterData
        || live->pClassData != bu->unit.pClassData || live->curHP != bu->unit.curHP
        || live->curHP > GetUnitMaxHp(live) || (live->state & (US_UNAVAILABLE | US_RESCUED))
        || !SkillPositionOnMap(live) || live->xPos != bu->unit.xPos || live->yPos != bu->unit.yPos
        || (gActiveUnit && gActiveUnit != live) || (gActiveUnitId && gActiveUnitId != id)
        || !SkillPairCatalogValid())
        return;

    chance = SkillSecondsChance(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(live), UNIT_CLASS_ID(live), bu->unit.lck);
    if (chance == 100 || (chance > 0 && roll(chance)))
        bu->unit.items[slot] = live->items[slot];
}

void SkillOnBattleUnitSelfHeal(struct BattleUnit * bu)
{
    struct Unit * live;
    int item;

    if (!SkillValidBattleUnit(bu) || bu->hpInitial <= 0 || bu->unit.curHP <= bu->hpInitial
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return;

    item = GetItemIndex(bu->weapon);
    if (item != ITEM_VULNERARY && item != ITEM_VULNERARY_2 && item != ITEM_ELIXIR
        && item != ITEM_PACKED_MEAL)
        return;

    live = GetUnit((u8)bu->unit.index);
    if (!UNIT_IS_VALID(live) || live->index != bu->unit.index
        || live->pCharacterData != bu->unit.pCharacterData || live->pClassData != bu->unit.pClassData
        || (live->state & (US_UNAVAILABLE | US_RESCUED)) || !SkillPositionOnMap(live)
        || live->curHP != bu->unit.curHP || live->curHP > GetUnitMaxHp(live))
        return;
    if ((gActiveUnit != NULL && gActiveUnit != live)
        || (gActiveUnitId != 0 && (u8)live->index != gActiveUnitId))
        return;

    if (SkillSelfHealPower(&bu->unit) > 0)
        bu->unit.state |= US_ENERGIZED;

    SkillShareItemHeal(bu, live, (int)bu->unit.curHP - bu->hpInitial);
}

static struct Unit * SkillAllyAt(int faction, int x, int y)
{
    struct Unit * ally;
    u8 id;

    if (x < 0 || x >= gBmMapSize.x || y < 0 || y >= gBmMapSize.y
        || !gBmMapUnit || !gBmMapUnit[y])
        return NULL;
    id = gBmMapUnit[y][x];
    if (id == 0)
        id = SkillFogAllyAt(faction, x, y);
    if (id == 0 || id == 0xFF)
        return NULL;

    ally = GetUnit(id);
    if (!SkillAllyOnMap(ally, id) || UNIT_FACTION(ally) != faction
        || ally->xPos != x || ally->yPos != y)
        return NULL;
    return ally;
}

s32 SkillBattleUnitItemHealAmount(const struct BattleUnit * bu, s32 baseAmount)
{
    struct SkillItemHealAuraCandidate candidates[12];
    struct Unit * live;
    s32 candidateCount = 0;
    s32 dx;
    s32 dy;
    s32 i;
    s32 item;

    if (bu == NULL || baseAmount <= 0 || bu->hpInitial <= 0 || bu->unit.curHP <= 0
        || bu->hpInitial != bu->unit.curHP || !SkillValidBattleUnit(bu)
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return baseAmount;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_ITEM_HEAL_AURA)
            break;
    if (i == SKILL_CATALOG_DEFS_COUNT || SKILL_CATALOG_GRANTS_COUNT <= 0)
        return baseAmount;

    live = GetUnit((u8)bu->unit.index);
    if (!UNIT_IS_VALID(live) || live->pClassData == NULL
        || live->index != bu->unit.index
        || live->pCharacterData != bu->unit.pCharacterData
        || live->pClassData != bu->unit.pClassData
        || (live->state & (US_UNAVAILABLE | US_RESCUED)) || !SkillPositionOnMap(live)
        || live->xPos != bu->unit.xPos || live->yPos != bu->unit.yPos
        || live->curHP != bu->unit.curHP || live->curHP > GetUnitMaxHp(live))
        return baseAmount;
    if ((gActiveUnit != NULL && gActiveUnit != live)
        || (gActiveUnitId != 0 && (u8)live->index != gActiveUnitId))
        return baseAmount;

    item = GetItemIndex(bu->weapon);
    if (item != ITEM_VULNERARY && item != ITEM_VULNERARY_2 && item != ITEM_PACKED_MEAL)
        return baseAmount;

    for (dy = -2; dy <= 2; dy++)
    {
        for (dx = -2; dx <= 2; dx++)
        {
            const struct Unit * ally;
            s32 distance;
            s32 x;
            s32 y;

            distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (distance == 0 || distance > 2)
                continue;
            x = live->xPos + dx;
            y = live->yPos + dy;
            ally = SkillAllyAt(UNIT_FACTION(live), x, y);
            if (ally == NULL || (u8)ally->index == (u8)live->index)
                continue;
            candidates[candidateCount].charId = UNIT_CHAR_ID(ally);
            candidates[candidateCount].classId = UNIT_CLASS_ID(ally);
            candidateCount++;
        }
    }

    return SkillItemHealAuraAmount(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, candidates, candidateCount, baseAmount);
}

void SkillExpireEnergized(struct Unit * unit)
{
    unit->state &= ~US_ENERGIZED;
}

s32 SkillUnitEnergizedBonus(const struct Unit * unit)
{
    if (unit == NULL || !(unit->state & US_ENERGIZED) || unit->curHP <= 0
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillValidMapUnit(unit))
        return 0;

    return SkillSelfHealPower(unit);
}

static s8 SkillBattleUnitPhysicalPowerWeaponEligible(const struct BattleUnit * bu, s8 uiStats)
{
    if (bu == NULL || bu->weapon == 0 || (bu->unit.state & US_IN_BALLISTA)
        || !(bu->weaponAttributes & IA_WEAPON) || (bu->weaponAttributes & (IA_MAGIC | IA_STAFF)))
        return FALSE;

    if (bu->weaponAttributes & IA_MAGICDAMAGE)
    {
        int item = GetItemIndex(bu->weapon);

        if (!uiStats || (item != ITEM_SWORD_LIGHTBRAND && item != ITEM_SWORD_WINDSWORD))
            return FALSE;
    }

    return TRUE;
}

s32 SkillBattleUnitWaitStrengthBonus(const struct BattleUnit * bu, s8 uiStats)
{
    if (!SkillBattleUnitPhysicalPowerWeaponEligible(bu, uiStats)
        || GetItemIndex(bu->weapon) == ITEM_MONSTER_STONE)
        return 0;

    return SkillUnitWaitStrengthBonus(&bu->unit);
}

s32 SkillBattleUnitEnergizedBonus(const struct BattleUnit * bu, s8 uiStats)
{
    if (!SkillBattleUnitPhysicalPowerWeaponEligible(bu, uiStats))
        return 0;

    return SkillUnitEnergizedBonus(&bu->unit);
}

static s8 SkillMapDeploymentValid(u8 id)
{
    int first;
    s32 slots;

    if (id == 0 || (id & 0xC0) == FACTION_PURPLE)
        return FALSE;
    if (!SkillRosterFactionSlots((int)(id & 0xC0), &first, &slots) || slots <= 0)
        return FALSE;

    return (int)id >= first && (int)id < first + slots;
}

static s8 SkillGetBehindMeHolderValid(const struct Unit * unit)
{
    struct Unit * live;
    u8 id;

    if (!SkillValidMapUnit(unit) || unit->curHP <= 0 || (unit->state & US_IN_BALLISTA))
        return FALSE;

    id = (u8)unit->index;
    if (!SkillMapDeploymentValid(id))
        return FALSE;

    live = GetUnit((int)id);
    if (!UNIT_IS_VALID(live) || live->pClassData == NULL
        || UNIT_CHAR_ID(live) == 0 || UNIT_CLASS_ID(live) == CLASS_NONE
        || live->curHP <= 0
        || (live->state & (US_UNAVAILABLE | US_RESCUED | US_IN_BALLISTA))
        || live->pCharacterData != unit->pCharacterData
        || live->pClassData != unit->pClassData || (u8)live->index != id)
        return FALSE;

    return TRUE;
}

static s8 SkillGetBehindMeSelectedUnit(const struct Unit * unit, u8 id)
{
    if (gActiveUnit != NULL && gActiveUnit != unit)
        return FALSE;
    if (gActiveUnitId != 0 && gActiveUnitId != id)
        return FALSE;

    return gActiveUnit == unit || gActiveUnitId == id;
}

static s8 SkillGetBehindMeUnitsAllied(int left, int right)
{
    // AreUnitsAllied compares deployment ID faction bits; blue and green
    // therefore count as allied even though their exact factions differ.
    return (left & FACTION_RED) == (right & FACTION_RED);
}

static struct Unit * SkillGetBehindMeCombatantValid(const struct BattleUnit * bu, s8 initiator)
{
    struct Unit * live;
    u8 id;
    u8 mapId;

    if (!SkillValidBattleUnit(bu) || bu->unit.curHP <= 0
        || !SkillPositionOnMap(&bu->unit) || !SkillMapDeploymentValid((u8)bu->unit.index))
        return NULL;

    id = (u8)bu->unit.index;
    live = GetUnit((int)id);
    if (!UNIT_IS_VALID(live) || live->pClassData == NULL
        || UNIT_CHAR_ID(live) == 0 || UNIT_CLASS_ID(live) == CLASS_NONE
        || live->pCharacterData != bu->unit.pCharacterData
        || live->pClassData != bu->unit.pClassData || (u8)live->index != id
        || live->curHP != bu->unit.curHP || live->xPos != bu->unit.xPos
        || live->yPos != bu->unit.yPos
        // Self-heal and this skill use temporary battle/roster state bits.
        || ((live->state ^ bu->unit.state) & ~(US_ENERGIZED | US_GET_BEHIND_ME)) != 0
        || (live->state & (US_UNAVAILABLE | US_RESCUED)))
        return NULL;

    if ((live->state & US_BIT9) && (!gPlaySt.chapterVisionRange || UNIT_FACTION(live) != FACTION_RED))
        return NULL;
    if (!initiator)
        return SkillAllyOnMap(live, id) ? live : NULL;

    // The active red unit can retain its fog flag from the tile it left.
    if ((live->state & US_IN_BALLISTA) || !gBmMapUnit || !gBmMapUnit[live->yPos])
        return NULL;
    mapId = gBmMapUnit[live->yPos][live->xPos];
    if (mapId == id)
        return (live->state & US_HIDDEN) ? NULL : live;

    // A selected unit can have a temporary empty map cell while its
    // destination is being committed. It must still be the active unit.
    if (mapId != 0 || !(live->state & (US_HIDDEN | US_UNSELECTABLE))
        || !SkillGetBehindMeSelectedUnit(live, id))
        return NULL;

    return live;
}

static s8 SkillGetBehindMeCatalogConfigured(void)
{
    s32 i;
    s32 j;

    if (SKILL_CATALOG_DEFS_COUNT <= 0 || SKILL_CATALOG_GRANTS_COUNT <= 0)
        return FALSE;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
    {
        if (sSkillDefs[i].effectKind != SKILL_EFFECT_ALLY_ATTACKED_POWER
            || sSkillDefs[i].bonus <= 0)
            continue;
        for (j = 0; j < SKILL_CATALOG_GRANTS_COUNT; j++)
            if (sSkillGrants[j].skillId == sSkillDefs[i].skillId)
                return TRUE;
    }

    return FALSE;
}

void SkillExpireGetBehindMe(struct Unit * unit)
{
    if (unit != NULL)
        unit->state &= ~US_GET_BEHIND_ME;
}

s32 SkillUnitGetBehindMeBonus(const struct Unit * unit)
{
    if (unit == NULL || !(unit->state & US_GET_BEHIND_ME)
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillGetBehindMeCatalogConfigured())
        return 0;

    if (!SkillGetBehindMeHolderValid(unit))
        return 0;

    return SkillGetBehindMeBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), TRUE);
}

void SkillOnAllyAttacked(const struct BattleUnit * actor, const struct BattleUnit * target, s8 realCombat)
{
    struct Unit * liveActor;
    struct Unit * liveTarget;
    struct Unit * holder;
    u8 actorId;
    u8 targetId;
    u8 id;
    s32 dx;
    s32 dy;
    s32 x;
    s32 y;

    if (!realCombat || !SkillGetBehindMeCatalogConfigured()
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return;

    if (actor == NULL || target == NULL || actor->weapon == 0
        || !(actor->weaponAttributes & IA_WEAPON) || (actor->weaponAttributes & IA_STAFF))
        return;

    liveActor = SkillGetBehindMeCombatantValid(actor, TRUE);
    liveTarget = SkillGetBehindMeCombatantValid(target, FALSE);
    if (liveActor == NULL || liveTarget == NULL)
        return;

    actorId = (u8)actor->unit.index;
    targetId = (u8)target->unit.index;
    if (actorId == targetId
        || (actor->unit.xPos == target->unit.xPos && actor->unit.yPos == target->unit.yPos))
        return;

    // Hostility is checked separately from the exact-faction aura below.
    if (SkillGetBehindMeUnitsAllied((u8)liveActor->index, (u8)liveTarget->index))
        return;

    // Inspect only the defender's bounded 2-tile Manhattan neighborhood.
    // Visible cells use their map ID directly; only fogged empty cells need
    // the roster scan in SkillFogAllyAt.
    for (dy = -2; dy <= 2; dy++)
    {
        for (dx = -2; dx <= 2; dx++)
        {
            if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) > 2
                || (dx == 0 && dy == 0))
                continue;

            x = target->unit.xPos + dx;
            y = target->unit.yPos + dy;
            holder = SkillAllyAt(UNIT_FACTION(liveTarget), x, y);
            if (holder == NULL || (holder->state & US_IN_BALLISTA))
                continue;

            id = (u8)holder->index;
            if (id == actorId || id == targetId || !SkillMapDeploymentValid(id))
                continue;

            if (SkillGetBehindMeBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
                UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder), TRUE) > 0)
                holder->state |= US_GET_BEHIND_ME;
        }
    }
}

s32 SkillBattleUnitGetBehindMeBonus(const struct BattleUnit * bu, s8 uiStats)
{
    if (!SkillBattleUnitPhysicalPowerWeaponEligible(bu, uiStats)
        || GetItemIndex(bu->weapon) == ITEM_MONSTER_STONE)
        return 0;

    return SkillUnitGetBehindMeBonus(&bu->unit);
}

void ApplySkillInitiatorEffects(const struct BattleUnit * actor, struct BattleUnit * target)
{
    if (SKILL_CATALOG_INITIATOR_COUNT == 0 || (gBmSt.gameStateBits & BM_FLAG_LINKARENA))
        return;
    if (!SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index)
        return;

    target->battleAvoidRate = SkillInitiatorTargetAvoid(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), target->battleAvoidRate);
}

s8 SkillUnitUsesOpponentHistory(const struct Unit * unit)
{
    s32 i;

    if (!UNIT_IS_VALID(unit) || unit->pClassData == NULL)
        return FALSE;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
    {
        if ((sSkillDefs[i].effectKind == SKILL_EFFECT_FOE_CRIT
                || sSkillDefs[i].effectKind == SKILL_EFFECT_RECENT_OPPONENT_HIT)
            && SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), sSkillDefs[i].skillId))
            return TRUE;
    }

    return FALSE;
}

static void SkillApplyFoeCrit(const struct Unit * holder, struct BattleUnit * foe)
{
    foe->battleCritRate = SkillOpponentCrit(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder),
        SkillHistoryMatches((u8)holder->index, (u8)foe->unit.index), foe->battleCritRate);
}

static void SkillApplyRecentHit(struct BattleUnit * holder, const struct Unit * foe)
{
    holder->battleHitRate += SkillSingleMindedBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&holder->unit), UNIT_CLASS_ID(&holder->unit),
        SkillHistoryMatches((u8)holder->unit.index, (u8)foe->index));
}

void ApplySkillOpponentEffects(struct BattleUnit * actor, struct BattleUnit * target, s8 realCombat)
{
    s8 hasCrit = FALSE;
    s8 hasHit = FALSE;
    s32 i;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
    {
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_FOE_CRIT)
            hasCrit = TRUE;
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_RECENT_OPPONENT_HIT)
            hasHit = TRUE;
    }
    if (!hasHit && !hasCrit)
        return;

    if (hasHit)
    {
        if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_RECENT_OPPONENT_HIT))
            return;

        SkillApplyRecentHit(actor, &target->unit);
        SkillApplyRecentHit(target, &actor->unit);
    }
    else if ((gBmSt.gameStateBits & BM_FLAG_LINKARENA)
        || !SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index || !SkillPairCatalogValid())
        return;

    if (hasCrit)
    {
        SkillApplyFoeCrit(&actor->unit, target);
        SkillApplyFoeCrit(&target->unit, actor);
    }

    // Both skills and both sides must read the previous opponents first.
    if (realCombat)
        SkillHistoryRecord((u8)actor->unit.index, (u8)target->unit.index);
}

static void SkillApplyMaleFoeHit(const struct BattleUnit * holder, struct BattleUnit * foe)
{
    if (holder == NULL || foe == NULL || holder == foe)
        return;
    if (holder->unit.pCharacterData == NULL || holder->unit.pClassData == NULL
        || foe->unit.pCharacterData == NULL || foe->unit.pClassData == NULL)
        return;

    foe->battleHitRate = SkillMaleFoeHit(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&holder->unit), UNIT_CLASS_ID(&holder->unit),
        (UNIT_CATTRIBUTES(&foe->unit) & CA_FEMALE) != 0, foe->battleHitRate);
}

void ApplySkillDisarmingSigh(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (SKILL_CATALOG_DEFS_COUNT == 0 || (gBmSt.gameStateBits & BM_FLAG_LINKARENA))
        return;
    if (!SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index || actor->unit.curHP <= 0 || target->unit.curHP <= 0)
        return;

    SkillApplyMaleFoeHit(actor, target);
    SkillApplyMaleFoeHit(target, actor);
}

void ApplySkillFairFight(struct BattleUnit * actor, struct BattleUnit * target)
{
    s32 bonus;

    if (SKILL_CATALOG_DEFS_COUNT == 0 || (gBmSt.gameStateBits & BM_FLAG_LINKARENA))
        return;
    if (!SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index || actor->unit.curHP <= 0 || target->unit.curHP <= 0)
        return;

    bonus = SkillInitiatorCounterHitBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), target->canCounter, target->weapon != 0);
    actor->battleHitRate += bonus;
    target->battleHitRate += bonus;
}

static void SkillApplyAuraToCombatant(struct BattleUnit * bu, const struct BattleUnit * other)
{
    struct SkillAdjacencyContext ctx;
    struct SkillAdjacencyNeighbor neighbors[6];
    struct SkillAuraDelta delta;
    s32 neighborCount;
    s32 i;

    ctx.depId = (u16)(u8)bu->unit.index;
    ctx.charId = UNIT_CHAR_ID(&bu->unit);
    ctx.classId = (bu->unit.pClassData != NULL) ? UNIT_CLASS_ID(&bu->unit) : CLASS_NONE;
    ctx.x = bu->unit.xPos;
    ctx.y = bu->unit.yPos;
    ctx.faction = (u8)UNIT_FACTION(&bu->unit);
    ctx.isValid = TRUE;

    SkillAdjacencyCollectNeighbors(bu, other, neighbors, 6, &neighborCount);

    for (i = 0; i < neighborCount; i++)
    {
        const struct Unit * live = GetUnit(neighbors[i].depId);

        if (!SkillAllyOnMap(live, neighbors[i].depId)
            || live->xPos != neighbors[i].x || live->yPos != neighbors[i].y
            || UNIT_CHAR_ID(live) != neighbors[i].charId || UNIT_CLASS_ID(live) != neighbors[i].classId)
            neighbors[i].isValid = FALSE;
    }

    SkillEvalAuraDelta(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT,
        &ctx, neighbors, neighborCount, (u8)other->unit.index, &delta);

    if (delta.attack != 0 && GetItemIndex(bu->weapon) != ITEM_MONSTER_STONE)
        bu->battleAttack += (short)delta.attack;
    if (delta.defense != 0)
        bu->battleDefense += (short)delta.defense;
}

void ApplySkillDivinelyInspiring(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (SKILL_CATALOG_AURA_COUNT <= 0 || (gBmSt.gameStateBits & BM_FLAG_LINKARENA))
        return;
    if (!SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index || actor->unit.curHP <= 0 || target->unit.curHP <= 0)
        return;
    if (!gBmMapUnit || !SkillPositionOnMap(&actor->unit) || !SkillPositionOnMap(&target->unit))
        return;

    SkillApplyAuraToCombatant(actor, target);
    SkillApplyAuraToCombatant(target, actor);
}

void ApplySkillRawCritBonusWithOther(struct BattleUnit *bu, const struct BattleUnit *other)
{
    struct SkillCritContext ctx;
    struct SkillAdjacencyContext adjacencyCtx;
    struct SkillAdjacencyBonuses bonuses;
    struct SkillAdjacencyNeighbor neighbors[6];
    s32 neighborCount;
    s32 delta;

    if (bu == NULL || bu->unit.pCharacterData == NULL)
        return;

    ctx.charId = UNIT_CHAR_ID(&bu->unit);
    ctx.classId = (bu->unit.pClassData != NULL) ? UNIT_CLASS_ID(&bu->unit) : CLASS_NONE;
    ctx.currentHp = bu->hpInitial;
    ctx.effectiveMaxHp = (s8)SkillEffectiveMaxHp(
        bu->unit.maxHP,
        GetItemHpBonus(GetUnitEquippedWeapon(&bu->unit)),
        GetItemHpBonus(bu->weapon));

    delta = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        &ctx, NULL);

    if (SKILL_CATALOG_ADJACENCY_COUNT > 0 && (gBmSt.gameStateBits & BM_FLAG_LINKARENA) == 0
        && gBmMapUnit && SkillPositionOnMap(&bu->unit) && bu->unit.curHP > 0 && SkillValidBattleUnit(bu))
    {
        adjacencyCtx.depId = (u8)bu->unit.index;
        adjacencyCtx.charId = ctx.charId;
        adjacencyCtx.classId = ctx.classId;
        adjacencyCtx.x = bu->unit.xPos;
        adjacencyCtx.y = bu->unit.yPos;
        adjacencyCtx.faction = (u8)UNIT_FACTION(&bu->unit);
        adjacencyCtx.isValid = TRUE;

        SkillAdjacencyCollectNeighbors(bu, other, neighbors, 6, &neighborCount);
        SkillEvalAdjacencyBonuses(
            sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
            sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
            sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
            &adjacencyCtx, neighbors, neighborCount, &bonuses);
        delta += bonuses.crit;
        if (bonuses.avoid != 0)
            bu->battleAvoidRate += bonuses.avoid;
    }

    SkillApplyIsolationBonus(bu, other);

    bu->battleCritRate += delta;
}

static s8 SkillRosterFactionSlots(int faction, int * firstId, s32 * slotCount)
{
    switch (faction)
    {
    case FACTION_BLUE:
        *firstId = FACTION_BLUE + 1;
        *slotCount = SKILL_ROSTER_MAX_SLOTS;
        return 1;

    case FACTION_RED:
        *firstId = FACTION_RED + 1;
        *slotCount = 50;
        return 1;

    case FACTION_GREEN:
        *firstId = FACTION_GREEN + 1;
        *slotCount = 20;
        return 1;

    case FACTION_PURPLE:
        *firstId = FACTION_PURPLE + 1;
        *slotCount = 5;
        return 1;

    default:
        return 0;
    }
}

static s8 SkillPositionOnMap(const struct Unit * unit)
{
    return unit->xPos >= 0 && unit->xPos < gBmMapSize.x
        && unit->yPos >= 0 && unit->yPos < gBmMapSize.y;
}

static s8 SkillAllyOnMap(const struct Unit * ally, int id)
{
    int x;
    int y;

    if (!UNIT_IS_VALID(ally) || !ally->pClassData || !UNIT_CHAR_ID(ally) || UNIT_CLASS_ID(ally) == CLASS_NONE
        || (u8)ally->index != id || ally->curHP <= 0
        || (ally->state & (US_UNAVAILABLE | US_RESCUED | US_HIDDEN))
        || !SkillPositionOnMap(ally))
        return FALSE;

    x = ally->xPos;
    y = ally->yPos;
    if (!gBmMapUnit || !gBmMapUnit[y])
        return FALSE;
    if (gBmMapUnit[y][x])
        return gBmMapUnit[y][x] == id;

    // Fog removes the deployment ID from the visible map but leaves a unit marker.
    return gPlaySt.chapterVisionRange && (ally->state & US_BIT9)
        && gBmMapHidden && gBmMapHidden[y] && (gBmMapHidden[y][x] & HIDDEN_BIT_UNIT);
}

static void SkillShareStaffHeal(struct Unit * holder, struct Unit * caster, s32 share)
{
    int first;
    s32 slots;
    int id;

    if (!SkillRosterFactionSlots(UNIT_FACTION(holder), &first, &slots))
        return;

    for (id = first; id < first + slots; id++)
    {
        struct Unit * ally = GetUnit(id);
        s32 dx;
        s32 dy;
        s32 missing;

        // The active staff user can be hidden while the action is running.
        if (ally == caster)
        {
            if (id != (u8)caster->index)
                continue;
        }
        else if (!SkillAllyOnMap(ally, id))
            continue;

        dx = holder->xPos - ally->xPos;
        dy = holder->yPos - ally->yPos;
        if (!((dx == 0 && (dy == 1 || dy == -1)) || (dy == 0 && (dx == 1 || dx == -1))))
            continue;

        missing = GetUnitMaxHp(ally) - ally->curHP;
        if (missing > 0)
            AddUnitHp(ally, share < missing ? share : missing);
    }
}

void SkillApplyDiffuseHealer(struct BattleUnit * caster, const u8 gains[0x100])
{
    struct Unit * live;
    int slot;
    int id;
    int item;

    if (!caster || !gains || SKILL_CATALOG_DEFS_COUNT == 0
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillMapDeploymentValid((u8)caster->unit.index) || !SkillValidBattleUnit(caster))
        return;

    item = GetItemIndex(caster->weaponBefore);
    if (item != ITEM_STAFF_HEAL && item != ITEM_STAFF_MEND && item != ITEM_STAFF_RECOVER
        && item != ITEM_STAFF_PHYSIC && item != ITEM_STAFF_FORTIFY && item != ITEM_STAFF_LATONA)
        return;

    id = (u8)caster->unit.index;
    live = GetUnit(id);
    slot = caster->weaponSlotIndex;
    if (!SkillValidMapUnit(live) || (u8)live->index != id
        || live->pCharacterData != caster->unit.pCharacterData || live->pClassData != caster->unit.pClassData
        || live->curHP <= 0 || live->curHP != caster->unit.curHP
        || live->xPos != caster->unit.xPos || live->yPos != caster->unit.yPos
        || !SkillPositionOnMap(live) || !gBmMapUnit || !gBmMapUnit[live->yPos]
        || (gBmMapUnit[live->yPos][live->xPos] && gBmMapUnit[live->yPos][live->xPos] != id)
        || (!SkillAllyOnMap(live, id) && !SkillGetBehindMeSelectedUnit(live, id))
        || slot >= (int)ARRAY_COUNT(live->items) || !(caster->weaponBefore >> 8)
        || caster->weapon != caster->weaponBefore || live->items[slot] != caster->weaponBefore
        || !SkillPairCatalogValid())
        return;

    // Freeze the direct healing for every recipient before any area shares.
    // Another holder's share cannot enlarge this holder's contribution.
    for (id = 1; id < 0x100; id++)
    {
        struct Unit * holder;
        s32 share;

        if (!gains[id] || !SkillMapDeploymentValid(id)
            || !SkillGetBehindMeUnitsAllied(id, live->index))
            continue;

        holder = GetUnit(id);
        // An active caster can be hidden. Only a direct self-heal can
        // supply a gain for the caster, never another holder's share.
        if (holder == live)
        {
            if (!SkillUnitClassBonus(live, SKILL_EFFECT_SELF_HEALING) || caster->hpInitial <= 0
                || caster->unit.curHP - caster->hpInitial != gains[id])
                continue;
        }
        else if (!SkillAllyOnMap(holder, id))
            continue;

        if (gains[id] >= holder->curHP || holder->curHP > GetUnitMaxHp(holder))
            continue;

        share = SkillDiffuseHealerAmount(
            sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
            UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder), gains[id]);
        if (share > 0)
            SkillShareStaffHeal(holder, live, share);
    }

    // UpdateActorFromBattle writes the battle copy back after staff animations.
    caster->unit.curHP = live->curHP;
}

static s32 SkillCollectPairAllies(const struct Unit * owner, const struct Unit * foe,
    struct SkillAllyPosition * allies)
{
    int first;
    s32 slots;
    s32 count = 0;
    int id;

    if (owner == NULL || foe == NULL || allies == NULL)
        return 0;
    if (!SkillRosterFactionSlots(UNIT_FACTION(owner), &first, &slots))
        return 0;

    for (id = first; id < first + slots; id++)
    {
        const struct Unit * ally = GetUnit(id);

        if (id == (u8)owner->index || id == (u8)foe->index || !SkillAllyOnMap(ally, id)
            || UNIT_FACTION(ally) != UNIT_FACTION(owner))
            continue;
        // The attacker can occupy a different tile in a forecast or AI simulation.
        if (ally->xPos == foe->xPos && ally->yPos == foe->yPos)
            continue;

        if (count >= SKILL_ROSTER_MAX_SLOTS)
            break;
        allies[count].depId = id;
        allies[count].x = ally->xPos;
        allies[count].y = ally->yPos;
        allies[count].isFemale = (UNIT_CATTRIBUTES(ally) & CA_FEMALE) != 0;
        count++;
    }

    return count;
}

static s8 SkillPairCombatantsValid(const struct BattleUnit * actor, const struct BattleUnit * target)
{
    if (gBmSt.gameStateBits & BM_FLAG_LINKARENA)
        return FALSE;
    if (!SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->unit.index == target->unit.index || !gBmMapUnit
        || actor->unit.curHP <= 0 || target->unit.curHP <= 0
        || !SkillPositionOnMap(&actor->unit) || !SkillPositionOnMap(&target->unit))
        return FALSE;
    return TRUE;
}

static s8 SkillPairCatalogValid(void)
{
    return SkillValidateFullCatalogWithPairEffectsAndAura(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT,
        sSkillPairGuardEffects, SKILL_CATALOG_PAIR_GUARD_COUNT,
        sSkillPairAttackEffects, SKILL_CATALOG_PAIR_ATTACK_COUNT,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT) == SKILL_CATALOG_OK;
}

s32 SkillUnitClassBonus(const struct Unit * unit, u8 kind)
{
    s32 i;

    if (!unit || !unit->pCharacterData || !unit->pClassData)
        return 0;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == kind && SkillPairCatalogValid())
            return SkillClassEffectBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), kind);

    return 0;
}

static s8 SkillKnightlyEscortConfigured(void)
{
    s32 i;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID)
            return TRUE;
    return FALSE;
}

// Manhattan distance one or two, excluding the center.
static const s8 sKnightlyEscortOffsets[][2] =
{
    { 0, -2 }, { -1, -1 }, { 0, -1 }, { 1, -1 },
    { -2, 0 }, { -1, 0 }, { 1, 0 }, { 2, 0 },
    { -1, 1 }, { 0, 1 }, { 1, 1 }, { 0, 2 },
};

static const struct Unit * SkillKnightlyEscortAllyAt(
    const struct Unit * recipient, const struct Unit * other, int x, int y)
{
    const struct Unit * ally;
    int faction = UNIT_FACTION(recipient);

    // Battle positions override live occupants. Ignore both combatants' old slots.
    if (x == recipient->xPos && y == recipient->yPos)
        return recipient;
    if (x == other->xPos && y == other->yPos)
        return UNIT_FACTION(other) == faction ? other : NULL;

    ally = SkillAllyAt(faction, x, y);
    if (!ally || ally->index == recipient->index || ally->index == other->index)
        return NULL;
    return ally;
}

static s32 SkillKnightlyEscortHolderBonus(const struct Unit * holder,
    const struct Unit * recipient, const struct Unit * other, s32 best)
{
    s32 amount;
    s32 count = 0;
    int i;

    if (!holder)
        return best;
    amount = SkillKnightlyEscortBonusFromValidCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder));
    if (amount <= best)
        return best;

    // Two women on opposite sides can be four tiles apart.
    for (i = 0; i < (int)ARRAY_COUNT(sKnightlyEscortOffsets); i++)
    {
        const struct Unit * ally = SkillKnightlyEscortAllyAt(recipient, other,
            holder->xPos + sKnightlyEscortOffsets[i][0], holder->yPos + sKnightlyEscortOffsets[i][1]);

        if (ally && (UNIT_CATTRIBUTES(ally) & CA_FEMALE) && ++count == 2)
            return amount;
    }
    return best;
}

static void SkillApplyKnightlyEscort(struct BattleUnit * bu, const struct Unit * other)
{
    const struct Unit * recipient = &bu->unit;
    s32 best = SkillKnightlyEscortHolderBonus(recipient, recipient, other, 0);
    int i;

    if (UNIT_CATTRIBUTES(recipient) & CA_FEMALE)
    {
        for (i = 0; i < (int)ARRAY_COUNT(sKnightlyEscortOffsets); i++)
        {
            const struct Unit * holder = SkillKnightlyEscortAllyAt(recipient, other,
                recipient->xPos + sKnightlyEscortOffsets[i][0], recipient->yPos + sKnightlyEscortOffsets[i][1]);

            best = SkillKnightlyEscortHolderBonus(holder, recipient, other, best);
        }
    }

    bu->battleHitRate += (short)best;
    bu->battleAvoidRate += (short)best;
}

void ApplySkillKnightlyEscort(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillKnightlyEscortConfigured() || (gBmSt.gameStateBits & BM_FLAG_PREPSCREEN)
        || !SkillPairCombatantsValid(actor, target)
        || !gBmMapUnit[actor->unit.yPos] || !gBmMapUnit[target->unit.yPos]
        || (actor->unit.xPos == target->unit.xPos && actor->unit.yPos == target->unit.yPos)
        || !SkillPairCatalogValid())
        return;

    SkillApplyKnightlyEscort(actor, &target->unit);
    SkillApplyKnightlyEscort(target, &actor->unit);
}

static s8 SkillCombatantPresent(const struct Unit * unit, s8 initiator, int liveHp)
{
    u8 id = (u8)unit->index;
    const struct Unit * live = GetUnit(id);
    u8 occupant;

    if (!UNIT_IS_VALID(live) || live->pCharacterData != unit->pCharacterData
        || live->pClassData != unit->pClassData || (u8)live->index != id
        || live->curHP != liveHp || (live->state & (US_UNAVAILABLE | US_RESCUED))
        || ((live->state | unit->state) & US_IN_BALLISTA)
        || !SkillPositionOnMap(live) || !gBmMapUnit[unit->yPos])
        return FALSE;

    occupant = gBmMapUnit[unit->yPos][unit->xPos];
    if (!initiator)
        return occupant == id && live->xPos == unit->xPos && live->yPos == unit->yPos
            && !((live->state | unit->state) & US_HIDDEN);

    // Movement forecasts and AI can carry a projected tile in the battle copy.
    if (((live->state | unit->state) & US_HIDDEN) && !SkillGetBehindMeSelectedUnit(live, id))
        return FALSE;
    if (occupant == id)
        return TRUE;
    return occupant == 0 && (SkillGetBehindMeSelectedUnit(live, id)
        || live->xPos != unit->xPos || live->yPos != unit->yPos);
}

s8 SkillClassCombatReady(const struct BattleUnit * actor, const struct BattleUnit * target, u8 kind)
{
    return SkillCombatRateReady(actor, target, kind);
}

static s8 SkillCombatRateReady(const struct BattleUnit * actor,
    const struct BattleUnit * target, u8 kind)
{
    s32 i;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == kind)
            break;
    if (i == SKILL_CATALOG_DEFS_COUNT || !actor || !target
        || (gBmSt.gameStateBits & BM_FLAG_PREPSCREEN)
        || !SkillMapDeploymentValid((u8)actor->unit.index)
        || !SkillMapDeploymentValid((u8)target->unit.index)
        || !SkillPairCombatantsValid(actor, target)
        || SkillGetBehindMeUnitsAllied((u8)actor->unit.index, (u8)target->unit.index)
        || (actor->unit.xPos == target->unit.xPos && actor->unit.yPos == target->unit.yPos))
        return FALSE;

    // During hit resolution only the battle copies have taken damage.
    if (kind == SKILL_EFFECT_COUNTER_DAMAGE_PERCENT
        || kind == SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION
        || kind == SKILL_EFFECT_OWN_POWER_PERCENT
        || kind == SKILL_EFFECT_DEFENSE_PIERCE_PERCENT
        || kind == SKILL_EFFECT_MERCILESS
        || kind == SKILL_EFFECT_PINCER_ATTACK
        || kind == SKILL_EFFECT_SANDSTORM
        || kind == SKILL_EFFECT_SOL
        || kind == SKILL_EFFECT_TOME_FOE_POWER_PERCENT)
        return SkillCombatantPresent(&actor->unit, TRUE, actor->hpInitial)
            && SkillCombatantPresent(&target->unit, FALSE, target->hpInitial) && SkillPairCatalogValid();

    return SkillCombatantPresent(&actor->unit, TRUE, actor->unit.curHP)
        && SkillCombatantPresent(&target->unit, FALSE, target->unit.curHP) && SkillPairCatalogValid();
}

s32 SkillBackAtYouDamage(const struct BattleUnit * actor, const struct BattleUnit * target,
    const struct BattleHit * hits, s32 current, s32 damage, s8 (*roll)(int))
{
    s32 i;
    s32 taken = 0;
    s32 bonus;
    int chance;

    if (!roll || !hits || current <= 0 || current >= BATTLE_HIT_MAX - 1
        || damage < 0 || damage >= BATTLE_MAX_DAMAGE
        || !(hits[current].info & BATTLE_HIT_INFO_RETALIATION)
        || (hits[current].info & BATTLE_HIT_INFO_END)
        || (hits[current].attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_GREATSHLD
            | BATTLE_HIT_ATTR_SILENCER | BATTLE_HIT_ATTR_CHAIN))
        || !SkillCombatRateReady(actor, target, SKILL_EFFECT_COUNTER_DAMAGE_PERCENT)
        || !target->canCounter || !target->weapon || target->unit.skl <= 0
        || GetItemIndex(target->weapon) == ITEM_MONSTER_STONE
        || GetItemWeaponEffect(target->weapon) == WPN_EFFECT_HPHALVE)
        return damage;

    // Count actual incoming hits, including assists and Brave strikes.
    // Prior counters and self-inflicted damage never contribute.
    for (i = 0; i < current; i++)
    {
        if (hits[i].info & (BATTLE_HIT_INFO_END | BATTLE_HIT_INFO_FINISHES))
            return damage;
        if (!(hits[i].info & BATTLE_HIT_INFO_RETALIATION)
            && !(hits[i].attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_DEVIL))
            && hits[i].hpChange > 0)
            taken += hits[i].hpChange;
    }

    if (taken >= target->hpInitial)
        return damage;
    bonus = SkillBackAtYouBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&target->unit), UNIT_CLASS_ID(&target->unit), taken);
    chance = target->unit.skl;
    if (bonus > 0 && roll(chance > 100 ? 100 : chance))
        damage += bonus;

    return damage > BATTLE_MAX_DAMAGE ? BATTLE_MAX_DAMAGE : damage;
}

static s8 SkillUsesTome(const struct BattleUnit * attacker)
{
    int item = GetItemIndex(attacker->weapon);

    if ((attacker->weaponAttributes & (IA_WEAPON | IA_MAGIC | IA_STAFF)) != (IA_WEAPON | IA_MAGIC)
        || (!(attacker->weapon >> 8) && !(attacker->weaponAttributes & IA_UNBREAKABLE)))
        return FALSE;

    // Magic swords can change battle type, and monster attacks can use Dark.
    switch (attacker->weaponType)
    {
    case ITYPE_ANIMA:
        return (item >= ITEM_ANIMA_FIRE && item <= ITEM_ANIMA_EXCALIBUR)
            || item == ITEM_ANIMA_AIRCALIBUR;
    case ITYPE_LIGHT:
        return (item >= ITEM_LIGHT_LIGHTNING && item <= ITEM_LIGHT_LUCE)
            || item == ITEM_LIGHT_IVALDI;
    case ITYPE_DARK:
        return (item >= ITEM_DARK_FLUX && item <= ITEM_DARK_GLEIPNIR)
            || item == ITEM_DARK_NAGLFAR;
    }

    return FALSE;
}

static s8 SkillPowerStrikeReady(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, u8 kind)
{
    s8 counter;

    if (!hit || damage < 0 || damage >= BATTLE_MAX_DAMAGE
        || (hit->info & (BATTLE_HIT_INFO_END | BATTLE_HIT_INFO_FINISHES))
        || (hit->attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_GREATSHLD
            | BATTLE_HIT_ATTR_SILENCER | BATTLE_HIT_ATTR_CHAIN | BATTLE_HIT_ATTR_DEVIL
            | BATTLE_HIT_ATTR_HPHALVE | BATTLE_HIT_ATTR_PETRIFY)))
        return FALSE;

    counter = (hit->info & BATTLE_HIT_INFO_RETALIATION) != 0;
    return SkillCombatRateReady(counter ? defender : attacker, counter ? attacker : defender, kind)
        && (!counter || attacker->canCounter) && attacker->unit.skl > 0;
}

static s32 SkillRollPowerBonus(s32 damage, s32 bonus, int chance, s8 (*roll)(int))
{
    if (bonus > 0 && roll(chance > 100 ? 100 : chance))
        damage += bonus;

    return damage > BATTLE_MAX_DAMAGE ? BATTLE_MAX_DAMAGE : damage;
}

s32 SkillGraspingVoidDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int))
{
    s32 bonus;

    if (!roll || !SkillPowerStrikeReady(attacker, defender, hit, damage, SKILL_EFFECT_TOME_FOE_POWER_PERCENT)
        || !SkillUsesTome(attacker) || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE)
        return damage;

    bonus = SkillGraspingVoidBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&attacker->unit), UNIT_CLASS_ID(&attacker->unit), defender->unit.pow);
    return SkillRollPowerBonus(damage, bonus, attacker->unit.skl, roll);
}

void ApplySkillCarefulAim(struct BattleUnit * actor, struct BattleUnit * target, s8 moved)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_STATIONARY_HIT))
        return;

    actor->battleHitRate += SkillCarefulAimBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), moved);
}

void ApplySkillAirRaid(struct BattleUnit * actor, struct BattleUnit * target)
{
    const s8 * costs;
    s32 bonus;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED)
        || actor->terrainId == TERRAIN_NONE || actor->terrainId >= TERRAIN_COUNT)
        return;

    // Match CanUnitCrossTerrain at the projected attack tile, including weather.
    costs = GetUnitMovementCost(&target->unit);
    if (!costs)
        return;

    bonus = SkillAirRaidBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), costs[actor->terrainId] > 0);

    // Preserve support, rank and other Avoid modifiers already in the battle copy.
    actor->battleSpeed += bonus;
    actor->battleAvoidRate += 2 * bonus;
}

static int SkillEquippedWeaponStyle(const struct BattleUnit * bu)
{
    // SetBattleUnitWeapon adjusts magic swords for range before disabling counters.
    int item = bu->weaponBefore;
    int index = GetItemIndex(item);

    if (index <= ITEM_NONE || index >= ITEM_COUNT || index == ITEM_MONSTER_STONE
        || !(bu->weaponAttributes & IA_WEAPON) || (bu->weaponAttributes & IA_STAFF)
        || (!(item >> 8) && !(bu->weaponAttributes & IA_UNBREAKABLE)))
        return SKILL_STYLE_NONE;

    return bu->weaponAttributes & (IA_MAGIC | IA_MAGICDAMAGE) ? SKILL_STYLE_MAGIC : SKILL_STYLE_PHYSICAL;
}

s32 SkillIgnisDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int))
{
    s32 bonus;

    if (!roll || !SkillPowerStrikeReady(attacker, defender, hit, damage, SKILL_EFFECT_OWN_POWER_PERCENT)
        || SkillEquippedWeaponStyle(attacker) == SKILL_STYLE_NONE
        || GetItemIndex(attacker->weapon) != GetItemIndex(attacker->weaponBefore)
        || (!(attacker->weapon >> 8) && !(attacker->weaponAttributes & IA_UNBREAKABLE))
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE)
        return damage;

    bonus = SkillIgnisBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&attacker->unit), UNIT_CLASS_ID(&attacker->unit), attacker->unit.pow);
    return SkillRollPowerBonus(damage, bonus, attacker->unit.skl, roll);
}

s32 SkillResolveGoldenLotus(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s8 (*roll)(int))
{
    s8 counter;
    s32 reduced;
    int chance;

    if (!hit || !roll || damage <= 0 || damage > BATTLE_MAX_DAMAGE
        || (hit->info & BATTLE_HIT_INFO_END)
        || (hit->attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_GREATSHLD
            | BATTLE_HIT_ATTR_SILENCER | BATTLE_HIT_ATTR_CHAIN | BATTLE_HIT_ATTR_DEVIL
            | BATTLE_HIT_ATTR_HPHALVE | BATTLE_HIT_ATTR_PETRIFY)))
        return damage;

    // Validate map identities in their original roles, even on a counter.
    counter = (hit->info & BATTLE_HIT_INFO_RETALIATION) != 0;
    if (!SkillCombatRateReady(counter ? defender : attacker, counter ? attacker : defender,
            SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION)
        || (counter && !attacker->canCounter) || defender->unit.skl <= 0
        || !attacker->weapon || SkillEquippedWeaponStyle(attacker) != SKILL_STYLE_PHYSICAL
        || GetItemIndex(attacker->weapon) != GetItemIndex(attacker->weaponBefore)
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE)
        return damage;

    reduced = SkillGoldenLotusDamage(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&defender->unit), UNIT_CLASS_ID(&defender->unit), damage);
    chance = defender->unit.skl;
    if (reduced < damage && roll(chance > 100 ? 100 : chance))
        return reduced;

    return damage;
}

s32 SkillLunaDamage(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 damage, s32 attack, s32 defense, s8 (*roll)(int))
{
    s8 counter;
    s32 retained;
    s32 improved;
    s32 multiplier;
    int chance;

    if (!hit || !roll || damage < 0 || damage >= BATTLE_MAX_DAMAGE
        || attack <= 0 || attack > 0x7FFF || defense <= 0 || defense > 0x7FFF
        || (hit->info & (BATTLE_HIT_INFO_END | BATTLE_HIT_INFO_FINISHES))
        || (hit->attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_GREATSHLD
            | BATTLE_HIT_ATTR_SILENCER | BATTLE_HIT_ATTR_CHAIN | BATTLE_HIT_ATTR_DEVIL
            | BATTLE_HIT_ATTR_HPHALVE | BATTLE_HIT_ATTR_PETRIFY | BATTLE_HIT_ATTR_PIERCE)))
        return damage;

    counter = (hit->info & BATTLE_HIT_INFO_RETALIATION) != 0;
    if (!SkillCombatRateReady(counter ? defender : attacker, counter ? attacker : defender,
            SKILL_EFFECT_DEFENSE_PIERCE_PERCENT)
        || (counter && !attacker->canCounter) || attacker->unit.skl <= 0
        || !attacker->weapon || SkillEquippedWeaponStyle(attacker) == SKILL_STYLE_NONE
        || GetItemIndex(attacker->weapon) != GetItemIndex(attacker->weaponBefore)
        || (attacker->weaponAttributes & IA_NEGATE_DEFENSE)
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE)
        return damage;

    // Damage was clamped to zero before this hook. Recover the original
    // attack margin so a weak strike must still overcome the retained defense.
    multiplier = (hit->attributes & BATTLE_HIT_ATTR_CRIT) ? 3 : 1;
    if (damage != (attack > defense ? (attack - defense) * multiplier : 0))
        return damage;

    retained = SkillLunaDefense(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&attacker->unit), UNIT_CLASS_ID(&attacker->unit), defense);
    improved = (attack - retained) * multiplier;
    chance = attacker->unit.skl;
    if (improved > damage && roll(chance > 100 ? 100 : chance))
        return improved > BATTLE_MAX_DAMAGE ? BATTLE_MAX_DAMAGE : improved;

    return damage;
}

void ApplySkillChaosStyle(struct BattleUnit * actor, struct BattleUnit * target)
{
    s32 bonus;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_OPPOSITE_STYLE_SPEED) || !actor->weapon)
        return;

    bonus = SkillChaosStyleBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit),
        SkillEquippedWeaponStyle(actor), SkillEquippedWeaponStyle(target));

    actor->battleSpeed += bonus;
    actor->battleAvoidRate += 2 * bonus;
}

void ApplySkillNotQuite(struct BattleUnit * actor, struct BattleUnit * target)
{
    s32 penalty;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_INITIATOR_HIT_PENALTY)
        || !target->canCounter || !target->weapon || !(target->weaponAttributes & IA_WEAPON)
        || (target->weaponAttributes & IA_STAFF))
        return;

    penalty = SkillNotQuitePenalty(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), TRUE);
    if (penalty > 0 && target->battleHitRate > 0)
        target->battleHitRate = target->battleHitRate > penalty ? target->battleHitRate - penalty : 0;
}

// Project both combatants at their battle positions. Never also count their
// roster slots, which may be stale or empty during movement simulation.
static const struct Unit * SkillCombatNeighborAt(
    const struct Unit * unit, const struct Unit * other, int x, int y)
{
    const struct Unit * neighbor;
    u8 id;

    if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y || !gBmMapUnit[y])
        return NULL;
    if (x == other->xPos && y == other->yPos)
        return other;

    id = gBmMapUnit[y][x];
    if (id == (u8)unit->index || id == (u8)other->index || !SkillMapDeploymentValid(id))
        return NULL;

    neighbor = GetUnit(id);
    // On red phase the deployment map can also contain units hidden by fog.
    if (!SkillAllyOnMap(neighbor, id) || (neighbor->state & US_BIT9)
        || neighbor->xPos != x || neighbor->yPos != y)
        return NULL;

    return neighbor;
}

static void SkillApplyVerdantFaith(struct BattleUnit * bu, const struct Unit * other)
{
    static const s8 offsets[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const struct Unit * unit = &bu->unit;
    struct SkillAdjacencyContext ctx;
    struct SkillAdjacencyNeighbor neighbors[4];
    struct SkillAdjacencyBonuses bonuses;
    int count = 0;
    int i;

    ctx.depId = (u8)unit->index;
    ctx.charId = UNIT_CHAR_ID(unit);
    ctx.classId = UNIT_CLASS_ID(unit);
    ctx.x = unit->xPos;
    ctx.y = unit->yPos;
    ctx.faction = UNIT_FACTION(unit);
    ctx.isValid = TRUE;

    // Only map allies at the projected position can supply this combat bonus.
    for (i = 0; i < (int)ARRAY_COUNT(offsets); i++)
    {
        const struct Unit * ally = SkillCombatNeighborAt(unit, other,
            ctx.x + offsets[i][0], ctx.y + offsets[i][1]);

        if (!ally || ally == other || UNIT_FACTION(ally) != ctx.faction)
            continue;

        neighbors[count].depId = (u8)ally->index;
        neighbors[count].charId = UNIT_CHAR_ID(ally);
        neighbors[count].classId = UNIT_CLASS_ID(ally);
        neighbors[count].x = ally->xPos;
        neighbors[count].y = ally->yPos;
        neighbors[count].faction = UNIT_FACTION(ally);
        neighbors[count].state = 0;
        neighbors[count].isValid = TRUE;
        count++;
    }

    SkillEvalAdjacencyBonuses(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        &ctx, neighbors, count, &bonuses);
    bu->battleHitRate += (short)bonuses.hit;
}

void ApplySkillVerdantFaith(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_ADJACENCY_HIT))
        return;

    SkillApplyVerdantFaith(actor, &target->unit);
    SkillApplyVerdantFaith(target, &actor->unit);
}

static void SkillApplyPartyAnimal(struct BattleUnit * bu, const struct Unit * other)
{
    const struct Unit * unit = &bu->unit;
    s32 count = 0;
    s32 bonus;
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(sKnightlyEscortOffsets); i++)
        if (SkillCombatNeighborAt(unit, other, unit->xPos + sKnightlyEscortOffsets[i][0],
            unit->yPos + sKnightlyEscortOffsets[i][1]))
            count++;

    bonus = SkillPartyAnimalBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), count);
    bu->battleHitRate += (short)bonus;
    bu->battleAvoidRate += (short)bonus;
}

void ApplySkillPartyAnimal(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_NEARBY_HIT_AVOID))
        return;

    SkillApplyPartyAnimal(actor, &target->unit);
    SkillApplyPartyAnimal(target, &actor->unit);
}

static void SkillApplyRacketOfSolm(struct BattleUnit * bu, const struct Unit * other)
{
    const struct Unit * unit = &bu->unit;
    s32 best = 0;
    int dx;
    int dy;

    if (bu->battleCritRate <= 0)
        return;

    for (dy = -3; dy <= 3; dy++)
    {
        int reach = 3 - (dy < 0 ? -dy : dy);

        for (dx = -reach; dx <= reach; dx++)
        {
            const struct Unit * source;
            s32 penalty;

            if (dx == 0 && dy == 0)
                continue;
            source = SkillCombatNeighborAt(unit, other, unit->xPos + dx, unit->yPos + dy);
            if (!source || SkillGetBehindMeUnitsAllied((u8)unit->index, (u8)source->index))
                continue;

            penalty = SkillRacketOfSolmPenalty(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(source), UNIT_CLASS_ID(source));
            if (penalty > best)
                best = penalty;
        }
    }

    bu->battleCritRate = bu->battleCritRate > best ? bu->battleCritRate - best : 0;
}

void ApplySkillRacketOfSolm(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_FOE_CRIT_AURA))
        return;

    SkillApplyRacketOfSolm(actor, &target->unit);
    SkillApplyRacketOfSolm(target, &actor->unit);
}

static void SkillApplyWillToWin(struct BattleUnit * bu)
{
    // The battle copy already includes the original weapon's HP bonus.
    // A defender outside counter range still has that weapon equipped.
    int weapon = bu->weapon ? bu->weapon : bu->weaponBefore;
    s32 maxHP = SkillEffectiveMaxHp(bu->unit.maxHP,
        GetItemHpBonus(GetUnitEquippedWeapon(&bu->unit)), GetItemHpBonus(weapon));
    s32 bonus = SkillWillToWinBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&bu->unit), UNIT_CLASS_ID(&bu->unit), bu->hpInitial, maxHP);

    bu->battleHitRate += bonus;
    bu->battleAvoidRate += bonus;
}

void ApplySkillWillToWin(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_LOW_HP_HIT_AVOID))
        return;

    SkillApplyWillToWin(actor);
    SkillApplyWillToWin(target);
}

static void SkillApplyAlliedDefense(struct BattleUnit * bu, const struct Unit * foe)
{
    const struct Unit * unit = &bu->unit;
    const struct Unit * ally;
    int x = unit->xPos;
    int y = unit->yPos;

    // Look one tile behind the holder, even against a ranged attacker.
    if (x == foe->xPos)
        y += y < foe->yPos ? -1 : 1;
    else if (y == foe->yPos)
        x += x < foe->xPos ? -1 : 1;
    else
        return;

    ally = SkillCombatNeighborAt(unit, foe, x, y);
    bu->battleDefense += SkillAlliedDefenseBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), ally && UNIT_FACTION(ally) == UNIT_FACTION(unit));
}

void ApplySkillAlliedDefense(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_ALLIED_LINE_DEFENSE))
        return;

    SkillApplyAlliedDefense(actor, &target->unit);
    SkillApplyAlliedDefense(target, &actor->unit);
}

static void SkillApplyTrainedToKill(struct BattleUnit * bu)
{
    // FE8 already looked up terrain for this class at its projected position.
    bu->battleCritRate += SkillTrainedToKillBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&bu->unit), UNIT_CLASS_ID(&bu->unit), bu->terrainAvoid);
}

void ApplySkillTrainedToKill(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_TERRAIN_AVOID_CRIT))
        return;

    SkillApplyTrainedToKill(actor);
    SkillApplyTrainedToKill(target);
}

static int SkillEquippedWeaponRank(const struct BattleUnit * bu)
{
    // SetBattleUnitWeapon keeps the selected weapon here even outside counter range.
    int item = bu->weaponBefore;
    int index = GetItemIndex(item);

    if (index <= ITEM_NONE || index >= ITEM_COUNT || !(bu->weaponAttributes & IA_WEAPON)
        || (bu->weaponAttributes & IA_STAFF) || (!(item >> 8) && !(bu->weaponAttributes & IA_UNBREAKABLE)))
        return 0;

    return GetWeaponLevelFromExp(GetItemRequiredExp(item));
}

void ApplySkillWeaponInsight(struct BattleUnit * actor, struct BattleUnit * target)
{
    int actorRank;
    int targetRank;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT))
        return;

    actorRank = SkillEquippedWeaponRank(actor);
    targetRank = SkillEquippedWeaponRank(target);
    actor->battleCritRate += SkillWeaponInsightBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), actorRank, targetRank);
    target->battleCritRate += SkillWeaponInsightBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&target->unit), UNIT_CLASS_ID(&target->unit), targetRank, actorRank);
}

void ApplySkillRawCritBonus(struct BattleUnit * bu)
{
    ApplySkillRawCritBonusWithOther(bu, NULL);

    // The status screen prepares terrain without an opposing combatant.
    if (SKILL_CATALOG_DEFS_COUNT == 0 || !bu || bu->terrainAvoid <= 0
        || (gBmSt.gameStateBits & (BM_FLAG_PREPSCREEN | BM_FLAG_LINKARENA))
        || !gBmMapUnit || !SkillMapDeploymentValid((u8)bu->unit.index)
        || !SkillValidBattleUnit(bu) || bu->unit.curHP <= 0 || !SkillPositionOnMap(&bu->unit)
        || !SkillCombatantPresent(&bu->unit, TRUE, bu->unit.curHP) || !SkillPairCatalogValid())
        return;

    SkillApplyTrainedToKill(bu);
}

static void SkillApplyShareSpoils(struct BattleUnit * bu, const struct Unit * other)
{
    static const s8 offsets[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const struct Unit * unit = &bu->unit;
    s32 count = 0;
    s32 bonus;
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(offsets); i++)
    {
        const struct Unit * neighbor = SkillCombatNeighborAt(unit, other,
            unit->xPos + offsets[i][0], unit->yPos + offsets[i][1]);

        if (neighbor && SkillGetBehindMeUnitsAllied((u8)unit->index, (u8)neighbor->index))
            count++;
    }

    bonus = SkillShareSpoilsBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit), count);
    if (bonus == 0)
        return;

    bu->battleHitRate += (short)bonus;
    bu->battleAvoidRate += (short)bonus;
    bu->battleCritRate = bu->battleCritRate > bonus ? bu->battleCritRate - bonus : 0;
}

void ApplySkillShareSpoils(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF))
        return;

    SkillApplyShareSpoils(actor, &target->unit);
    SkillApplyShareSpoils(target, &actor->unit);
}

static void SkillApplyStunningSmile(const struct Unit * holder, struct BattleUnit * foe)
{
    s32 penalty = SkillStunningSmilePenalty(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder),
        (UNIT_CATTRIBUTES(&foe->unit) & CA_FEMALE) != 0);

    if (penalty > 0)
        foe->battleAvoidRate = foe->battleAvoidRate > penalty ? foe->battleAvoidRate - penalty : 0;
}

void ApplySkillStunningSmile(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_MALE_FOE_AVOID))
        return;

    SkillApplyStunningSmile(&actor->unit, target);
    SkillApplyStunningSmile(&target->unit, actor);
}

static const struct Unit * SkillMakeAKillingLiveUnit(const struct BattleUnit * bu)
{
    const struct Unit * live;
    u8 id;

    if (!SkillValidBattleUnit(bu) || !SkillPositionOnMap(&bu->unit)
        || gBmMapUnit == NULL || gBmMapUnit[bu->unit.yPos] == NULL)
        return NULL;

    id = (u8)bu->unit.index;
    if (!SkillMapDeploymentValid(id))
        return NULL;

    live = GetUnit((int)id);
    if (!UNIT_IS_VALID(live) || live->pClassData == NULL
        || UNIT_CHAR_ID(live) == 0 || UNIT_CLASS_ID(live) == CLASS_NONE
        || (u8)live->index != id || live->curHP <= 0
        || live->curHP != bu->hpInitial
        || live->pCharacterData != bu->unit.pCharacterData
        || live->pClassData != bu->unit.pClassData
        || live->xPos != bu->unit.xPos || live->yPos != bu->unit.yPos
        || (live->state & (US_UNAVAILABLE | US_RESCUED)))
        return NULL;

    return live;
}

s32 SkillMakeAKillingReward(const struct BattleUnit * actor, const struct BattleUnit * target,
    const struct BattleHit * hit, s8 (*roll)(int))
{
    const struct BattleUnit * killer;
    const struct BattleUnit * victim;
    const struct Unit * killerLive;
    const struct Unit * victimLive;
    s32 bonus;
    s32 luck;

    if (actor == NULL || target == NULL || hit == NULL || roll == NULL
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return 0;
    if (actor == target || (u8)actor->unit.index == (u8)target->unit.index
        || (actor->unit.xPos == target->unit.xPos && actor->unit.yPos == target->unit.yPos))
        return 0;
    if (!(hit->info & BATTLE_HIT_INFO_FINISHES) || (hit->info & BATTLE_HIT_INFO_END)
        || hit->hpChange <= 0
        || (hit->attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_DEVIL | BATTLE_HIT_ATTR_PETRIFY | BATTLE_HIT_ATTR_CHAIN))
        || actor->hpInitial <= 0 || target->hpInitial <= 0)
        return 0;

    // RETALIATION is set for every strike by the defender, including a
    // defender follow-up. The attribute bit is not needed for that case.
    if (hit->info & BATTLE_HIT_INFO_RETALIATION)
    {
        killer = target;
        victim = actor;
    }
    else
    {
        killer = actor;
        victim = target;
    }

    if (killer->unit.curHP <= 0 || victim->unit.curHP != 0
        || UNIT_FACTION(&killer->unit) != FACTION_BLUE
        || UNIT_FACTION(&victim->unit) != FACTION_RED
        || !(killer->weaponAttributes & IA_WEAPON) || (killer->weaponAttributes & IA_STAFF))
        return 0;

    killerLive = SkillMakeAKillingLiveUnit(killer);
    victimLive = SkillMakeAKillingLiveUnit(victim);
    if (killerLive == NULL || victimLive == NULL)
        return 0;

    // Ballista fire is excluded. A normal attack can still kill a mounted defender.
    if (((killer->unit.state | killerLive->state) & US_IN_BALLISTA)
        || (victim == actor && ((victim->unit.state | victimLive->state) & US_IN_BALLISTA)))
        return 0;

    bonus = SkillMakeAKillingBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(killerLive), UNIT_CLASS_ID(killerLive));
    if (bonus <= 0 || !SkillPairCatalogValid())
        return 0;

    luck = killer->unit.lck;
    if (luck <= 0)
        return 0;
    if (luck < 100 && !roll(luck))
        return 0;

    // Catalog bonuses are hundreds of gold; widen before converting.
    return (s32)bonus * SKILL_DEFEAT_GOLD_FACTOR;
}

static s8 SkillPairAttackWeaponEligible(const struct BattleUnit * bu)
{
    int item;

    if (!bu->canCounter || bu->weapon == 0 || bu->battleAttack == 0xFF
        || !(bu->weaponAttributes & IA_WEAPON) || (bu->weaponAttributes & IA_STAFF))
        return FALSE;

    item = bu->weapon;
    if (GetItemIndex(item) == ITEM_MONSTER_STONE
        || GetItemWeaponEffect(item) == WPN_EFFECT_HPHALVE)
        return FALSE;
    return TRUE;
}

// The suspend format preserves all 32 state bits. One marker is sufficient
// because the penalty is fixed and repeated attacks only refresh the effect.
int SkillAdjustedMovement(int movement, u32 state)
{
    s32 i;

    if (!(state & US_HOBBLED))
        return movement;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY)
            return movement > SKILL_HOBBLE_PENALTY ? movement - SKILL_HOBBLE_PENALTY : 0;

    return movement;
}

void SkillExpireHobble(struct Unit * unit)
{
    if (unit)
        unit->state &= ~US_HOBBLED;
}

void SkillApplyHobble(const struct BattleUnit * actor, struct BattleUnit * target,
    const struct BattleHit * hits, s32 count)
{
    s32 i;
    int item;

    // BattleGenerateMapReal supplies completed, unscripted combat only.
    // Use weaponBefore so the last use of a knife still qualifies.
    if (!actor || !target || !hits || count <= 0 || count >= BATTLE_HIT_MAX
        || (actor->weaponAttributes & (IA_WEAPON | IA_KNIFE | IA_MAGIC | IA_STAFF)) != (IA_WEAPON | IA_KNIFE)
        || (!(actor->weaponBefore >> 8) && !(actor->weaponAttributes & IA_UNBREAKABLE)))
        return;

    item = GetItemIndex(actor->weaponBefore);
    if (item <= ITEM_NONE || item >= ITEM_COUNT || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || actor->hpInitial <= 0 || target->hpInitial <= 0 || target->unit.curHP <= 0
        || !SkillMapDeploymentValid((u8)actor->unit.index) || !SkillMapDeploymentValid((u8)target->unit.index)
        || SkillGetBehindMeUnitsAllied(actor->unit.index, target->unit.index)
        || !gBmMapUnit || !SkillPositionOnMap(&actor->unit) || !SkillPositionOnMap(&target->unit)
        || !SkillCombatantPresent(&actor->unit, TRUE, actor->hpInitial)
        || !SkillCombatantPresent(&target->unit, FALSE, target->hpInitial)
        || !SkillPairCatalogValid()
        || !SkillHobblePenalty(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
            UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit)))
        return;

    // An attempt counts even on a miss. A helper alone cannot inflict it.
    for (i = 0; i < count; i++)
    {
        if (hits[i].info & BATTLE_HIT_INFO_END)
            break;
        if (!(hits[i].attributes & BATTLE_HIT_ATTR_CHAIN) && !(hits[i].info & BATTLE_HIT_INFO_RETALIATION))
        {
            target->unit.state |= US_HOBBLED;
            return;
        }
    }
}

s8 SkillEngageMeterEnabled(void)
{
    return SKILL_CATALOG_ENGAGE_METER && SkillPairCatalogValid();
}

static int EngageCapacityForClass(const struct Unit * unit)
{
    return SkillDivineSpiritCapacity(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit));
}

int SkillEngageCapacity(const struct Unit * unit)
{
    if (!SkillEngageMeterEnabled() || !unit || UNIT_FACTION(unit) != FACTION_BLUE
        || !SkillMapDeploymentValid((u8)unit->index) || GetUnit((u8)unit->index) != unit
        || !SkillValidMapUnit(unit) || unit->curHP <= 0 || !SkillPositionOnMap(unit)
        || UNIT_CLASS_ID(unit) == CLASS_PHANTOM || (unit->state & US_IN_BALLISTA)
        || ((unit->state & US_HIDDEN) && !SkillGetBehindMeSelectedUnit(unit, (u8)unit->index))
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return 0;

    return EngageCapacityForClass(unit);
}

int SkillEngageCharge(const struct Unit * unit)
{
    int capacity = SkillEngageCapacity(unit);

    return capacity ? EngageMeterCharge((u8)unit->index, capacity) : 0;
}

int SkillEngageTurns(const struct Unit * unit)
{
    return SkillEngageCapacity(unit) ? EngageMeterTurns((u8)unit->index) : 0;
}

s8 SkillTryEngage(struct Unit * unit)
{
    int capacity = SkillEngageCapacity(unit);

    if (!capacity || unit != gActiveUnit || gActiveUnitId != (u8)unit->index
        || gPlaySt.faction != FACTION_BLUE || (unit->state & (US_UNSELECTABLE | US_CANTOING)))
        return FALSE;

    return EngageMeterSpend((u8)unit->index, capacity);
}

void SkillEngageStartPlayerPhase(void)
{
    int id;

    if (!SkillEngageMeterEnabled() || gPlaySt.faction != FACTION_BLUE
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return;

    // Continue counting turns if the unit was rescued while engaged.
    for (id = 1; id <= ENGAGE_METER_BLUE_MAX; id++)
    {
        const struct Unit * unit;

        if (!EngageMeterTurns(id))
            continue;

        unit = GetUnit(id);
        if (UNIT_IS_VALID(unit) && unit->pClassData && unit->index == id
            && unit->curHP > 0 && !(unit->state & US_UNAVAILABLE))
            EngageMeterTick(id, EngageCapacityForClass(unit));
        else
            EngageMeterForget(id);
    }
}

void SkillEngageAfterCombat(const struct BattleUnit * actor, const struct BattleUnit * target)
{
    const struct BattleUnit * blue;
    const struct Unit * live;
    int capacity;

    if (!SKILL_CATALOG_ENGAGE_METER || !SkillValidBattleUnit(actor) || !SkillValidBattleUnit(target)
        || !SkillMapDeploymentValid((u8)actor->unit.index) || !SkillMapDeploymentValid((u8)target->unit.index)
        || SkillGetBehindMeUnitsAllied(actor->unit.index, target->unit.index)
        || !gBmMapUnit || !SkillPositionOnMap(&actor->unit) || !SkillPositionOnMap(&target->unit)
        || !SkillCombatantPresent(&actor->unit, TRUE, actor->hpInitial)
        || !SkillCombatantPresent(&target->unit, FALSE, target->hpInitial))
        return;

    blue = UNIT_FACTION(&actor->unit) == FACTION_BLUE ? actor : target;
    if (blue->unit.curHP <= 0 || UNIT_FACTION(&blue->unit) != FACTION_BLUE)
        return;

    live = GetUnit((u8)blue->unit.index);
    capacity = SkillEngageCapacity(live);
    if (capacity)
        EngageMeterAdvance((u8)live->index, capacity);
}

s8 SkillUnitHasConvoy(const struct Unit * unit)
{
    // A selected unit may be hidden while its menu is open after moving.
    if (SKILL_CATALOG_DEFS_COUNT == 0 || !unit || unit != gActiveUnit
        || gActiveUnitId != (u8)unit->index || gPlaySt.faction != FACTION_BLUE
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || UNIT_FACTION(unit) != FACTION_BLUE || !SkillMapDeploymentValid((u8)unit->index)
        || GetUnit((u8)unit->index) != unit || !SkillValidMapUnit(unit)
        || unit->curHP <= 0 || (unit->state & US_UNSELECTABLE)
        || UNIT_CLASS_ID(unit) == CLASS_PHANTOM || !SkillPositionOnMap(unit)
        || !SkillPairCatalogValid())
        return FALSE;

    return SkillHasConvoy(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(unit), UNIT_CLASS_ID(unit));
}

s32 SkillUnitBraveAssistBonus(struct Unit * helper)
{
    // The chain planner has already checked Backup, reach and availability.
    if (SKILL_CATALOG_DEFS_COUNT == 0 || !helper || !SkillMapDeploymentValid((u8)helper->index)
        || GetUnit((u8)helper->index) != helper || !SkillValidMapUnit(helper)
        || !SkillPairCatalogValid())
        return 0;

    return SkillBraveAssistBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(helper), UNIT_CLASS_ID(helper), helper->curHP, GetUnitMaxHp(helper));
}

s32 SkillCollectClearTheWayHolders(const struct Unit * mover, u8 * ids, s32 capacity)
{
    int first, id;
    s32 slots, i, count = 0;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_ALLY_MOVEMENT_COST)
            break;
    if (i == SKILL_CATALOG_DEFS_COUNT || !ids || !mover || !gBmMapUnit
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillMapDeploymentValid((u8)mover->index) || GetUnit((u8)mover->index) != mover
        || !SkillValidMapUnit(mover) || mover->curHP <= 0 || !SkillPositionOnMap(mover)
        || ((mover->state & US_HIDDEN) && !SkillGetBehindMeSelectedUnit(mover, (u8)mover->index))
        || !SkillRosterFactionSlots(UNIT_FACTION(mover), &first, &slots) || !SkillPairCatalogValid())
        return 0;

    for (id = first; id < first + slots; id++)
    {
        const struct Unit * holder = GetUnit(id);

        if (holder == mover || !SkillAllyOnMap(holder, id))
            continue;

        for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        {
            if (sSkillDefs[i].effectKind != SKILL_EFFECT_ALLY_MOVEMENT_COST
                || !SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                    UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder), sSkillDefs[i].skillId))
                continue;

            if (count >= capacity)
                return 0;
            ids[count++] = id;
            break;
        }
    }
    return count;
}

s32 SkillMovementCostAt(const struct Unit * mover, int x, int y, s32 baseCost)
{
    u8 ids[SKILL_ROSTER_MAX_SLOTS];
    s32 count, i;

    if (baseCost <= 1 || baseCost > 127 || x < 0 || x >= gBmMapSize.x || y < 0 || y >= gBmMapSize.y)
        return baseCost;

    count = SkillCollectClearTheWayHolders(mover, ids, SKILL_ROSTER_MAX_SLOTS);
    for (i = 0; i < count; i++)
    {
        const struct Unit * holder = GetUnit(ids[i]);
        s32 dx = x - holder->xPos;
        s32 dy = y - holder->yPos;
        s32 distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);

        if (distance <= 1)
            return SkillClearTheWayCost(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                sSkillDefs, SKILL_CATALOG_DEFS_COUNT, UNIT_CHAR_ID(holder), UNIT_CLASS_ID(holder),
                distance, baseCost);
    }
    return baseCost;
}

void ApplySkillMovedToTears(struct BattleUnit * actor, s32 helperCount)
{
    const struct Unit * live;
    u8 id;
    s32 bonus;

    if (actor == NULL || helperCount < 1 || helperCount > 5
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillPairCatalogValid() || !SkillValidMapUnit(&actor->unit)
        || actor->unit.curHP <= 0 || (actor->unit.state & US_IN_BALLISTA)
        || !SkillPositionOnMap(&actor->unit) || gBmMapUnit == NULL
        || gBmMapUnit[actor->unit.yPos] == NULL
        || !SkillMapDeploymentValid((u8)actor->unit.index)
        || !SkillPairAttackWeaponEligible(actor))
        return;

    id = (u8)actor->unit.index;
    live = GetUnit((int)id);
    if (!SkillValidMapUnit(live) || live->index != actor->unit.index
        || live->pCharacterData != actor->unit.pCharacterData
        || live->pClassData != actor->unit.pClassData
        || live->curHP != actor->unit.curHP
        || (live->state & US_IN_BALLISTA))
        return;

    bonus = SkillMovedToTearsBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        UNIT_CHAR_ID(&actor->unit), UNIT_CLASS_ID(&actor->unit), helperCount);
    if (bonus > 0)
        actor->battleAttack += (short)bonus;
}

static void SkillApplyPairEffects(struct BattleUnit * bu, const struct Unit * foe,
    s8 includeAttacks)
{
    struct SkillAllyPosition allies[SKILL_ROSTER_MAX_SLOTS];
    const struct Unit * owner = &bu->unit;
    s32 count = -1;
    s32 bestDefense = 0;
    s32 bestAttack = 0;
    s32 i;

    for (i = 0; i < SKILL_CATALOG_PAIR_GUARD_COUNT; i++)
    {
        const struct SkillPairGuardEffect * guard = &sSkillPairGuardEffects[i];

        if (!SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
            UNIT_CHAR_ID(owner), UNIT_CLASS_ID(owner), guard->skillId))
            continue;
        if (count < 0)
            count = SkillCollectPairAllies(owner, foe, allies);
        if (guard->reduction > bestDefense && SkillHasFemaleAllyPair(
            (u8)owner->index, owner->xPos, owner->yPos, guard->range, allies, count))
            bestDefense = guard->reduction;
    }

    if (includeAttacks && SKILL_CATALOG_PAIR_ATTACK_COUNT > 0 && SkillPairAttackWeaponEligible(bu))
    {
        for (i = 0; i < SKILL_CATALOG_PAIR_ATTACK_COUNT; i++)
        {
            const struct SkillPairAttackEffect * attack = &sSkillPairAttackEffects[i];

            if (!SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
                UNIT_CHAR_ID(owner), UNIT_CLASS_ID(owner), attack->skillId))
                continue;
            if (count < 0)
                count = SkillCollectPairAllies(owner, foe, allies);
            if (attack->attackBonus > bestAttack && SkillHasMixedAllyPair(
                (u8)owner->index, owner->xPos, owner->yPos, attack->range, allies, count))
                bestAttack = attack->attackBonus;
        }
    }

    bu->battleDefense += (short)bestDefense;
    bu->battleAttack += (short)bestAttack;
}

void ApplySkillPairCombatEffects(struct BattleUnit * actor, struct BattleUnit * target)
{
    if ((SKILL_CATALOG_PAIR_GUARD_COUNT == 0 && SKILL_CATALOG_PAIR_ATTACK_COUNT == 0)
        || !SkillPairCombatantsValid(actor, target) || !SkillPairCatalogValid())
        return;

    SkillApplyPairEffects(actor, &target->unit, TRUE);
    SkillApplyPairEffects(target, &actor->unit, TRUE);
}

void ApplySkillPairGuards(struct BattleUnit * actor, struct BattleUnit * target)
{
    if (SKILL_CATALOG_PAIR_GUARD_COUNT == 0
        || !SkillPairCombatantsValid(actor, target) || !SkillPairCatalogValid())
        return;

    SkillApplyPairEffects(actor, &target->unit, FALSE);
    SkillApplyPairEffects(target, &actor->unit, FALSE);
}

struct SkillRosterFillContext
{
    int firstId;
    u8 faction;
};

static void SkillRosterFillFromLiveUnits(s32 index, struct SkillRosterUnit * snap, void * context)
{
    struct Unit * unit = GetUnit(((struct SkillRosterFillContext *)context)->firstId + index);

    snap->depId = (u16)(((struct SkillRosterFillContext *)context)->firstId + index);
    snap->isValid = UNIT_IS_VALID(unit);

    if (!snap->isValid)
    {
        snap->charId = 0;
        snap->classId = 0;
        snap->x = 0;
        snap->y = 0;
        snap->currentHp = 0;
        snap->effectiveMaxHp = 0;
        snap->faction = ((struct SkillRosterFillContext *)context)->faction;
        snap->state = SKILL_ROSTER_STATE_UNAVAILABLE;
        return;
    }

    snap->charId = UNIT_CHAR_ID(unit);
    snap->classId = (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE;
    snap->x = unit->xPos;
    snap->y = unit->yPos;
    snap->currentHp = unit->curHP;
    snap->effectiveMaxHp = (s16)GetUnitMaxHp(unit);
    snap->faction = (u8)UNIT_FACTION(unit);

    snap->state = SKILL_ROSTER_STATE_NONE;
    if (unit->state & US_DEAD)
        snap->state |= SKILL_ROSTER_STATE_DEAD;
    if (unit->state & US_NOT_DEPLOYED)
        snap->state |= SKILL_ROSTER_STATE_NOT_DEPLOYED;
    if (unit->state & US_RESCUED)
        snap->state |= SKILL_ROSTER_STATE_RESCUED;
    if (unit->state & US_BIT16)
        snap->state |= SKILL_ROSTER_STATE_UNAVAILABLE;
}

enum SkillRosterResult SkillRosterBuildForFaction(int faction, u16 skillId, struct SkillTargetCandidate * outRoster, s32 rosterCapacity, s32 * outRosterCount, u16 * outOwners, s32 ownerCapacity, s32 * outOwnerCount)
{
    struct SkillRosterFillContext context;
    s32 slotCount;

    if (outRosterCount != NULL)
        *outRosterCount = 0;
    if (outOwnerCount != NULL)
        *outOwnerCount = 0;

    if (!SkillRosterFactionSlots(faction, &context.firstId, &slotCount))
        return SKILL_ROSTER_INVALID_ARG;

    context.faction = (u8)faction;

    return SkillBuildRosterFromSource(
        SkillRosterFillFromLiveUnits, &context, slotCount,
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        skillId, (u8)faction,
        outRoster, rosterCapacity, outRosterCount,
        outOwners, ownerCapacity, outOwnerCount);
}

static enum SkillRosterResult SkillPhaseStartRosterBuildLive(void * context, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    (void)context;
    return SkillRosterBuildForFaction((int)activeFaction, skillId, roster, rosterCapacity, outRosterCount, owners, ownerCapacity, outOwnerCount);
}

static struct Unit * SkillPhaseStartLiveUnit(u16 depId)
{
    if (!SkillDeployIdIsLive(depId))
        return NULL;

    return GetUnit((int)depId);
}

static void SkillPhaseStartProbeLive(u16 depId, struct SkillPhaseStartUnit * out, void * context)
{
    struct Unit * unit;
    (void)context;

    out->isValid = 0;
    out->faction = 0;
    out->state = SKILL_ROSTER_STATE_UNAVAILABLE;
    out->currentHp = 0;
    out->effectiveMaxHp = 0;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit))
        return;

    out->isValid = 1;
    out->faction = (u8)UNIT_FACTION(unit);
    out->currentHp = unit->curHP;
    out->effectiveMaxHp = (s16)GetUnitMaxHp(unit);
    out->state = SKILL_ROSTER_STATE_NONE;
    if (unit->state & US_DEAD)
        out->state |= SKILL_ROSTER_STATE_DEAD;
    if (unit->state & US_NOT_DEPLOYED)
        out->state |= SKILL_ROSTER_STATE_NOT_DEPLOYED;
    if (unit->state & US_RESCUED)
        out->state |= SKILL_ROSTER_STATE_RESCUED;
    if (unit->state & US_BIT16)
        out->state |= SKILL_ROSTER_STATE_UNAVAILABLE;
}

static s8 SkillPhaseStartApplyCheckLive(u16 depId, s16 delta, void * context)
{
    struct Unit * unit;
    u8 activeFaction = *(u8 *)context;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit))
        return 0;

    return SkillPhaseStartHealAllowed(
        delta,
        UNIT_IS_VALID(unit),
        (u8)UNIT_FACTION(unit),
        (s8)((unit->state & (US_DEAD | US_NOT_DEPLOYED | US_RESCUED | US_BIT16)) != 0),
        unit->curHP,
        (s16)GetUnitMaxHp(unit),
        activeFaction);
}

struct SkillPhaseStartCommitContext
{
    struct SkillPhaseDisplayQueue * queue;
};

static void SkillPhaseStartCommitHpLive(u16 depId, s16 delta, void * context)
{
    struct Unit * unit;
    struct SkillPhaseStartCommitContext * commitContext = (struct SkillPhaseStartCommitContext *)context;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit) || delta <= 0)
        return;

    AddUnitHp(unit, (int)delta);

    if (commitContext != NULL && commitContext->queue != NULL && delta <= 255)
        (void)SkillPhaseDisplayRecord(commitContext->queue, depId, delta);
}

s8 StartPhaseSkillHealDisplay(ProcPtr proc)
{
    struct SkillTargetCandidate * roster;
    u16 * owners;
    struct SkillPhaseOffer * scratch;
    struct SkillPhaseChange * changes;
    struct SkillPhaseChange * plan;
    struct SkillPhaseDisplayQueue displayQueue;
    struct SkillPhaseStartCommitContext commitContext;
    ProcPtr displayProc;
    enum SkillPhaseStartResult result;
    u8 activeFaction;

    if (SKILL_CATALOG_PHASE_COUNT <= 0)
        return TRUE;

    roster = (struct SkillTargetCandidate *)gGenericBuffer;
    owners = (u16 *)(roster + 62);
    scratch = (struct SkillPhaseOffer *)(owners + 62);
    changes = (struct SkillPhaseChange *)(scratch + 62);
    plan = (struct SkillPhaseChange *)(changes + 62);
    activeFaction = (u8)gPlaySt.faction;

    if (!SkillPhaseDisplayInit(&displayQueue, activeFaction))
        return TRUE;

    commitContext.queue = &displayQueue;

    result = SkillRunPhaseHealingWithPairAttacks(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT,
        sSkillPairGuardEffects, SKILL_CATALOG_PAIR_GUARD_COUNT,
        sSkillPairAttackEffects, SKILL_CATALOG_PAIR_ATTACK_COUNT,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT,
        activeFaction,
        SkillPhaseStartRosterBuildLive, NULL,
        SkillPhaseStartProbeLive, NULL,
        SkillPhaseStartApplyCheckLive, &activeFaction,
        SkillPhaseStartCommitHpLive, &commitContext,
        roster, 62, owners, 62, scratch, 62, changes, 62, plan, 62);

    if (result != SKILL_PHASE_START_OK)
        return TRUE;
    if (SkillPhaseDisplayCount(&displayQueue) <= 0)
        return TRUE;

    displayProc = Proc_StartBlocking(gProcScr_SkillPhaseHealDisplay, proc);
    if (displayProc == NULL)
        return TRUE;

    SkillPhaseHealDisplay_Fill(displayProc, &displayQueue);

    return FALSE;
}

s8 SkillBreakEnabled(void)
{
    s32 i;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        if (sSkillDefs[i].effectKind == SKILL_EFFECT_MERCILESS
            || sSkillDefs[i].effectKind == SKILL_EFFECT_REFORGE)
            return SkillPairCatalogValid();

    return FALSE;
}

static s8 SkillInflictBreak(const struct BattleUnit * actor, struct BattleUnit * target)
{
    if (!SkillPairCombatantsValid(actor, target)
        || !SkillMapDeploymentValid((u8)actor->unit.index) || !SkillMapDeploymentValid((u8)target->unit.index)
        || SkillGetBehindMeUnitsAllied((u8)actor->unit.index, (u8)target->unit.index)
        || !SkillCombatantPresent(&actor->unit, TRUE, actor->hpInitial)
        || !SkillCombatantPresent(&target->unit, FALSE, target->hpInitial)
        || (target->unit.state & US_BROKEN) || (UNIT_CATTRIBUTES(&target->unit) & CA_BOSS))
        return FALSE;

    switch (UNIT_CLASS_ID(&target->unit))
    {
    case CLASS_ARMOR_KNIGHT:
    case CLASS_ARMOR_KNIGHT_F:
    case CLASS_GENERAL:
    case CLASS_GENERAL_F:
        return FALSE;
    }

    target->unit.state |= US_BROKEN;
    return TRUE;
}

s8 SkillTryBreak(const struct BattleUnit * actor, struct BattleUnit * target, int damage, int advantage)
{
    return damage > 0 && advantage > 0 && SkillInflictBreak(actor, target);
}

void ApplySkillMerciless(struct BattleUnit * actor, const struct BattleUnit * target)
{
    int damage, bonus;

    if (!target || !(target->unit.state & US_BROKEN)
        || !SkillClassCombatReady(actor, target, SKILL_EFFECT_MERCILESS)
        || !SkillPairAttackWeaponEligible(actor))
        return;

    damage = actor->battleAttack - target->battleDefense;
    if (damage <= 0 || damage >= BATTLE_MAX_DAMAGE)
        return;

    bonus = damage * SkillUnitClassBonus(&actor->unit, SKILL_EFFECT_MERCILESS) / 100;
    if (bonus > BATTLE_MAX_DAMAGE - damage)
        bonus = BATTLE_MAX_DAMAGE - damage;
    actor->battleAttack += bonus;
}

void SkillApplyReforge(struct BattleUnit * target, int finalX, int finalY)
{
    static const s8 offsets[][2] = { { 0, -1 }, { -1, 0 }, { 1, 0 }, { 0, 1 } };
    struct Unit * helper = NULL;
    int i;

    if (!target || !(target->unit.state & US_BROKEN) || target->unit.curHP <= 0
        || !SkillValidMapUnit(&target->unit) || !SkillPositionOnMap(&target->unit)
        || finalX < 0 || finalY < 0 || finalX >= gBmMapSize.x || finalY >= gBmMapSize.y
        || !SkillMapDeploymentValid((u8)target->unit.index) || !gBmMapUnit
        || !SkillCombatantPresent(&target->unit, FALSE, target->hpInitial))
        return;

    // A single helper pays the cost. Resolve ties by deployment order.
    for (i = 0; i < (int)ARRAY_COUNT(offsets); i++)
    {
        int x = finalX + offsets[i][0];
        int y = finalY + offsets[i][1];
        int id;
        struct Unit * ally;

        if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y || !gBmMapUnit[y])
            continue;

        id = gBmMapUnit[y][x];
        if (id == (u8)target->unit.index || !SkillMapDeploymentValid(id) || (helper && id >= (u8)helper->index)
            || !SkillGetBehindMeUnitsAllied(id, (u8)target->unit.index))
            continue;

        ally = GetUnit(id);
        if (!SkillValidMapUnit(ally) || (u8)ally->index != id || ally->xPos != x || ally->yPos != y
            || (ally->state & US_HIDDEN) || !SkillUnitClassBonus(ally, SKILL_EFFECT_REFORGE)
            || ally->curHP <= 10)
            continue;

        helper = ally;
    }

    if (helper)
    {
        helper->curHP -= 10;
        target->unit.state &= ~US_BROKEN;
    }
}

// Return the available travel distance, or -1 if no Smash connected.
// Resolve the collision on the battle copy. The live unit moves after animations.
int SkillSmashDistance(struct BattleUnit * actor, struct BattleUnit * target,
    const struct BattleHit * hits, u8 ** terrain)
{
    const s8 * costs;
    int i, dx, dy, distance, limit;

    if (!actor || !(actor->weaponAttributes & IA_SMASH) || !hits || !terrain
        || !SkillPairCombatantsValid(actor, target) || !gBmMapHidden
        || !SkillMapDeploymentValid((u8)actor->unit.index) || !SkillMapDeploymentValid((u8)target->unit.index)
        || SkillGetBehindMeUnitsAllied((u8)actor->unit.index, (u8)target->unit.index)
        || !SkillCombatantPresent(&actor->unit, TRUE, actor->hpInitial)
        || !SkillCombatantPresent(&target->unit, FALSE, target->hpInitial))
        return -1;

    dx = target->unit.xPos - actor->unit.xPos;
    dy = target->unit.yPos - actor->unit.yPos;
    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) != 1)
        return -1;

    for (i = 0; i < BATTLE_HIT_MAX; i++)
    {
        if (hits[i].info & BATTLE_HIT_INFO_END)
            return -1;
        if (!(hits[i].info & BATTLE_HIT_INFO_RETALIATION)
            && !(hits[i].attributes & (BATTLE_HIT_ATTR_MISS | BATTLE_HIT_ATTR_CHAIN | BATTLE_HIT_ATTR_DEVIL)))
            break;
    }

    costs = GetUnitMovementCost(&target->unit);
    if (i == BATTLE_HIT_MAX || !costs)
        return -1;

    limit = SkillUnitClassBonus(&actor->unit, SKILL_EFFECT_SMASH_PLUS);
    if (!limit)
        limit = 1;

    for (distance = 0; distance < limit; distance++)
    {
        int x = target->unit.xPos + dx * (distance + 1);
        int y = target->unit.yPos + dy * (distance + 1);

        if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y
            || !gBmMapUnit[y] || !terrain[y] || !gBmMapHidden[y] || gBmMapUnit[y][x]
            || (gBmMapHidden[y][x] & (HIDDEN_BIT_UNIT | HIDDEN_BIT_TRAP))
            || terrain[y][x] == TERRAIN_NONE || terrain[y][x] >= TERRAIN_COUNT || costs[terrain[y][x]] <= 0)
        {
            SkillInflictBreak(actor, target);
            break;
        }
    }
    return distance;
}

static s8 SkillIsMapMover(const struct Unit * unit)
{
    if (!unit || !SkillMapDeploymentValid((u8)unit->index) || GetUnit((u8)unit->index) != unit
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        || !SkillValidMapUnit(unit) || unit->curHP <= 0 || !SkillPositionOnMap(unit))
        return FALSE;

    // Movement previews and AI may remove the mover from the occupancy map.
    return !(unit->state & US_HIDDEN) || SkillGetBehindMeSelectedUnit(unit, (u8)unit->index);
}

s8 SkillUnitHasPass(const struct Unit * unit)
{
    return SKILL_CATALOG_DEFS_COUNT != 0 && SkillIsMapMover(unit)
        && SkillUnitClassBonus(unit, SKILL_EFFECT_PASS) != 0;
}

static s8 SkillCanStandAt(struct Unit * unit, u8 ** terrain, int x, int y)
{
    const s8 * costs;
    int tile;

    if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y || !terrain || !terrain[y]
        || !gBmMapUnit || !gBmMapUnit[y] || !gBmMapHidden || !gBmMapHidden[y]
        || (gBmMapHidden[y][x] & HIDDEN_BIT_UNIT))
        return FALSE;

    tile = terrain[y][x];
    costs = GetUnitMovementCost(unit);
    return costs && tile > TERRAIN_NONE && tile < TERRAIN_COUNT && costs[tile] > 0;
}

s8 SkillCanUseMoveCommand(struct Unit * actor, u8 kind)
{
    return SKILL_CATALOG_DEFS_COUNT != 0 && SkillIsMapMover(actor)
        && gActiveUnit == actor && (!gActiveUnitId || gActiveUnitId == (u8)actor->index)
        && gPlaySt.faction == FACTION_BLUE && UNIT_FACTION(actor) == FACTION_BLUE
        && !(actor->state & (US_CANTOING | US_UNSELECTABLE | US_IN_BALLISTA))
        && SkillUnitClassBonus(actor, kind) != 0;
}

s8 SkillMoveDestination(struct Unit * actor, struct Unit * target, u8 kind, u8 ** terrain, struct Vec2 * dest)
{
    int dx, dy, x, y;

    if (!dest || !SkillCanUseMoveCommand(actor, kind)
        || !target || !SkillMapDeploymentValid((u8)target->index)
        || GetUnit((u8)target->index) != target || !SkillAllyOnMap(target, (u8)target->index)
        || (target->state & US_BIT9) || gBmMapUnit[target->yPos][target->xPos] != (u8)target->index)
        return FALSE;

    dx = target->xPos - actor->xPos;
    dy = target->yPos - actor->yPos;
    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) != 1)
        return FALSE;

    if (kind == SKILL_EFFECT_SWAP)
    {
        if (UNIT_FACTION(target) != UNIT_FACTION(actor) || (target->state & US_IN_BALLISTA)
            || !SkillCanStandAt(actor, terrain, target->xPos, target->yPos)
            || !SkillCanStandAt(target, terrain, actor->xPos, actor->yPos)
            || (gBmMapUnit[actor->yPos][actor->xPos] && gBmMapUnit[actor->yPos][actor->xPos] != (u8)actor->index))
            return FALSE;

        dest->x = target->xPos;
        dest->y = target->yPos;
        return TRUE;
    }

    if (kind == SKILL_EFFECT_RUN_THROUGH)
    {
        if (UNIT_FACTION(target) != FACTION_RED)
            return FALSE;
    }
    else if (kind != SKILL_EFFECT_PIVOT || UNIT_FACTION(target) != UNIT_FACTION(actor))
        return FALSE;

    x = target->xPos + dx;
    y = target->yPos + dy;
    if (!SkillCanStandAt(actor, terrain, x, y) || gBmMapUnit[y][x])
        return FALSE;

    dest->x = x;
    dest->y = y;
    return TRUE;
}

s8 SkillRunThroughCanFinish(struct Unit * actor, u8 ** terrain, int x, int y)
{
    int dx, dy;

    if (!SkillIsMapMover(actor) || UNIT_FACTION(actor) != FACTION_BLUE
        || !SkillUnitClassBonus(actor, SKILL_EFFECT_RUN_THROUGH)
        || !SkillCanStandAt(actor, terrain, x, y) || gBmMapUnit[y][x])
        return FALSE;

    dx = x - actor->xPos;
    dy = y - actor->yPos;
    return (dx == 0 && (dy == -2 || dy == 2)) || (dy == 0 && (dx == -2 || dx == 2));
}

void ApplySkillNoDistractions(struct BattleUnit * actor, const struct BattleUnit * target)
{
    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_NO_DISTRACTIONS)
        || !actor->weapon || SkillEquippedWeaponStyle(actor) == SKILL_STYLE_NONE
        || (target->canCounter && target->weapon))
        return;

    actor->battleCritRate += SkillUnitClassBonus(&actor->unit, SKILL_EFFECT_NO_DISTRACTIONS);
}

void ApplySkillPincerAttack(struct BattleUnit * actor, const struct BattleUnit * target)
{
    const struct Unit * ally;
    int dx;
    int dy;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_PINCER_ATTACK)
        || (actor->weaponAttributes & IA_SMASH)
        || !actor->weapon || SkillEquippedWeaponStyle(actor) == SKILL_STYLE_NONE
        || GetItemWeaponEffect(actor->weapon) == WPN_EFFECT_HPHALVE
        || !SkillUnitClassBonus(&actor->unit, SKILL_EFFECT_PINCER_ATTACK))
        return;

    // The ally must occupy the neighboring tile beyond the target along
    // the attack line. A diagonal shot has no such cardinal neighbor.
    dx = target->unit.xPos - actor->unit.xPos;
    dy = target->unit.yPos - actor->unit.yPos;
    if (dx && dy)
        return;
    ally = SkillCombatNeighborAt(&actor->unit, &target->unit,
        target->unit.xPos + (dx > 0) - (dx < 0), target->unit.yPos + (dy > 0) - (dy < 0));

    if (ally && UNIT_FACTION(ally) == UNIT_FACTION(&actor->unit))
        actor->weaponAttributes |= BATTLE_WEAPON_PINCER;
}

s32 SkillSandstormAttack(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    const struct BattleHit * hit, s32 attack, s32 defense, s8 (*roll)(int))
{
    s32 percent;
    s32 upgraded;
    int chance;

    if (!roll || attack < 0 || attack > 0x7FFF || defense < 0 || defense > 0x7FFF
        || !SkillPowerStrikeReady(attacker, defender, hit, 0, SKILL_EFFECT_SANDSTORM)
        || SkillEquippedWeaponStyle(attacker) != SKILL_STYLE_PHYSICAL
        || GetItemIndex(attacker->weapon) != GetItemIndex(attacker->weaponBefore)
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE
        || attacker->unit.pow < 0 || attacker->unit.def <= 0)
        return attack;

    percent = SkillUnitClassBonus(&attacker->unit, SKILL_EFFECT_SANDSTORM);
    if (percent <= 0)
        return attack;

    // Keep weapon might, triangle, effectiveness and other attack modifiers.
    // Neither a weaker substitution nor a hit still blocked takes a roll.
    upgraded = attack - attacker->unit.pow + attacker->unit.def * (100 + percent) / 100;
    chance = attacker->unit.skl;
    if (upgraded > attack && upgraded > defense && upgraded <= 0x7FFF
        && roll(chance > 100 ? 100 : chance))
        return upgraded;

    return attack;
}

s32 SkillSolHealing(const struct Unit * unit, s32 damage)
{
    if (damage <= 0 || damage > BATTLE_MAX_DAMAGE)
        return 0;
    return damage * SkillUnitClassBonus(unit, SKILL_EFFECT_SOL) / 100;
}

void SkillResolveSol(struct BattleUnit * attacker, const struct BattleUnit * defender,
    struct BattleHit * hit, s32 damage, s8 (*roll)(int))
{
    s32 heal;
    s32 missing;
    int chance;

    if (!roll || damage <= 0 || damage > BATTLE_MAX_DAMAGE
        || !SkillPowerStrikeReady(attacker, defender, hit, 0, SKILL_EFFECT_SOL)
        || damage > defender->unit.curHP || (hit->attributes & (BATTLE_HIT_ATTR_SOL | BATTLE_HIT_ATTR_HPSTEAL))
        || SkillEquippedWeaponStyle(attacker) == SKILL_STYLE_NONE
        || GetItemIndex(attacker->weapon) != GetItemIndex(attacker->weaponBefore)
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPDRAIN
        || GetItemWeaponEffect(attacker->weapon) == WPN_EFFECT_HPHALVE)
        return;

    missing = attacker->unit.maxHP - attacker->unit.curHP;
    heal = SkillSolHealing(&attacker->unit, damage);
    chance = attacker->unit.skl;
    if (missing > 0 && heal > 0 && roll(chance > 100 ? 100 : chance))
    {
        attacker->unit.curHP += heal > missing ? missing : heal;
        hit->attributes |= BATTLE_HIT_ATTR_SOL;
    }
}

s32 SkillSoulbladeDefense(const struct BattleUnit * attacker, const struct BattleUnit * defender,
    s8 counter, int itemType, s32 base)
{
    if (itemType != ITYPE_SWORD || !SkillCombatRateReady(counter ? defender : attacker,
            counter ? attacker : defender, SKILL_EFFECT_SOULBLADE)
        || !attacker->weapon || (counter && !attacker->canCounter)
        || SkillEquippedWeaponStyle(attacker) == SKILL_STYLE_NONE
        || (attacker->weaponAttributes & (IA_KNIFE | IA_NEGATE_DEFENSE))
        || !SkillUnitClassBonus(&attacker->unit, SKILL_EFFECT_SOULBLADE))
        return base;

    return (defender->unit.def + defender->unit.res) / 2;
}

void ApplySkillSpellHarmony(struct BattleUnit * actor, const struct BattleUnit * target)
{
    static const s8 offsets[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int i;
    int slot;
    int bonus;

    if (!SkillCombatRateReady(actor, target, SKILL_EFFECT_SPELL_HARMONY) || !SkillUsesTome(actor))
        return;

    bonus = SkillUnitClassBonus(&actor->unit, SKILL_EFFECT_SPELL_HARMONY);
    if (bonus <= 0)
        return;

    for (i = 0; i < (int)ARRAY_COUNT(offsets); i++)
    {
        const struct Unit * ally = SkillCombatNeighborAt(&actor->unit, &target->unit,
            actor->unit.xPos + offsets[i][0], actor->unit.yPos + offsets[i][1]);

        if (!ally || ally == &target->unit || UNIT_FACTION(ally) != UNIT_FACTION(&actor->unit))
            continue;

        // Count each adjacent ally carrying a tome once, regardless of slot.
        for (slot = 0; slot < (int)ARRAY_COUNT(ally->items); slot++)
        {
            int item = GetItemIndex(ally->items[slot]);

            if (!(ally->items[slot] >> 8))
                continue;
            if ((item >= ITEM_ANIMA_FIRE && item <= ITEM_ANIMA_EXCALIBUR)
                || (item >= ITEM_LIGHT_LIGHTNING && item <= ITEM_LIGHT_LUCE)
                || (item >= ITEM_DARK_FLUX && item <= ITEM_DARK_GLEIPNIR)
                || item == ITEM_ANIMA_AIRCALIBUR || item == ITEM_LIGHT_IVALDI || item == ITEM_DARK_NAGLFAR)
            {
                actor->battleAttack += bonus;
                break;
            }
        }
    }
}

static s8 SkillValidSupportUnit(struct Unit * unit)
{
    return unit && unit->curHP > 0
        && !(gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN))
        && SkillMapDeploymentValid((u8)unit->index) && SkillValidMapUnit(unit)
        && GetUnit((u8)unit->index) == unit && SkillPositionOnMap(unit) && gBmMapUnit
        && SkillCombatantPresent(unit, TRUE, unit->curHP);
}

s8 SkillCanSelfHeal(struct Unit * unit, u16 item)
{
    int id = GetItemIndex(item);

    if (id != ITEM_STAFF_HEAL && id != ITEM_STAFF_MEND && id != ITEM_STAFF_RECOVER
        && id != ITEM_STAFF_PHYSIC && id != ITEM_STAFF_FORTIFY && id != ITEM_STAFF_LATONA)
        return FALSE;

    return SkillUnitClassBonus(unit, SKILL_EFFECT_SELF_HEALING)
        && SkillValidSupportUnit(unit) && unit->curHP < GetUnitMaxHp(unit);
}

void SkillApplySpecialDance(struct Unit * user, struct Unit * target)
{
    s32 dx;
    s32 dy;

    if (!SkillUnitClassBonus(user, SKILL_EFFECT_SPECIAL_DANCE) || !SkillValidSupportUnit(user)
        || !(UNIT_CATTRIBUTES(user) & CA_DANCE) || !target || !(target->state & US_UNSELECTABLE)
        || UNIT_FACTION(user) != UNIT_FACTION(target) || !SkillMapDeploymentValid((u8)target->index)
        || GetUnit((u8)target->index) != target || !SkillAllyOnMap(target, (u8)target->index))
        return;

    dx = user->xPos - target->xPos;
    dy = user->yPos - target->yPos;
    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) == 1)
        target->aiFlags |= UNIT_SPECIAL_DANCE;
}

s32 SkillSpecialDanceBonus(const struct Unit * unit)
{
    if (!unit || !(unit->aiFlags & UNIT_SPECIAL_DANCE) || unit->curHP <= 0
        || (unit->state & US_UNAVAILABLE)
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return 0;

    return SKILL_SPECIAL_DANCE_BONUS;
}

s8 SkillWorldTreeSavesUse(const struct BattleUnit * caster, s8 (*roll)(int))
{
    struct Unit * live;
    int slot;
    int chance;

    if (!caster || !roll || !caster->canCounter || !(caster->weaponAttributes & IA_STAFF)
        || (caster->weaponAttributes & IA_UNBREAKABLE) || !(caster->weapon >> 8)
        || caster->weaponBefore != caster->weapon || caster->unit.skl <= 0
        || !SkillUnitClassBonus(&caster->unit, SKILL_EFFECT_WORLD_TREE)
        || !SkillMapDeploymentValid((u8)caster->unit.index))
        return FALSE;

    live = GetUnit((u8)caster->unit.index);
    slot = caster->weaponSlotIndex;

    if (!SkillValidSupportUnit(live) || live->index != caster->unit.index
        || live->pCharacterData != caster->unit.pCharacterData || live->pClassData != caster->unit.pClassData
        || live->xPos != caster->unit.xPos || live->yPos != caster->unit.yPos
        || slot >= (int)ARRAY_COUNT(live->items) || live->items[slot] != caster->weapon
        || caster->unit.items[slot] != caster->weapon)
        return FALSE;

    chance = caster->unit.skl;
    return roll(chance > 100 ? 100 : chance);
}
