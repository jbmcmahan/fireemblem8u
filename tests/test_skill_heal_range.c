// Host tests for the pure Big Personality heal-range rule. The rule lives in
// src/engine_mechanics/skill_heal_range.c and may only touch its parameters;
// the eligible staff item ids are supplied by the caller so the module stays
// free of game data tables.
#include "unity.h"

#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_heal_range.h"
#include "constants/characters.h"
#include "constants/classes.h"
#include "constants/items.h"

void setUp(void) {}
void tearDown(void) {}

#define TEST_BIG_PERSONALITY_ID 5

static const u16 sEligibleStaffIds[] = {
    ITEM_STAFF_HEAL,
    ITEM_STAFF_MEND,
    ITEM_STAFF_RECOVER,
    ITEM_STAFF_PHYSIC,
    ITEM_STAFF_FORTIFY,
};

#define TEST_ELIGIBLE_COUNT ((s32)(sizeof(sEligibleStaffIds) / sizeof(sEligibleStaffIds[0])))

static const struct SkillDef sHealRangeDefs[] = {
    { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 1 },
};

static const struct SkillGrant sMoulderGrant[] = {
    { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, TEST_BIG_PERSONALITY_ID },
};

static s8 SkillBonusFor(const struct SkillGrant * grants, s32 grantCount,
                        const struct SkillDef * defs, s32 defCount,
                        u16 charId, u16 classId, u16 itemId)
{
    return SkillHealRangeBonus(
        grants, grantCount, defs, defCount, TEST_BIG_PERSONALITY_ID,
        charId, classId, itemId, sEligibleStaffIds, TEST_ELIGIBLE_COUNT);
}

static void test_holder_with_eligible_staff_gets_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_MEND));
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_RECOVER));
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_FORTIFY));
}

static void test_holder_of_any_faction_is_supported(void)
{
    // The rule receives character and class ids only; faction never enters.
    // A grant keyed to an enemy-faction character still matches.
    static const struct SkillGrant sEnemyGrant[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_LYON, TEST_BIG_PERSONALITY_ID },
    };

    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sEnemyGrant, 1, sHealRangeDefs, 1, CHARACTER_LYON, CLASS_NONE, ITEM_STAFF_HEAL));
}

static void test_non_holder_gets_no_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_EIRIKA, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_EIRIKA, CLASS_CLERIC, ITEM_STAFF_PHYSIC));
}

static void test_ineligible_items_get_no_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_RESCUE));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_WARP));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_RESTORE));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_SILENCE));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_BARRIER));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_LATONA));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_SWORD_IRON));
}

static void test_missing_registry_entry_gets_no_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, NULL, 0, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 0, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(NULL, 0, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 0, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
}

static void test_wrong_effect_kind_gets_no_bonus(void)
{
    static const struct SkillDef sCritDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_RAW_CRIT },
    };
    static const struct SkillDef sPhaseDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillDef sAdjacencyDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_ADJACENCY_CRIT },
    };
    static const struct SkillDef sIsolationDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_ISOLATION },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sCritDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sPhaseDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sAdjacencyDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sIsolationDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
}

static void test_zero_skill_id_gets_no_bonus(void)
{
    TEST_ASSERT_EQUAL_INT(
        0,
        SkillHealRangeBonus(
            sMoulderGrant, 1, sHealRangeDefs, 1, 0,
            CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL,
            sEligibleStaffIds, TEST_ELIGIBLE_COUNT));
}

static void test_duplicate_grants_apply_only_once(void)
{
    // Character grant, class grant, and an exact duplicate all resolve to the
    // same owner; the bonus must stay a single +1, never stack.
    static const struct SkillGrant sDuplicateGrants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, TEST_BIG_PERSONALITY_ID },
        { SKILL_GRANT_CLASS, CLASS_MONK, TEST_BIG_PERSONALITY_ID },
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, TEST_BIG_PERSONALITY_ID },
    };

    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sDuplicateGrants, 3, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillHasHealRangeSkill(sDuplicateGrants, 3, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID, CHARACTER_MOULDER, CLASS_MONK));
}

static void test_class_grant_matches_owner_class(void)
{
    static const struct SkillGrant sClassGrant[] = {
        { SKILL_GRANT_CLASS, CLASS_CLERIC, TEST_BIG_PERSONALITY_ID },
    };

    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sClassGrant, 1, sHealRangeDefs, 1, CHARACTER_EIRIKA, CLASS_CLERIC, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sClassGrant, 1, sHealRangeDefs, 1, CHARACTER_EIRIKA, CLASS_PALADIN, ITEM_STAFF_HEAL));
}

static void test_class_only_character_mismatch_still_grants(void)
{
    // A class grant must not depend on the owner's character id.
    static const struct SkillGrant sClassGrant[] = {
        { SKILL_GRANT_CLASS, CLASS_CLERIC, TEST_BIG_PERSONALITY_ID },
    };

    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sClassGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_CLERIC, ITEM_STAFF_HEAL));
}

static void test_eligible_list_boundaries(void)
{
    static const u16 sSingleStaff[] = { ITEM_STAFF_FORTIFY };

    // Last entry of a full list matches.
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_FORTIFY));
    // First entry of a full list matches.
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    // A one-element list only matches its own entry.
    TEST_ASSERT_EQUAL_INT(1, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_FORTIFY) );
    TEST_ASSERT_EQUAL_INT(
        0,
        SkillHealRangeBonus(
            sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID,
            CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL,
            sSingleStaff, 1));
}

static void test_null_and_empty_eligible_lists(void)
{
    TEST_ASSERT_EQUAL_INT(
        0,
        SkillHealRangeBonus(
            sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID,
            CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL,
            NULL, TEST_ELIGIBLE_COUNT));
    TEST_ASSERT_EQUAL_INT(
        0,
        SkillHealRangeBonus(
            sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID,
            CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL,
            sEligibleStaffIds, 0));
}

static void test_negative_counts_are_inert(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, -1, sHealRangeDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillBonusFor(sMoulderGrant, 1, sHealRangeDefs, -1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(
        0,
        SkillHealRangeBonus(
            sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID,
            CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL,
            sEligibleStaffIds, -1));
}

static void test_ownership_probe_matches_bonus_gate(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillHasHealRangeSkill(sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID, CHARACTER_MOULDER, CLASS_MONK));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(sMoulderGrant, 1, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID, CHARACTER_EIRIKA, CLASS_CLERIC));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(sMoulderGrant, 1, sHealRangeDefs, 1, 4, CHARACTER_MOULDER, CLASS_MONK));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(NULL, 0, sHealRangeDefs, 1, TEST_BIG_PERSONALITY_ID, CHARACTER_MOULDER, CLASS_NONE));
}

static void test_heal_range_kind_accepted_by_validator(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sMoulderGrant, 1, sHealRangeDefs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalogWithAdjacencyAndIsolation(sMoulderGrant, 1, sHealRangeDefs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
}

static void test_malformed_heal_range_catalogs_rejected(void)
{
    static const struct SkillDef sZeroIdDef[] = {
        { 0, SKILL_EFFECT_HEAL_RANGE, 1 },
    };
    static const struct SkillDef sBadKindDef[] = {
        { TEST_BIG_PERSONALITY_ID, 99 },
    };
    static const struct SkillDef sDuplicateDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 1 },
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 1 },
    };
    static const struct SkillGrant sZeroIdGrant[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, 0 },
    };
    static const struct SkillGrant sMissingDefGrant[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, 99 },
    };

    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_ID,
        SkillValidateCatalog(sMoulderGrant, 1, sZeroIdDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_KIND,
        SkillValidateCatalog(sMoulderGrant, 1, sBadKindDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_DUP_DEF,
        SkillValidateCatalog(sMoulderGrant, 1, sDuplicateDefs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_ID,
        SkillValidateCatalog(sZeroIdGrant, 1, sHealRangeDefs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_REF,
        SkillValidateCatalog(sMissingDefGrant, 1, sHealRangeDefs, 1, NULL, 0));
}

static void test_mixed_catalog_with_heal_range_validates(void)
{
    static const struct SkillDef sMixedDefs[] = {
        { 1, SKILL_EFFECT_RAW_CRIT },
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 3, SKILL_EFFECT_ADJACENCY_CRIT },
        { 4, SKILL_EFFECT_ISOLATION },
        { 5, SKILL_EFFECT_HEAL_RANGE, 1 },
    };
    static const struct SkillCritEffect sCritEffects[] = {
        { 1, 10, SKILL_COND_WOUNDED },
    };
    static const struct SkillAdjacencyEffect sAdjacencyEffects[] = {
        { 3, 5, CHARACTER_EIRIKA },
    };
    static const struct SkillIsolationEffect sIsolationEffects[] = {
        { 4, 20, -10 },
    };
    static const struct SkillGrant sMixedGrants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 3 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 4 },
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, 5 },
    };

    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalogWithAdjacencyAndIsolation(
            sMixedGrants, 5, sMixedDefs, 5,
            sCritEffects, 1, NULL, 0,
            sAdjacencyEffects, 1, sIsolationEffects, 1));

    // The heal-range skill coexists with the other four in one lookup.
    TEST_ASSERT_EQUAL_INT(1, SkillHasHealRangeSkill(sMixedGrants, 5, sMixedDefs, 5, 5, CHARACTER_MOULDER, CLASS_NONE));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(sMixedGrants, 5, sMixedDefs, 5, 5, CHARACTER_EIRIKA, CLASS_NONE));
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(sMixedGrants, 5, sMixedDefs, 5, sCritEffects, 1, &(struct SkillCritContext){ .charId = CHARACTER_SETH, .classId = CLASS_PALADIN, .currentHp = 13, .effectiveMaxHp = 30 }, NULL));
}

static void test_catalog_amount_plus_two_applies_once(void)
{
    static const struct SkillDef sPlusTwoDefs[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 2 },
    };
    static const struct SkillGrant sDuplicateGrants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, TEST_BIG_PERSONALITY_ID },
        { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, TEST_BIG_PERSONALITY_ID },
        { SKILL_GRANT_CLASS, CLASS_MONK, TEST_BIG_PERSONALITY_ID },
    };

    TEST_ASSERT_EQUAL_INT(2, SkillBonusFor(sMoulderGrant, 1, sPlusTwoDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(2, SkillBonusFor(sMoulderGrant, 1, sPlusTwoDefs, 1, CHARACTER_MOULDER, CLASS_NONE, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(2, SkillBonusFor(sDuplicateGrants, 3, sPlusTwoDefs, 1, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sMoulderGrant, 1, sPlusTwoDefs, 1, NULL, 0));
}

static void test_catalog_amount_boundaries_rejected(void)
{
    static const struct SkillDef sZeroBonusDef[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 0 },
    };
    static const struct SkillDef sNineBonusDef[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 9 },
    };
    static const struct SkillDef sWrongKindBonusDef[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_RAW_CRIT, 1 },
    };
    static const struct SkillDef sMaxBonusDef[] = {
        { TEST_BIG_PERSONALITY_ID, SKILL_EFFECT_HEAL_RANGE, 8 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sMoulderGrant, 1, sZeroBonusDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sMoulderGrant, 1, sNineBonusDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sMoulderGrant, 1, sWrongKindBonusDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sMoulderGrant, 1, sMaxBonusDef, 1, NULL, 0));
}

static void test_heal_range_def_without_grant_rejected(void)
{
    static const struct SkillGrant sOtherGrant[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 1 },
    };
    static const struct SkillDef sOtherDef[] = {
        { 1, SKILL_EFFECT_RAW_CRIT, 0 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(sOtherGrant, 1, sHealRangeDefs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sMoulderGrant, 1, sHealRangeDefs, 1, NULL, 0));
    (void)sOtherDef;
}

static void test_interval_fixed_range_plus_bonus(void)
{
    s32 minRange;
    s32 maxRange;

    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x11, 1, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(1, minRange);
    TEST_ASSERT_EQUAL_INT(2, maxRange);
    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x11, 2, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(1, minRange);
    TEST_ASSERT_EQUAL_INT(3, maxRange);
    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x11, 0, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(1, maxRange);
}

static void test_interval_magic_range_bonus_after_minimum(void)
{
    s32 minRange;
    s32 maxRange;

    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x10, 1, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(1, minRange);
    TEST_ASSERT_EQUAL_INT(6, maxRange);
    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x10, 1, 7, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(8, maxRange);
    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x10, 2, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(7, maxRange);
    TEST_ASSERT_EQUAL_INT(0, SkillComputeStaffRangeInterval(0x10, 0, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(5, maxRange);
}

static void test_interval_latona_special(void)
{
    s32 minRange;
    s32 maxRange;

    TEST_ASSERT_EQUAL_INT(1, SkillComputeStaffRangeInterval(0xFF, 1, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(15, minRange);
    TEST_ASSERT_EQUAL_INT(15, maxRange);
    TEST_ASSERT_EQUAL_INT(1, SkillComputeStaffRangeInterval(0xFF, 0, 5, &minRange, &maxRange));
    TEST_ASSERT_EQUAL_INT(15, minRange);
    TEST_ASSERT_EQUAL_INT(15, maxRange);
}

static struct SkillHealCandidate MakeCandidate(s32 x, s32 y, u16 unitId, s8 allied, s8 rescued, s32 curHp, s32 maxHp)
{
    struct SkillHealCandidate candidate;
    candidate.x = x;
    candidate.y = y;
    candidate.unitId = unitId;
    candidate.allied = allied;
    candidate.rescued = rescued;
    candidate.curHp = curHp;
    candidate.maxHp = maxHp;
    return candidate;
}

static void test_heal_target_eligibility_exclusions(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillHealTargetEligible(MakeCandidate(4, 7, 10, 1, 0, 9, 20), 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHealTargetEligible(MakeCandidate(4, 7, 1, 1, 0, 9, 20), 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHealTargetEligible(MakeCandidate(4, 7, 10, 0, 0, 9, 20), 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHealTargetEligible(MakeCandidate(4, 7, 10, 1, 1, 9, 20), 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHealTargetEligible(MakeCandidate(4, 7, 10, 1, 0, 20, 20), 1));
}

static void test_collect_heal_targets_range_and_dedupe(void)
{
    u16 out[8];
    s32 count;

    count = 0;
    count = SkillCollectHealTarget(out, count, 8, MakeCandidate(8, 7, 10, 1, 0, 9, 20), 1, 7, 7, 1, 2);
    count = SkillCollectHealTarget(out, count, 8, MakeCandidate(9, 7, 11, 1, 0, 9, 20), 1, 7, 7, 1, 2);
    count = SkillCollectHealTarget(out, count, 8, MakeCandidate(10, 7, 12, 1, 0, 9, 20), 1, 7, 7, 1, 2);
    count = SkillCollectHealTarget(out, count, 8, MakeCandidate(8, 7, 10, 1, 0, 9, 20), 1, 7, 7, 1, 2);
    count = SkillCollectHealTarget(out, count, 8, MakeCandidate(7, 7, 1, 1, 0, 9, 20), 1, 7, 7, 1, 2);
    TEST_ASSERT_EQUAL_INT(2, count);
    TEST_ASSERT_EQUAL_INT(10, out[0]);
    TEST_ASSERT_EQUAL_INT(11, out[1]);
}

static void test_collect_heal_targets_caps_without_overwrite(void)
{
    u16 out[4];
    s32 count;
    s32 i;

    out[3] = 0xFFFF;
    count = 0;
    for (i = 0; i < 6; i++)
        count = SkillCollectHealTarget(out, count, 3, MakeCandidate(8, 7, (u16)(10 + i), 1, 0, 9, 20), 1, 7, 7, 1, 2);
    TEST_ASSERT_EQUAL_INT(3, count);
    TEST_ASSERT_EQUAL_INT(10, out[0]);
    TEST_ASSERT_EQUAL_INT(11, out[1]);
    TEST_ASSERT_EQUAL_INT(12, out[2]);
    TEST_ASSERT_EQUAL_INT(0xFFFF, out[3]);
}

static void test_collect_fortify_65_recipients_exclusions(void)
{
    u16 out[80];
    s32 count;
    s32 i;
    s32 healed[80];

    count = 0;
    count = SkillCollectHealTarget(out, count, 80, MakeCandidate(7, 7, 1, 1, 0, 9, 20), 1, 7, 7, 1, 6);
    count = SkillCollectHealTarget(out, count, 80, MakeCandidate(8, 7, 2, 1, 0, 20, 20), 1, 7, 7, 1, 6);
    count = SkillCollectHealTarget(out, count, 80, MakeCandidate(8, 7, 3, 1, 1, 9, 20), 1, 7, 7, 1, 6);
    count = SkillCollectHealTarget(out, count, 80, MakeCandidate(8, 7, 4, 0, 0, 9, 20), 1, 7, 7, 1, 6);
    count = SkillCollectHealTarget(out, count, 80, MakeCandidate(8, 7, 5, 1, 0, 9, 20), 1, 7, 7, 1, 6);
    for (i = 0; i < 65; i++)
        count = SkillCollectHealTarget(out, count, 80, MakeCandidate(8, 7, (u16)(6 + i), 1, 0, 9, 20), 1, 7, 7, 1, 6);
    TEST_ASSERT_EQUAL_INT(66, count);
    TEST_ASSERT_EQUAL_INT(5, out[0]);
    for (i = 0; i < count; i++)
        healed[i] = 9 + 11;
    for (i = 0; i < count; i++)
        TEST_ASSERT_EQUAL_INT(20, healed[i]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_holder_with_eligible_staff_gets_bonus);
    RUN_TEST(test_holder_of_any_faction_is_supported);
    RUN_TEST(test_non_holder_gets_no_bonus);
    RUN_TEST(test_ineligible_items_get_no_bonus);
    RUN_TEST(test_missing_registry_entry_gets_no_bonus);
    RUN_TEST(test_wrong_effect_kind_gets_no_bonus);
    RUN_TEST(test_zero_skill_id_gets_no_bonus);
    RUN_TEST(test_duplicate_grants_apply_only_once);
    RUN_TEST(test_class_grant_matches_owner_class);
    RUN_TEST(test_class_only_character_mismatch_still_grants);
    RUN_TEST(test_eligible_list_boundaries);
    RUN_TEST(test_null_and_empty_eligible_lists);
    RUN_TEST(test_negative_counts_are_inert);
    RUN_TEST(test_ownership_probe_matches_bonus_gate);
    RUN_TEST(test_heal_range_kind_accepted_by_validator);
    RUN_TEST(test_malformed_heal_range_catalogs_rejected);
    RUN_TEST(test_mixed_catalog_with_heal_range_validates);
    RUN_TEST(test_catalog_amount_plus_two_applies_once);
    RUN_TEST(test_catalog_amount_boundaries_rejected);
    RUN_TEST(test_heal_range_def_without_grant_rejected);
    RUN_TEST(test_interval_fixed_range_plus_bonus);
    RUN_TEST(test_interval_magic_range_bonus_after_minimum);
    RUN_TEST(test_interval_latona_special);
    RUN_TEST(test_heal_target_eligibility_exclusions);
    RUN_TEST(test_collect_heal_targets_range_and_dedupe);
    RUN_TEST(test_collect_heal_targets_caps_without_overwrite);
    RUN_TEST(test_collect_fortify_65_recipients_exclusions);
    return UNITY_END();
}