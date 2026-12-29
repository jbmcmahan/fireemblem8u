#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_phase.h"
#include "engine_mechanics/skill_phase_display.h"
#include "engine_mechanics/skill_phase_start.h"
#include "engine_mechanics/skill_roster.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog_curious_dance.h"

#define FACTION_BLUE_TEST 0x00

void setUp(void) {}
void tearDown(void) {}

static struct SkillRosterUnit sUnits[64];
static s32 sUnitCount;
static s32 sBuildCalls;
static s32 sProbeCalls;
static s32 sCheckCalls;
static s32 sCommitCalls;
static u16 sCommitLogId[8];
static s16 sCommitLogDelta[8];
static struct SkillPhaseDisplayQueue sDisplayQueue;
static s32 sCommitWithoutQueue;

static struct SkillRosterUnit MakeUnit(u16 depId, u16 charId, u16 classId, s16 x, s16 y, s16 currentHp, s16 effectiveMaxHp)
{
    struct SkillRosterUnit unit;

    unit.depId = depId;
    unit.charId = charId;
    unit.classId = classId;
    unit.x = x;
    unit.y = y;
    unit.currentHp = currentHp;
    unit.effectiveMaxHp = effectiveMaxHp;
    unit.faction = FACTION_BLUE_TEST;
    unit.state = SKILL_ROSTER_STATE_NONE;
    unit.isValid = 1;

    return unit;
}

static void AddUnit(struct SkillRosterUnit unit)
{
    sUnits[sUnitCount++] = unit;
}

static struct SkillRosterUnit * FindUnit(u16 depId)
{
    s32 i;

    for (i = 0; i < sUnitCount; i++)
    {
        if (sUnits[i].depId == depId)
            return &sUnits[i];
    }

    return NULL;
}

static void ResetUnits(void)
{
    s32 i;

    memset(sUnits, 0, sizeof(sUnits));
    memset(sCommitLogId, 0, sizeof(sCommitLogId));
    memset(sCommitLogDelta, 0, sizeof(sCommitLogDelta));
    sUnitCount = 0;
    sBuildCalls = 0;
    sProbeCalls = 0;
    sCheckCalls = 0;
    sCommitCalls = 0;
    sCommitWithoutQueue = 0;

    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayInit(&sDisplayQueue, FACTION_BLUE_TEST));

    for (i = 0; i < 64; i++)
    {
        sUnits[i].state = SKILL_ROSTER_STATE_NONE;
    }
}

static enum SkillRosterResult RosterBuild(void * context, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    (void)context;
    sBuildCalls++;

    return SkillBuildRoster(
        sUnits, sUnitCount,
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        skillId, activeFaction,
        roster, rosterCapacity, outRosterCount,
        owners, ownerCapacity, outOwnerCount);
}

static void ProbeUnit(u16 depId, struct SkillPhaseStartUnit * out, void * context)
{
    struct SkillRosterUnit * unit;

    (void)context;
    sProbeCalls++;

    out->isValid = 0;
    out->faction = 0;
    out->state = SKILL_ROSTER_STATE_UNAVAILABLE;
    out->currentHp = 0;
    out->effectiveMaxHp = 0;

    unit = FindUnit(depId);
    if (unit == NULL)
        return;

    out->isValid = unit->isValid;
    out->faction = unit->faction;
    out->state = unit->state;
    out->currentHp = unit->currentHp;
    out->effectiveMaxHp = unit->effectiveMaxHp;
}

static s8 ApplyCheck(u16 depId, s16 delta, void * context)
{
    struct SkillRosterUnit * unit;
    u8 activeFaction = *(u8 *)context;

    sCheckCalls++;

    unit = FindUnit(depId);
    if (unit == NULL)
        return 0;

    return SkillPhaseStartHealAllowed(
        delta,
        (s8)unit->isValid,
        unit->faction,
        (s8)((unit->state & SKILL_ROSTER_STATE_EXCLUDED) != 0),
        unit->currentHp,
        unit->effectiveMaxHp,
        activeFaction);
}

static void CommitHp(u16 depId, s16 delta, void * context)
{
    struct SkillRosterUnit * unit;

    (void)context;

    if (sCommitCalls < 8)
    {
        sCommitLogId[sCommitCalls] = depId;
        sCommitLogDelta[sCommitCalls] = delta;
    }
    sCommitCalls++;

    unit = FindUnit(depId);
    if (unit == NULL)
        return;

    unit->currentHp = (s16)((s32)unit->currentHp + (s32)delta);

    if (!sCommitWithoutQueue)
        TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayRecord(&sDisplayQueue, depId, delta));
}

static enum SkillPhaseStartResult RunPhaseHealingWith(s32 capacity, s32 changeCapacity, const struct SkillPhaseEffect * effects, s32 effectCount)
{
    struct SkillTargetCandidate roster[64];
    u16 owners[64];
    struct SkillPhaseOffer scratch[64];
    struct SkillPhaseChange changes[64];
    struct SkillPhaseChange plan[64];
    u8 activeFaction = FACTION_BLUE_TEST;

    return SkillRunPhaseHealing(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        effects, effectCount,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT,
        NULL, 0,
        NULL, 0,
        activeFaction,
        RosterBuild, NULL,
        ProbeUnit, NULL,
        ApplyCheck, &activeFaction,
        CommitHp, NULL,
        roster, capacity, owners, capacity, scratch, capacity, changes, changeCapacity, plan, capacity);
}

static enum SkillPhaseStartResult RunPhaseHealing(void)
{
    return RunPhaseHealingWith(8, 8, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT);
}

static void test_curious_dance_catalog_configuration(void)
{
    TEST_ASSERT_EQUAL_INT(2, SKILL_CURIOUS_DANCE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(2, SKILL_CATALOG_GRANTS_COUNT);

    TEST_ASSERT_EQUAL_INT(SKILL_CURIOUS_DANCE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_PHASE_HEAL, sSkillDefs[0].effectKind);

    TEST_ASSERT_EQUAL_INT(SKILL_CURIOUS_DANCE, sSkillPhaseEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(1, sSkillPhaseEffects[0].config.rangeMin);
    TEST_ASSERT_EQUAL_INT(2, sSkillPhaseEffects[0].config.rangeMax);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, sSkillPhaseEffects[0].config.targetPolicy);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_COMBINE_HIGHEST, sSkillPhaseEffects[0].config.combinePolicy);
    TEST_ASSERT_EQUAL_INT(0, sSkillPhaseEffects[0].config.healAmount);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_TARGET_ALL_IN_RANGE, sSkillPhaseEffects[0].config.targetMode);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_HEAL_PERCENT_MAX, sSkillPhaseEffects[0].config.healMode);
    TEST_ASSERT_EQUAL_INT(10, sSkillPhaseEffects[0].config.healPercent);

    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CURIOUS_DANCE, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[1].source);
    TEST_ASSERT_EQUAL_INT(CLASS_CLERIC, sSkillGrants[1].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CURIOUS_DANCE, sSkillGrants[1].skillId);
}

static void test_curious_dance_catalog_validates(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalogWithPhase(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT));
}

static void test_curious_dance_ownership_by_character_and_class(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_CURIOUS_DANCE));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_FRANZ, CLASS_CLERIC, SKILL_CURIOUS_DANCE));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_CURIOUS_DANCE));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_CLERIC, SKILL_CURIOUS_DANCE));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_CURIOUS_DANCE));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, SKILL_CURIOUS_DANCE));
}

static void test_curious_dance_duplicate_character_and_class_ownership(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    s32 rosterCount;
    s32 ownerCount;

    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_CLERIC, SKILL_CURIOUS_DANCE));

    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_CLERIC, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        sUnits, sUnitCount, sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        SKILL_CURIOUS_DANCE, FACTION_BLUE_TEST,
        roster, 4, &rosterCount, owners, 4, &ownerCount));
    TEST_ASSERT_EQUAL_INT(2, rosterCount);
    TEST_ASSERT_EQUAL_INT(1, ownerCount);
    TEST_ASSERT_EQUAL_INT(1, owners[0]);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(2, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);
}

static void test_blood_fury_is_absent(void)
{
    s32 i;

    for (i = 0; i < SKILL_CATALOG_DEFS_COUNT; i++)
        TEST_ASSERT_NOT_EQUAL(1, sSkillDefs[i].skillId);
    for (i = 0; i < SKILL_CATALOG_CRIT_COUNT; i++)
        TEST_ASSERT_NOT_EQUAL(1, sSkillCritEffects[i].skillId);
    for (i = 0; i < SKILL_CATALOG_PHASE_COUNT; i++)
        TEST_ASSERT_NOT_EQUAL(1, sSkillPhaseEffects[i].skillId);
    for (i = 0; i < SKILL_CATALOG_GRANTS_COUNT; i++)
        TEST_ASSERT_NOT_EQUAL(1, sSkillGrants[i].skillId);

    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
}

static void test_phase_healing_heals_eligible_recipient(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(1, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(2, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(1)->currentHp);
}

static void test_phase_healing_caps_at_maximum_hp(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 29, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(1, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(30, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sDisplayQueue));
    {
        u16 depId;
        u8 delta;

        TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
        TEST_ASSERT_EQUAL_UINT16(2, depId);
        TEST_ASSERT_EQUAL_INT(1, delta);
    }
}

static void test_phase_healing_ignores_full_recipient_and_out_of_range_recipient(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 0, 30, 30));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 1, 0, 30, 30));
    AddUnit(MakeUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 6, 0, 10, 20));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(30, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FindUnit(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayCount(&sDisplayQueue));
}

static void test_phase_healing_skips_recipient_with_zero_rounded_heal(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 5, 9));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(5, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayCount(&sDisplayQueue));
}

static void test_phase_healing_heals_each_recipient_once_through_production_commit(void)
{
    u16 depId;
    u8 delta;

    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));
    AddUnit(MakeUnit(3, CHARACTER_NATASHA, CLASS_FIGHTER, 5, 5, 10, 25));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(12, FindUnit(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(30, FindUnit(1)->currentHp);

    TEST_ASSERT_EQUAL_INT(2, SkillPhaseDisplayCount(&sDisplayQueue));

    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(2, depId);
    TEST_ASSERT_EQUAL_INT(3, delta);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayConsume(&sDisplayQueue));
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(3, depId);
    TEST_ASSERT_EQUAL_INT(2, delta);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayConsume(&sDisplayQueue));
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
}

static void test_phase_healing_overlapping_owners_heal_recipient_once(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30));
    AddUnit(MakeUnit(2, CHARACTER_FRANZ, CLASS_CLERIC, 5, 5, 20, 20));
    AddUnit(MakeUnit(3, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sDisplayQueue));
    {
        u16 depId;
        u8 delta;

        TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
        TEST_ASSERT_EQUAL_UINT16(3, depId);
        TEST_ASSERT_EQUAL_INT(3, delta);
    }
}

static void test_phase_healing_heals_all_eligible_allies_in_range(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));
    AddUnit(MakeUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 4, 7, 10, 30));
    AddUnit(MakeUnit(4, CHARACTER_SETH, CLASS_PALADIN, 8, 5, 10, 20));
    AddUnit(MakeUnit(5, CHARACTER_FRANZ, CLASS_PALADIN, 3, 5, 20, 20));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(2, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(13, FindUnit(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FindUnit(4)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FindUnit(5)->currentHp);
}

static void test_phase_healing_reaches_display_queue_once_per_recipient(void)
{
    u16 depId;
    u8 delta;

    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));
    AddUnit(MakeUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 4, 7, 10, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(2, SkillPhaseDisplayCount(&sDisplayQueue));

    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(2, depId);
    TEST_ASSERT_EQUAL_INT(3, delta);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayConsume(&sDisplayQueue));
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(3, depId);
    TEST_ASSERT_EQUAL_INT(3, delta);
}

static void test_phase_healing_preserves_committed_hp_without_display_queue(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));
    sCommitWithoutQueue = 1;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayCount(&sDisplayQueue));
}

static void test_phase_healing_repeats_on_later_phase_starts(void)
{
    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(16, FindUnit(2)->currentHp);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealing());
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(3, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(19, FindUnit(2)->currentHp);
}

static void test_phase_healing_max_capacity_heals_full_roster(void)
{
    static const s16 ringX[12] = { -2, -1, -1, -1, 0, 0, 2, 0, 1, 1, 1, 0 };
    static const s16 ringY[12] = { 0, -1, 0, 1, -2, -1, 0, 1, -1, 0, 1, 2 };
    static const u16 ownerChars[6] = {
        CHARACTER_EIRIKA, CHARACTER_FRANZ, CHARACTER_NATASHA,
        CHARACTER_TANA, CHARACTER_ROSS, CHARACTER_GLEN,
    };
    s32 ownerIndex;
    s32 slot;
    s32 i;

    ResetUnits();

    for (ownerIndex = 0; ownerIndex < 6; ownerIndex++)
    {
        AddUnit(MakeUnit(
            (u16)(ownerIndex + 1), ownerChars[ownerIndex], CLASS_CLERIC,
            (s16)(6 * ownerIndex + 2), 2, 30, 30));
    }

    slot = 0;
    for (ownerIndex = 0; ownerIndex < 5 && slot < 56; ownerIndex++)
    {
        s32 tile;

        for (tile = 0; tile < 12 && slot < 56; tile++)
        {
            AddUnit(MakeUnit(
                (u16)(7 + slot), CHARACTER_SETH, CLASS_PALADIN,
                (s16)(6 * ownerIndex + 2) + ringX[tile], (s16)(2 + ringY[tile]),
                1, 30));
            slot++;
        }
    }

    TEST_ASSERT_EQUAL_INT(62, sUnitCount);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunPhaseHealingWith(62, 62, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT));
    TEST_ASSERT_EQUAL_INT(56, sCommitCalls);

    for (i = 7; i <= 62; i++)
    {
        TEST_ASSERT_EQUAL_INT(4, FindUnit((u16)i)->currentHp);
    }
    for (i = 1; i <= 6; i++)
    {
        TEST_ASSERT_EQUAL_INT(30, FindUnit((u16)i)->currentHp);
    }

    TEST_ASSERT_EQUAL_INT(56, SkillPhaseDisplayCount(&sDisplayQueue));

    {
        u16 expectedDepId;
        u16 actualDepId;
        u8 actualDelta;
        s32 iterations;

        iterations = 0;
        for (expectedDepId = 7; expectedDepId <= 62; expectedDepId++)
        {
            TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sDisplayQueue, &actualDepId, &actualDelta));
            TEST_ASSERT_EQUAL_UINT16(expectedDepId, actualDepId);
            TEST_ASSERT_EQUAL_INT(3, actualDelta);
            TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayConsume(&sDisplayQueue));
            iterations++;
        }

        TEST_ASSERT_EQUAL_INT(56, iterations);
        TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayPeekNext(&sDisplayQueue, &actualDepId, &actualDelta));
    }
}

static void test_phase_healing_failure_leaves_units_and_queue_untouched(void)
{
    struct SkillPhaseEffect effect = sSkillPhaseEffects[0];

    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));

    effect.config.healPercent = 0;
    TEST_ASSERT_EQUAL_INT(
        SKILL_PHASE_START_INVALID_CATALOG,
        RunPhaseHealingWith(8, 8, &effect, 1));
    TEST_ASSERT_EQUAL_INT(0, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(13, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayCount(&sDisplayQueue));

    ResetUnits();
    AddUnit(MakeUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16));
    AddUnit(MakeUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30));
    AddUnit(MakeUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 3, 5, 10, 30));
    AddUnit(MakeUnit(4, CHARACTER_TANA, CLASS_FIGHTER, 5, 5, 10, 30));

    TEST_ASSERT_EQUAL_INT(
        SKILL_PHASE_START_RESOLUTION_FAILED,
        RunPhaseHealingWith(4, 2, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(16, FindUnit(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(13, FindUnit(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FindUnit(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FindUnit(4)->currentHp);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayCount(&sDisplayQueue));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_curious_dance_catalog_configuration);
    RUN_TEST(test_curious_dance_catalog_validates);
    RUN_TEST(test_curious_dance_ownership_by_character_and_class);
    RUN_TEST(test_curious_dance_duplicate_character_and_class_ownership);
    RUN_TEST(test_blood_fury_is_absent);
    RUN_TEST(test_phase_healing_heals_eligible_recipient);
    RUN_TEST(test_phase_healing_caps_at_maximum_hp);
    RUN_TEST(test_phase_healing_ignores_full_recipient_and_out_of_range_recipient);
    RUN_TEST(test_phase_healing_skips_recipient_with_zero_rounded_heal);
    RUN_TEST(test_phase_healing_heals_each_recipient_once_through_production_commit);
    RUN_TEST(test_phase_healing_overlapping_owners_heal_recipient_once);
    RUN_TEST(test_phase_healing_heals_all_eligible_allies_in_range);
    RUN_TEST(test_phase_healing_reaches_display_queue_once_per_recipient);
    RUN_TEST(test_phase_healing_preserves_committed_hp_without_display_queue);
    RUN_TEST(test_phase_healing_repeats_on_later_phase_starts);
    RUN_TEST(test_phase_healing_max_capacity_heals_full_roster);
    RUN_TEST(test_phase_healing_failure_leaves_units_and_queue_untouched);
    return UNITY_END();
}