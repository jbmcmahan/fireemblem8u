#include "unity.h"
#include <string.h>

#include "prelude.h"
#include "bmskills.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_phase_start.h"
#include "engine_mechanics/skill_roster.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "fixtures/skill_grants_catalog_phase_heal.h"

struct FakeLive
{
    u16 depId;
    u8 faction;
    u8 state;
    s16 x;
    s16 y;
    s16 currentHp;
    s16 effectiveMaxHp;
};

static struct FakeLive sLive[8];
static s32 sLiveCount;
static s32 sBuildCalls;
static s32 sProbeCalls;
static s32 sCheckCalls;
static s32 sCommitCalls;
static s32 sFailRosterBuildOnCall;
static s32 sFailApplyCheckOnCall;
static u16 sOwnersTwo[4];
static s32 sOwnersTwoCount;
static u16 sOwnersThree[4];
static s32 sOwnersThreeCount;
static u16 sProbeOverrideId;
static u8 sProbeOverrideFaction;
static u8 sProbeOverrideState;
static s16 sProbeOverrideCurrent;
static s16 sProbeOverrideMax;
static u16 sCommitLogId[8];
static s16 sCommitLogDelta[8];

static struct FakeLive * FakeFind(u16 depId)
{
    s32 i;

    for (i = 0; i < sLiveCount; i++)
    {
        if (sLive[i].depId == depId)
            return &sLive[i];
    }

    return NULL;
}

static void FakeAdd(u16 depId, u8 faction, s16 x, s16 y, s16 currentHp, s16 effectiveMaxHp)
{
    struct FakeLive * live = &sLive[sLiveCount++];

    live->depId = depId;
    live->faction = faction;
    live->state = SKILL_ROSTER_STATE_NONE;
    live->x = x;
    live->y = y;
    live->currentHp = currentHp;
    live->effectiveMaxHp = effectiveMaxHp;
}

static void FakeReset(void)
{
    s32 i;

    memset(sLive, 0, sizeof(sLive));
    memset(sCommitLogId, 0, sizeof(sCommitLogId));
    memset(sCommitLogDelta, 0, sizeof(sCommitLogDelta));
    sLiveCount = 0;
    sBuildCalls = 0;
    sProbeCalls = 0;
    sCheckCalls = 0;
    sCommitCalls = 0;
    sFailRosterBuildOnCall = 0;
    sFailApplyCheckOnCall = -1;
    sOwnersTwoCount = 0;
    sOwnersThreeCount = 0;
    sProbeOverrideId = 0;
    sProbeOverrideFaction = 0;
    sProbeOverrideState = SKILL_ROSTER_STATE_NONE;
    sProbeOverrideCurrent = 0;
    sProbeOverrideMax = 0;

    for (i = 0; i < 4; i++)
    {
        sOwnersTwo[i] = 0;
        sOwnersThree[i] = 0;
    }
}

static void FakeSetOwners(u16 skillId, const u16 * owners, s32 count)
{
    s32 i;

    if (skillId == SKILL_PHASE_FIXTURE_ALLY_HEAL)
    {
        sOwnersTwoCount = count;
        for (i = 0; i < count; i++)
            sOwnersTwo[i] = owners[i];
    }
    else if (skillId == 3)
    {
        sOwnersThreeCount = count;
        for (i = 0; i < count; i++)
            sOwnersThree[i] = owners[i];
    }
}

static enum SkillRosterResult FakeRosterBuild(void * context, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    const u16 * selected;
    s32 selectedCount;
    s32 i;

    (void)context;

    if (outRosterCount != NULL)
        *outRosterCount = 0;
    if (outOwnerCount != NULL)
        *outOwnerCount = 0;

    sBuildCalls++;

    if (sFailRosterBuildOnCall != 0 && sBuildCalls == sFailRosterBuildOnCall)
        return SKILL_ROSTER_NO_CAPACITY;

    if (sLiveCount > rosterCapacity)
        return SKILL_ROSTER_NO_CAPACITY;

    for (i = 0; i < sLiveCount; i++)
    {
        roster[i].depId = sLive[i].depId;
        roster[i].x = sLive[i].x;
        roster[i].y = sLive[i].y;
        roster[i].currentHp = sLive[i].currentHp;
        roster[i].effectiveMaxHp = sLive[i].effectiveMaxHp;
        roster[i].excluded = (sLive[i].state & SKILL_ROSTER_STATE_EXCLUDED) ? SKILL_TARGET_EXCL_UNAVAILABLE : SKILL_TARGET_EXCL_NONE;
    }
    if (outRosterCount != NULL)
        *outRosterCount = sLiveCount;

    selected = NULL;
    selectedCount = 0;
    if (skillId == SKILL_PHASE_FIXTURE_ALLY_HEAL)
    {
        selected = sOwnersTwo;
        selectedCount = sOwnersTwoCount;
    }
    else if (skillId == 3)
    {
        selected = sOwnersThree;
        selectedCount = sOwnersThreeCount;
    }

    if (selectedCount > ownerCapacity)
        return SKILL_ROSTER_NO_CAPACITY;

    for (i = 0; i < selectedCount; i++)
        owners[i] = selected[i];
    if (outOwnerCount != NULL)
        *outOwnerCount = selectedCount;

    (void)activeFaction;

    return SKILL_ROSTER_OK;
}

static void FakeProbe(u16 depId, struct SkillPhaseStartUnit * out, void * context)
{
    struct FakeLive * live;

    (void)context;

    sProbeCalls++;

    out->isValid = 0;
    out->faction = 0;
    out->state = SKILL_ROSTER_STATE_UNAVAILABLE;
    out->currentHp = 0;
    out->effectiveMaxHp = 0;

    if (depId == sProbeOverrideId)
    {
        out->isValid = 1;
        out->faction = sProbeOverrideFaction;
        out->state = sProbeOverrideState;
        out->currentHp = sProbeOverrideCurrent;
        out->effectiveMaxHp = sProbeOverrideMax;
        return;
    }

    live = FakeFind(depId);
    if (live == NULL)
        return;

    out->isValid = 1;
    out->faction = live->faction;
    out->state = live->state;
    out->currentHp = live->currentHp;
    out->effectiveMaxHp = live->effectiveMaxHp;
}

static s8 FakeApplyCheck(u16 depId, s16 delta, void * context)
{
    struct FakeLive * live;

    (void)context;

    if (sCheckCalls == sFailApplyCheckOnCall)
    {
        sCheckCalls++;
        return 0;
    }

    sCheckCalls++;

    if (delta <= 0 || !SkillDeployIdIsLive(depId))
        return 0;

    live = FakeFind(depId);
    if (live == NULL)
        return 0;

    return 1;
}

static void FakeCommitHp(u16 depId, s16 delta, void * context)
{
    struct FakeLive * live;

    (void)context;

    if (sCommitCalls < 8)
    {
        sCommitLogId[sCommitCalls] = depId;
        sCommitLogDelta[sCommitCalls] = delta;
    }
    sCommitCalls++;

    live = FakeFind(depId);
    if (live == NULL)
        return;

    live->currentHp += delta;
}

static enum SkillPhaseStartResult RunFixture(s32 scratchCapacity, s32 changeCapacity)
{
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    return SkillRunPhaseHealing(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        sPhaseFixturePhaseEffects, SKILL_PHASE_FIXTURE_PHASE_COUNT,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL,
        FakeProbe, NULL,
        FakeApplyCheck, NULL,
        FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, scratchCapacity, changes, changeCapacity,
        plan, 8);
}

static enum SkillPhaseStartResult RunTwoEffects(s32 scratchCapacity, s32 changeCapacity)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillPhaseEffect effects[] =
    {
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 2, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    return SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, effects, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL,
        FakeProbe, NULL,
        FakeApplyCheck, NULL,
        FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, scratchCapacity, changes, changeCapacity,
        plan, 8);
}

static enum SkillPhaseStartResult RunAtomic(s32 scratchCapacity, s32 changeCapacity, s32 planCapacity)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillPhaseEffect effects[] =
    {
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 2, { 1, 1, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 4, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    return SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, effects, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL,
        FakeProbe, NULL,
        FakeApplyCheck, NULL,
        FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, scratchCapacity, changes, changeCapacity,
        plan, planCapacity);
}

static enum SkillPhaseStartResult RunValidationBuffers(
    struct SkillTargetCandidate * roster, s32 rosterCapacity,
    u16 * owners, s32 ownerCapacity,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    struct SkillPhaseChange * changes, s32 changeCapacity,
    struct SkillPhaseChange * plan, s32 planCapacity)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillPhaseEffect effects[] =
    {
        { 2, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 4, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };

    return SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, effects, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL,
        FakeProbe, NULL,
        FakeApplyCheck, NULL,
        FakeCommitHp, NULL,
        roster, rosterCapacity, owners, ownerCapacity, scratch, scratchCapacity,
        changes, changeCapacity, plan, planCapacity);
}

static void SeedTwoEffectValidation(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 10, 30);
    FakeAdd(2, 0x00, 6, 2, 10, 30);
    FakeAdd(3, 0x00, 4, 2, 30, 30);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);
}

static void FillRosterSentinel(struct SkillTargetCandidate * roster, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        roster[i].depId = (u16)(0x1000 + i);
        roster[i].x = (s16)(20 + i);
        roster[i].y = (s16)(30 + i);
        roster[i].currentHp = (s16)(40 + i);
        roster[i].effectiveMaxHp = (s16)(50 + i);
        roster[i].excluded = (u8)(60 + i);
    }
}

static void FillOwnersSentinel(u16 * owners, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++)
        owners[i] = (u16)(0x2000 + i);
}

static void FillScratchSentinel(struct SkillPhaseOffer * scratch, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        scratch[i].ownerDepId = (u16)(0x3000 + i);
        scratch[i].recipientDepId = (u16)(0x4000 + i);
        scratch[i].amount = 100 + i;
    }
}

static void FillChangeSentinel(struct SkillPhaseChange * changes, s32 count, u16 base, s16 deltaBase)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        changes[i].depId = (u16)(base + i);
        changes[i].delta = (s16)(deltaBase + i);
    }
}

static void AssertNoPhaseCallbacks(void)
{
    TEST_ASSERT_EQUAL_INT(0, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCheckCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

static void AssertTwoEffectPatientsUnchanged(void)
{
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(30, FakeFind(3)->currentHp);
}

static void SeedAtomic(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 3, 10, 20);
    FakeAdd(2, 0x00, 6, 3, 5, 20);
    FakeAdd(3, 0x00, 2, 2, 20, 20);
    FakeAdd(4, 0x00, 6, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 4 }, 1);
}

static void SeedBasic(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 30, 30);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3 }, 1);
}

static void test_phase_effect_validation_accepts_active_fixture(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        sPhaseFixturePhaseEffects, SKILL_PHASE_FIXTURE_PHASE_COUNT));
}

static void test_phase_effect_rejects_missing_definition(void)
{
    static const struct SkillPhaseEffect effects[] =
    {
        { 99, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        effects, 1));
}

static void test_phase_effect_rejects_crit_definition(void)
{
    static const struct SkillPhaseEffect effects[] =
    {
        { SKILL_PHASE_FIXTURE_BLOOD_FURY, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        effects, 1));
}

static void test_phase_effect_rejects_duplicate_and_zero(void)
{
    static const struct SkillPhaseEffect duplicate[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillPhaseEffect zero[] =
    {
        { 0, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        duplicate, 2));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        zero, 1));
}

static void test_phase_effect_rejects_bad_configs(void)
{
    static const struct SkillPhaseEffect badRange[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 5, 1, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillPhaseEffect badTarget[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, 99, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillPhaseEffect badCombine[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, 99, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillPhaseEffect badHeal[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 0, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        badRange, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        badTarget, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        badCombine, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithPhase(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        badHeal, 1));
}

static void test_phase_heal_definition_without_effect_validates(void)
{
    static const struct SkillDef defs[] =
    {
        { 1, SKILL_EFFECT_RAW_CRIT },
        { 2, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillCritEffect crit[] =
    {
        { 1, 10, SKILL_COND_WOUNDED },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithPhase(
        NULL, 0, defs, 2, crit, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        NULL, 0, defs, 2, crit, 1));
}

static void test_full_validator_rejects_incomplete_nonempty_phase_table_for_granted_healing(void)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillPhaseEffect onlyFirst[] =
    {
        { 2, { 1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_HIGHEST, 0, SKILL_PHASE_TARGET_ALL_IN_RANGE, SKILL_PHASE_HEAL_PERCENT_MAX, 10 } },
    };
    static const struct SkillPhaseEffect both[] =
    {
        { 2, { 1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_HIGHEST, 0, SKILL_PHASE_TARGET_ALL_IN_RANGE, SKILL_PHASE_HEAL_PERCENT_MAX, 10 } },
        { 3, { 1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_HIGHEST, 0, SKILL_PHASE_TARGET_ALL_IN_RANGE, SKILL_PHASE_HEAL_PERCENT_MAX, 10 } },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };
    static const struct SkillGrant onlyFirstGranted[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        grants, 2, defs, 2, NULL, 0, onlyFirst, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithPhase(
        grants, 2, defs, 2, NULL, 0, onlyFirst, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacency(
        grants, 2, defs, 2, NULL, 0, both, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacency(
        onlyFirstGranted, 1, defs, 2, NULL, 0, onlyFirst, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacency(
        grants, 2, defs, 2, NULL, 0, NULL, 0, NULL, 0));
}

static void test_inactive_empty_catalog_is_noop(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange changes[4];
    struct SkillPhaseChange plan[4];

    FakeReset();
    FakeAdd(2, 0x00, 4, 2, 10, 20);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_EFFECT, SkillRunPhaseHealing(
        NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 4, owners, 4, scratch, 4, changes, 4, plan, 4));
    TEST_ASSERT_EQUAL_INT(0, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
}

static void test_blood_fury_only_catalog_is_noop(void)
{
    static const struct SkillDef defs[] =
    {
        { SKILL_PHASE_FIXTURE_BLOOD_FURY, SKILL_EFFECT_RAW_CRIT },
    };
    static const struct SkillCritEffect crit[] =
    {
        { SKILL_PHASE_FIXTURE_BLOOD_FURY, 10, SKILL_COND_WOUNDED },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_PHASE_FIXTURE_BLOOD_FURY },
    };
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange changes[4];
    struct SkillPhaseChange plan[4];

    FakeReset();
    FakeAdd(2, 0x00, 4, 2, 10, 20);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_EFFECT, SkillRunPhaseHealing(
        grants, 1, defs, 1, crit, 1, NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 4, owners, 4, scratch, 4, changes, 4, plan, 4));
    TEST_ASSERT_EQUAL_INT(0, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

static void test_active_healing_applies_once_in_order(void)
{
    SeedBasic();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(3)->currentHp);
}

static void test_healing_caps_at_missing_hp(void)
{
    FakeReset();
    FakeAdd(2, 0x00, 6, 2, 18, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(2, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_stacking_sums_distinct_owners_and_dedupes_repeats(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 20, 20);
    FakeAdd(2, 0x00, 6, 2, 5, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeAdd(4, 0x00, 5, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3, 4 }, 2);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(15, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);

    FakeReset();
    FakeAdd(2, 0x00, 6, 2, 5, 25);
    FakeAdd(3, 0x00, 4, 2, 25, 25);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3, 3 }, 2);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[0]);
}

static void test_no_owners_and_no_patients_are_ok_noops(void)
{
    SeedBasic();
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 0 }, 0);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);

    FakeReset();
    FakeAdd(2, 0x00, 4, 2, 20, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

static void test_empty_roster_is_ok_noop(void)
{
    FakeReset();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

static void test_roster_failure_applies_nothing(void)
{
    SeedBasic();
    sFailRosterBuildOnCall = 1;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_ROSTER_FAILED, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
}

static void test_resolution_failure_applies_nothing(void)
{
    SeedBasic();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_RESOLUTION_FAILED, RunFixture(0, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
}

static void test_invalid_recipient_blocks_all_healing(void)
{
    SeedBasic();
    sProbeOverrideId = 2;
    sProbeOverrideFaction = 0x80;
    sProbeOverrideState = SKILL_ROSTER_STATE_NONE;
    sProbeOverrideCurrent = 10;
    sProbeOverrideMax = 20;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_RECIPIENT, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);

    SeedBasic();
    sProbeOverrideId = 2;
    sProbeOverrideFaction = 0x00;
    sProbeOverrideState = SKILL_ROSTER_STATE_NONE;
    sProbeOverrideCurrent = 18;
    sProbeOverrideMax = 20;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_RECIPIENT, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);

    SeedBasic();
    sProbeOverrideId = 2;
    sProbeOverrideFaction = 0x00;
    sProbeOverrideState = SKILL_ROSTER_STATE_EXCLUDED;
    sProbeOverrideCurrent = 10;
    sProbeOverrideMax = 20;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_RECIPIENT, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

static void test_apply_check_failure_blocks_commit(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 10, 20);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3 }, 1);
    sFailApplyCheckOnCall = 0;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_APPLY_FAILED, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
}

static void test_multiple_effects_run_by_skill_id_with_fresh_snapshot(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 20, 20);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunTwoEffects(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_multiple_effects_heal_distinct_patients(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 10, 20);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunTwoEffects(8, 8));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_effect_order_follows_skill_id_not_catalog_order(void)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };
    static const struct SkillPhaseEffect ascending[] =
    {
        { 2, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 4, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillPhaseEffect descending[] =
    {
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 2, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 4, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 10, 20);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, ascending, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, 8, changes, 8, plan, 8));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(4, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(14, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);

    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 10, 20);
    FakeAdd(2, 0x00, 6, 2, 10, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, descending, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, 8, changes, 8, plan, 8));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(4, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(14, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_atomicity_invalid_second_recipient_writes_nothing(void)
{
    SeedAtomic();
    sProbeOverrideId = 2;
    sProbeOverrideFaction = 0x80;
    sProbeOverrideState = SKILL_ROSTER_STATE_NONE;
    sProbeOverrideCurrent = 5;
    sProbeOverrideMax = 20;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_RECIPIENT, RunAtomic(8, 8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(5, FakeFind(2)->currentHp);
}

static void test_atomicity_apply_check_failure_writes_nothing(void)
{
    SeedAtomic();
    sFailApplyCheckOnCall = 1;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_APPLY_FAILED, RunAtomic(8, 8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(5, FakeFind(2)->currentHp);
}

static void test_atomicity_second_roster_failure_writes_nothing(void)
{
    SeedAtomic();
    sFailRosterBuildOnCall = 2;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_ROSTER_FAILED, RunAtomic(8, 8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(5, FakeFind(2)->currentHp);
}

static void test_atomicity_second_effect_scratch_overflow_writes_nothing(void)
{
    SeedAtomic();
    FakeSetOwners(3, (const u16[]){ 3, 4 }, 2);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_RESOLUTION_FAILED, RunAtomic(1, 8, 8));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(5, FakeFind(2)->currentHp);
}

static void test_atomicity_plan_capacity_failure_writes_nothing(void)
{
    SeedAtomic();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_CAPACITY, RunAtomic(8, 8, 1));
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(5, FakeFind(2)->currentHp);
}

static void test_atomicity_success_commits_one_adjustment_each(void)
{
    SeedAtomic();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunAtomic(8, 8, 8));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(4, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(14, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(15, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(3)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(4)->currentHp);
}

static void test_same_recipient_across_effects_merges_into_capped_adjustment(void)
{
    static const struct SkillDef defs[] =
    {
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillPhaseEffect effects[] =
    {
        { 2, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 5, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
        { 3, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 10, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
    };
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 8, 20);
    FakeAdd(2, 0x00, 6, 2, 20, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(2, (const u16[]){ 3 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, SkillRunPhaseHealing(
        grants, 2, defs, 2, NULL, 0, effects, 2,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, 8, changes, 8, plan, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(12, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_terrain_healing_then_phase_healing_uses_fresh_hp(void)
{
    FakeReset();
    FakeAdd(2, 0x00, 6, 2, 6, 20);
    FakeAdd(3, 0x00, 4, 2, 20, 20);
    FakeSetOwners(SKILL_PHASE_FIXTURE_ALLY_HEAL, (const u16[]){ 3 }, 1);
    FakeFind(2)->currentHp += 12;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_INT(2, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
}

static void test_blood_fury_evaluation_is_unchanged(void)
{
    struct SkillCritContext ctx;

    ctx.charId = CHARACTER_SETH;
    ctx.classId = CLASS_PALADIN;
    ctx.currentHp = 13;
    ctx.effectiveMaxHp = 30;
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        &ctx, NULL));

    ctx.charId = CHARACTER_EIRIKA;
    ctx.classId = CLASS_CLERIC;
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        &ctx, NULL));
}

static void test_healing_is_deterministic_across_runs(void)
{
    s32 firstRun;

    SeedBasic();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    firstRun = sCommitLogDelta[0];

    SeedBasic();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunFixture(8, 8));
    TEST_ASSERT_EQUAL_INT(firstRun, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[0]);
}

static void test_workspace_fits_generic_buffer(void)
{
    TEST_ASSERT_LESS_THAN_INT(0x2000, 62 * (s32)(sizeof(struct SkillTargetCandidate) + sizeof(u16) + sizeof(struct SkillPhaseOffer) + 2 * sizeof(struct SkillPhaseChange)));
    TEST_ASSERT_EQUAL_INT(0, (62 * (s32)sizeof(struct SkillTargetCandidate)) % 4);
    TEST_ASSERT_EQUAL_INT(0, (62 * (s32)(sizeof(struct SkillTargetCandidate) + sizeof(u16))) % 4);
    TEST_ASSERT_EQUAL_INT(0, (62 * (s32)(sizeof(struct SkillTargetCandidate) + sizeof(u16) + sizeof(struct SkillPhaseOffer))) % 4);
    TEST_ASSERT_EQUAL_INT(0, (62 * (s32)(sizeof(struct SkillTargetCandidate) + sizeof(u16) + sizeof(struct SkillPhaseOffer) + sizeof(struct SkillPhaseChange))) % 4);
    TEST_ASSERT_EQUAL_INT(0, (62 * (s32)(sizeof(struct SkillTargetCandidate) + sizeof(u16) + sizeof(struct SkillPhaseOffer) + 2 * sizeof(struct SkillPhaseChange))) % 4);
}

static void test_deploy_id_rejects_ids_outside_live_unit_range(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillDeployIdIsLive(0));
    TEST_ASSERT_EQUAL_INT(1, SkillDeployIdIsLive(5));
    TEST_ASSERT_EQUAL_INT(1, SkillDeployIdIsLive(0x81));
    TEST_ASSERT_EQUAL_INT(0, SkillDeployIdIsLive(0x100));
    TEST_ASSERT_EQUAL_INT(0, SkillDeployIdIsLive(0x102));
    TEST_ASSERT_EQUAL_INT(0, SkillDeployIdIsLive(0xFFFF));
}

static void test_null_workspace_pointer_with_positive_capacity_rejected(void)
{
    s32 caseIndex;

    for (caseIndex = 0; caseIndex < 5; caseIndex++)
    {
        struct SkillTargetCandidate roster[4];
        struct SkillTargetCandidate rosterBefore[4];
        u16 owners[4];
        u16 ownersBefore[4];
        struct SkillPhaseOffer scratch[4];
        struct SkillPhaseOffer scratchBefore[4];
        struct SkillPhaseChange changes[4];
        struct SkillPhaseChange changesBefore[4];
        struct SkillPhaseChange plan[4];
        struct SkillPhaseChange planBefore[4];
        struct SkillTargetCandidate * rosterArg = roster;
        u16 * ownersArg = owners;
        struct SkillPhaseOffer * scratchArg = scratch;
        struct SkillPhaseChange * changesArg = changes;
        struct SkillPhaseChange * planArg = plan;

        SeedTwoEffectValidation();
        FillRosterSentinel(roster, 4);
        FillOwnersSentinel(owners, 4);
        FillScratchSentinel(scratch, 4);
        FillChangeSentinel(changes, 4, 0x5000, 50);
        FillChangeSentinel(plan, 4, 0x6000, 60);
        memcpy(rosterBefore, roster, sizeof(rosterBefore));
        memcpy(ownersBefore, owners, sizeof(ownersBefore));
        memcpy(scratchBefore, scratch, sizeof(scratchBefore));
        memcpy(changesBefore, changes, sizeof(changesBefore));
        memcpy(planBefore, plan, sizeof(planBefore));

        switch (caseIndex)
        {
        case 0:
            rosterArg = NULL;
            break;
        case 1:
            ownersArg = NULL;
            break;
        case 2:
            scratchArg = NULL;
            break;
        case 3:
            changesArg = NULL;
            break;
        default:
            planArg = NULL;
            break;
        }

        TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
            rosterArg, 4, ownersArg, 4, scratchArg, 4, changesArg, 4, planArg, 4));
        AssertNoPhaseCallbacks();
        AssertTwoEffectPatientsUnchanged();
        TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(ownersBefore, owners, sizeof(owners)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(scratchBefore, scratch, sizeof(scratch)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(changesBefore, changes, sizeof(changes)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(planBefore, plan, sizeof(plan)));
    }
}

static void test_negative_workspace_capacity_rejected(void)
{
    s32 caseIndex;

    for (caseIndex = 0; caseIndex < 5; caseIndex++)
    {
        struct SkillTargetCandidate roster[4];
        struct SkillTargetCandidate rosterBefore[4];
        u16 owners[4];
        u16 ownersBefore[4];
        struct SkillPhaseOffer scratch[4];
        struct SkillPhaseOffer scratchBefore[4];
        struct SkillPhaseChange changes[4];
        struct SkillPhaseChange changesBefore[4];
        struct SkillPhaseChange plan[4];
        struct SkillPhaseChange planBefore[4];
        s32 rosterCapacity = 4;
        s32 ownerCapacity = 4;
        s32 scratchCapacity = 4;
        s32 changeCapacity = 4;
        s32 planCapacity = 4;

        SeedTwoEffectValidation();
        FillRosterSentinel(roster, 4);
        FillOwnersSentinel(owners, 4);
        FillScratchSentinel(scratch, 4);
        FillChangeSentinel(changes, 4, 0x5000, 50);
        FillChangeSentinel(plan, 4, 0x6000, 60);
        memcpy(rosterBefore, roster, sizeof(rosterBefore));
        memcpy(ownersBefore, owners, sizeof(ownersBefore));
        memcpy(scratchBefore, scratch, sizeof(scratchBefore));
        memcpy(changesBefore, changes, sizeof(changesBefore));
        memcpy(planBefore, plan, sizeof(planBefore));

        switch (caseIndex)
        {
        case 0:
            rosterCapacity = -1;
            break;
        case 1:
            ownerCapacity = -1;
            break;
        case 2:
            scratchCapacity = -1;
            break;
        case 3:
            changeCapacity = -1;
            break;
        default:
            planCapacity = -1;
            break;
        }

        TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
            roster, rosterCapacity, owners, ownerCapacity, scratch, scratchCapacity,
            changes, changeCapacity, plan, planCapacity));
        AssertNoPhaseCallbacks();
        AssertTwoEffectPatientsUnchanged();
        TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(ownersBefore, owners, sizeof(owners)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(scratchBefore, scratch, sizeof(scratch)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(changesBefore, changes, sizeof(changes)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(planBefore, plan, sizeof(plan)));
    }
}

static void test_null_workspace_pointer_with_zero_capacity_is_not_invalid_arg(void)
{
    s32 caseIndex;

    for (caseIndex = 0; caseIndex < 5; caseIndex++)
    {
        struct SkillTargetCandidate roster[4];
        u16 owners[4];
        struct SkillPhaseOffer scratch[4];
        struct SkillPhaseChange changes[4];
        struct SkillPhaseChange plan[4];
        struct SkillTargetCandidate * rosterArg = roster;
        u16 * ownersArg = owners;
        struct SkillPhaseOffer * scratchArg = scratch;
        struct SkillPhaseChange * changesArg = changes;
        struct SkillPhaseChange * planArg = plan;
        s32 rosterCapacity = 4;
        s32 ownerCapacity = 4;
        s32 scratchCapacity = 4;
        s32 changeCapacity = 4;
        s32 planCapacity = 4;
        enum SkillPhaseStartResult expected;

        SeedTwoEffectValidation();
        FillRosterSentinel(roster, 4);
        FillOwnersSentinel(owners, 4);
        FillScratchSentinel(scratch, 4);
        FillChangeSentinel(changes, 4, 0x5000, 50);
        FillChangeSentinel(plan, 4, 0x6000, 60);

        switch (caseIndex)
        {
        case 0:
            rosterArg = NULL;
            rosterCapacity = 0;
            expected = SKILL_PHASE_START_ROSTER_FAILED;
            break;
        case 1:
            ownersArg = NULL;
            ownerCapacity = 0;
            expected = SKILL_PHASE_START_ROSTER_FAILED;
            break;
        case 2:
            scratchArg = NULL;
            scratchCapacity = 0;
            expected = SKILL_PHASE_START_RESOLUTION_FAILED;
            break;
        case 3:
            changesArg = NULL;
            changeCapacity = 0;
            expected = SKILL_PHASE_START_RESOLUTION_FAILED;
            break;
        default:
            planArg = NULL;
            planCapacity = 0;
            expected = SKILL_PHASE_START_NO_CAPACITY;
            break;
        }

        TEST_ASSERT_EQUAL_INT(expected, RunValidationBuffers(
            rosterArg, rosterCapacity, ownersArg, ownerCapacity, scratchArg, scratchCapacity,
            changesArg, changeCapacity, planArg, planCapacity));
        TEST_ASSERT_EQUAL_INT(1, sBuildCalls);
        TEST_ASSERT_EQUAL_INT(0, sCheckCalls);
        TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
        if (caseIndex < 4)
            TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
        else
            TEST_ASSERT_EQUAL_INT(1, sProbeCalls);
        AssertTwoEffectPatientsUnchanged();
    }

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_ROSTER_FAILED, RunValidationBuffers(
        NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCheckCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    AssertTwoEffectPatientsUnchanged();
}

static void test_separate_changes_and_plan_buffers_heal_two_effects(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange changes[4];
    struct SkillPhaseChange plan[4];

    SeedTwoEffectValidation();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, changes, 4, plan, 4));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(4, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(14, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(30, FakeFind(3)->currentHp);
}

static void test_identical_changes_and_plan_buffers_rejected(void)
{
    struct SkillTargetCandidate roster[4];
    struct SkillTargetCandidate rosterBefore[4];
    u16 owners[4];
    u16 ownersBefore[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseOffer scratchBefore[4];
    struct SkillPhaseChange shared[4];
    struct SkillPhaseChange sharedBefore[4];

    SeedTwoEffectValidation();
    FillRosterSentinel(roster, 4);
    FillOwnersSentinel(owners, 4);
    FillScratchSentinel(scratch, 4);
    FillChangeSentinel(shared, 4, 0x5000, 50);
    memcpy(rosterBefore, roster, sizeof(rosterBefore));
    memcpy(ownersBefore, owners, sizeof(ownersBefore));
    memcpy(scratchBefore, scratch, sizeof(scratchBefore));
    memcpy(sharedBefore, shared, sizeof(sharedBefore));

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, shared, 4, shared, 4));
    AssertNoPhaseCallbacks();
    AssertTwoEffectPatientsUnchanged();
    TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(ownersBefore, owners, sizeof(owners)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(scratchBefore, scratch, sizeof(scratch)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(sharedBefore, shared, sizeof(shared)));
}

static void test_partially_overlapping_changes_and_plan_buffers_rejected(void)
{
    s32 caseIndex;

    for (caseIndex = 0; caseIndex < 4; caseIndex++)
    {
        struct SkillTargetCandidate roster[4];
        struct SkillTargetCandidate rosterBefore[4];
        u16 owners[4];
        u16 ownersBefore[4];
        struct SkillPhaseOffer scratch[4];
        struct SkillPhaseOffer scratchBefore[4];
        struct SkillPhaseChange shared[8];
        struct SkillPhaseChange sharedBefore[8];
        struct SkillPhaseChange * changesArg;
        struct SkillPhaseChange * planArg;
        s32 changeCapacity;
        s32 planCapacity;

        SeedTwoEffectValidation();
        FillRosterSentinel(roster, 4);
        FillOwnersSentinel(owners, 4);
        FillScratchSentinel(scratch, 4);
        FillChangeSentinel(shared, 8, 0x5000, 50);
        memcpy(rosterBefore, roster, sizeof(rosterBefore));
        memcpy(ownersBefore, owners, sizeof(ownersBefore));
        memcpy(scratchBefore, scratch, sizeof(scratchBefore));
        memcpy(sharedBefore, shared, sizeof(sharedBefore));

        switch (caseIndex)
        {
        case 0:
            changesArg = shared;
            changeCapacity = 4;
            planArg = shared + 2;
            planCapacity = 4;
            break;
        case 1:
            planArg = shared;
            planCapacity = 4;
            changesArg = shared + 2;
            changeCapacity = 4;
            break;
        case 2:
            changesArg = shared;
            changeCapacity = 8;
            planArg = shared + 2;
            planCapacity = 2;
            break;
        default:
            planArg = shared;
            planCapacity = 8;
            changesArg = shared + 2;
            changeCapacity = 2;
            break;
        }

        TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
            roster, 4, owners, 4, scratch, 4, changesArg, changeCapacity, planArg, planCapacity));
        AssertNoPhaseCallbacks();
        AssertTwoEffectPatientsUnchanged();
        TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(ownersBefore, owners, sizeof(owners)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(scratchBefore, scratch, sizeof(scratch)));
        TEST_ASSERT_EQUAL_INT(0, memcmp(sharedBefore, shared, sizeof(shared)));
    }
}

static void test_adjacent_changes_and_plan_buffers_are_accepted(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange shared[8];

    SeedTwoEffectValidation();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, shared, 4, shared + 4, 4));
    TEST_ASSERT_EQUAL_INT(2, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(4, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[1]);
    TEST_ASSERT_EQUAL_INT(10, sCommitLogDelta[1]);
    TEST_ASSERT_EQUAL_INT(14, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(20, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(30, FakeFind(3)->currentHp);
}

static void test_zero_capacity_changes_and_plan_overlap_is_not_invalid_arg(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange shared[4];

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_CAPACITY, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, shared, 4, shared, 0));
    TEST_ASSERT_EQUAL_INT(1, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(1, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCheckCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    AssertTwoEffectPatientsUnchanged();

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_RESOLUTION_FAILED, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, shared, 0, shared, 4));
    TEST_ASSERT_EQUAL_INT(1, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sProbeCalls);
    TEST_ASSERT_EQUAL_INT(0, sCheckCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
    AssertTwoEffectPatientsUnchanged();
}

static void SeedPlanOverlapValidation(void)
{
    FakeReset();
    FakeAdd(1, 0x00, 2, 2, 30, 30);
    FakeAdd(2, 0x00, 3, 2, 10, 30);
    FakeAdd(3, 0x00, 4, 2, 10, 30);
    FakeSetOwners(2, (const u16[]){ 1 }, 1);
    FakeSetOwners(3, (const u16[]){ 3 }, 1);
}

static void AssertPlanOverlapPatientsUnchanged(void)
{
    TEST_ASSERT_EQUAL_INT(30, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(3)->currentHp);
}

static void test_separate_plan_buffers_merge_two_healing_effects(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange changes[4];
    struct SkillPhaseChange plan[4];

    SeedPlanOverlapValidation();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_OK, RunValidationBuffers(
        roster, 4, owners, 4, scratch, 4, changes, 4, plan, 4));
    TEST_ASSERT_EQUAL_INT(1, sCommitCalls);
    TEST_ASSERT_EQUAL_UINT16(2, sCommitLogId[0]);
    TEST_ASSERT_EQUAL_INT(14, sCommitLogDelta[0]);
    TEST_ASSERT_EQUAL_INT(30, FakeFind(1)->currentHp);
    TEST_ASSERT_EQUAL_INT(24, FakeFind(2)->currentHp);
    TEST_ASSERT_EQUAL_INT(10, FakeFind(3)->currentHp);
}

static void test_identical_scratch_and_plan_buffers_rejected(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseChange changes[4];
    union
    {
        struct SkillPhaseOffer scratch[4];
        struct SkillPhaseChange plan[4];
    } shared;

    SeedPlanOverlapValidation();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
        roster, 4, owners, 4, shared.scratch, 4, changes, 4, shared.plan, 4));
    AssertNoPhaseCallbacks();
    AssertPlanOverlapPatientsUnchanged();
}

static void test_partially_overlapping_scratch_and_plan_buffers_rejected(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseChange changes[4];
    union
    {
        struct SkillPhaseOffer scratch[1];
        struct SkillPhaseChange plan[3];
    } shared;

    SeedPlanOverlapValidation();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
        roster, 4, owners, 4, shared.scratch, 1, changes, 4, shared.plan + 1, 2));
    AssertNoPhaseCallbacks();
    AssertPlanOverlapPatientsUnchanged();
}

static void test_plan_overlapping_roster_or_owners_rejected(void)
{
    union
    {
        struct SkillTargetCandidate roster[4];
        struct SkillPhaseChange plan[4];
    } rosterShared;
    union
    {
        u16 owners[4];
        struct SkillPhaseChange plan[4];
    } ownersShared;
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    struct SkillPhaseOffer scratch[4];
    struct SkillPhaseChange changes[4];

    SeedPlanOverlapValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
        rosterShared.roster, 4, owners, 4, scratch, 4, changes, 4, rosterShared.plan, 4));
    AssertNoPhaseCallbacks();
    AssertPlanOverlapPatientsUnchanged();

    SeedPlanOverlapValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_ARG, RunValidationBuffers(
        roster, 4, ownersShared.owners, 4, scratch, 4, changes, 4, ownersShared.plan, 4));
    AssertNoPhaseCallbacks();
    AssertPlanOverlapPatientsUnchanged();
}

static void test_inactive_catalog_with_invalid_workspaces_is_noop(void)
{
    static const struct SkillDef defs[] =
    {
        { SKILL_PHASE_FIXTURE_BLOOD_FURY, SKILL_EFFECT_RAW_CRIT },
    };
    static const struct SkillCritEffect crit[] =
    {
        { SKILL_PHASE_FIXTURE_BLOOD_FURY, 10, SKILL_COND_WOUNDED },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_PHASE_FIXTURE_BLOOD_FURY },
    };
    struct SkillPhaseChange shared[4];

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_EFFECT, SkillRunPhaseHealing(
        NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        NULL, -1, NULL, -1, NULL, -1, NULL, -1, NULL, -1));
    AssertNoPhaseCallbacks();
    AssertTwoEffectPatientsUnchanged();

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_EFFECT, SkillRunPhaseHealing(
        grants, 1, defs, 1, crit, 1, NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        NULL, -1, NULL, -1, NULL, -1, NULL, -1, NULL, -1));
    AssertNoPhaseCallbacks();
    AssertTwoEffectPatientsUnchanged();

    SeedTwoEffectValidation();
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_NO_EFFECT, SkillRunPhaseHealing(
        NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        NULL, 0, NULL, 0, NULL, 0, shared, 4, shared, 4));
    AssertNoPhaseCallbacks();
    AssertTwoEffectPatientsUnchanged();
}

static void test_invalid_catalog_applies_nothing(void)
{
    static const struct SkillPhaseEffect badHeal[] =
    {
        { SKILL_PHASE_FIXTURE_ALLY_HEAL, { 1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_SUM, 0, SKILL_PHASE_TARGET_SINGLE, SKILL_PHASE_HEAL_FLAT, 0 } },
    };
    struct SkillTargetCandidate roster[8];
    u16 owners[8];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange changes[8];
    struct SkillPhaseChange plan[8];

    SeedBasic();

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_START_INVALID_CATALOG, SkillRunPhaseHealing(
        sPhaseFixtureGrants, SKILL_PHASE_FIXTURE_GRANTS_COUNT,
        sPhaseFixtureDefs, SKILL_PHASE_FIXTURE_DEFS_COUNT,
        sPhaseFixtureCritEffects, SKILL_PHASE_FIXTURE_CRIT_COUNT,
        badHeal, 1,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        NULL, 0,
        0x00,
        FakeRosterBuild, NULL, FakeProbe, NULL, FakeApplyCheck, NULL, FakeCommitHp, NULL,
        roster, 8, owners, 8, scratch, 8, changes, 8, plan, 8));
    TEST_ASSERT_EQUAL_INT(0, sBuildCalls);
    TEST_ASSERT_EQUAL_INT(0, sCommitCalls);
}

void setUp(void) {}
void tearDown(void) {}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_phase_effect_validation_accepts_active_fixture);
    RUN_TEST(test_phase_effect_rejects_missing_definition);
    RUN_TEST(test_phase_effect_rejects_crit_definition);
    RUN_TEST(test_phase_effect_rejects_duplicate_and_zero);
    RUN_TEST(test_phase_effect_rejects_bad_configs);
    RUN_TEST(test_phase_heal_definition_without_effect_validates);
    RUN_TEST(test_full_validator_rejects_incomplete_nonempty_phase_table_for_granted_healing);
    RUN_TEST(test_inactive_empty_catalog_is_noop);
    RUN_TEST(test_blood_fury_only_catalog_is_noop);
    RUN_TEST(test_active_healing_applies_once_in_order);
    RUN_TEST(test_healing_caps_at_missing_hp);
    RUN_TEST(test_stacking_sums_distinct_owners_and_dedupes_repeats);
    RUN_TEST(test_no_owners_and_no_patients_are_ok_noops);
    RUN_TEST(test_empty_roster_is_ok_noop);
    RUN_TEST(test_roster_failure_applies_nothing);
    RUN_TEST(test_resolution_failure_applies_nothing);
    RUN_TEST(test_invalid_recipient_blocks_all_healing);
    RUN_TEST(test_apply_check_failure_blocks_commit);
    RUN_TEST(test_multiple_effects_run_by_skill_id_with_fresh_snapshot);
    RUN_TEST(test_multiple_effects_heal_distinct_patients);
    RUN_TEST(test_effect_order_follows_skill_id_not_catalog_order);
    RUN_TEST(test_atomicity_invalid_second_recipient_writes_nothing);
    RUN_TEST(test_atomicity_apply_check_failure_writes_nothing);
    RUN_TEST(test_atomicity_second_roster_failure_writes_nothing);
    RUN_TEST(test_atomicity_second_effect_scratch_overflow_writes_nothing);
    RUN_TEST(test_atomicity_plan_capacity_failure_writes_nothing);
    RUN_TEST(test_atomicity_success_commits_one_adjustment_each);
    RUN_TEST(test_same_recipient_across_effects_merges_into_capped_adjustment);
    RUN_TEST(test_terrain_healing_then_phase_healing_uses_fresh_hp);
    RUN_TEST(test_blood_fury_evaluation_is_unchanged);
    RUN_TEST(test_healing_is_deterministic_across_runs);
    RUN_TEST(test_workspace_fits_generic_buffer);
    RUN_TEST(test_deploy_id_rejects_ids_outside_live_unit_range);
    RUN_TEST(test_null_workspace_pointer_with_positive_capacity_rejected);
    RUN_TEST(test_negative_workspace_capacity_rejected);
    RUN_TEST(test_null_workspace_pointer_with_zero_capacity_is_not_invalid_arg);
    RUN_TEST(test_separate_changes_and_plan_buffers_heal_two_effects);
    RUN_TEST(test_identical_changes_and_plan_buffers_rejected);
    RUN_TEST(test_partially_overlapping_changes_and_plan_buffers_rejected);
    RUN_TEST(test_adjacent_changes_and_plan_buffers_are_accepted);
    RUN_TEST(test_zero_capacity_changes_and_plan_overlap_is_not_invalid_arg);
    RUN_TEST(test_separate_plan_buffers_merge_two_healing_effects);
    RUN_TEST(test_identical_scratch_and_plan_buffers_rejected);
    RUN_TEST(test_partially_overlapping_scratch_and_plan_buffers_rejected);
    RUN_TEST(test_plan_overlapping_roster_or_owners_rejected);
    RUN_TEST(test_inactive_catalog_with_invalid_workspaces_is_noop);
    RUN_TEST(test_invalid_catalog_applies_nothing);

    return UNITY_END();
}
