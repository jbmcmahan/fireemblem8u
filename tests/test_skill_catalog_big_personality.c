#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_heal_range.h"
#include "constants/characters.h"
#include "constants/classes.h"
#include "constants/items.h"

#include "skill_grants_catalog_big_personality.h"
#include "fixtures/skill_grants_catalog_mixed_full.h"

void setUp(void) {}
void tearDown(void) {}

static void test_big_personality_catalog_configuration(void)
{
    TEST_ASSERT_EQUAL_INT(5, SKILL_BIG_PERSONALITY);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);

    TEST_ASSERT_EQUAL_INT(SKILL_BIG_PERSONALITY, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_HEAL_RANGE, sSkillDefs[0].effectKind);

    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_MOULDER, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_BIG_PERSONALITY, sSkillGrants[0].skillId);
}

static void test_big_personality_catalog_validates_without_extra_tables(void)
{
    // The heal-range kind carries its behavior in the registry entry itself;
    // no crit, phase, adjacency, or isolation table is required.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_big_personality_ownership_only_moulder(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_MOULDER, CLASS_MONK, SKILL_BIG_PERSONALITY));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_MOULDER, CLASS_NONE, SKILL_BIG_PERSONALITY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_BIG_PERSONALITY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_BIG_PERSONALITY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_MOULDER, CLASS_MONK, 4));
}

static void test_big_personality_eligible_staff_list_matches_adapter(void)
{
    // The catalog must not encode item ids; the pure rule receives them from
    // the caller. Verify the five eligible staff ids resolve through the
    // catalog grant and nothing else does.
    static const u16 eligible[] = {
        ITEM_STAFF_HEAL,
        ITEM_STAFF_MEND,
        ITEM_STAFF_RECOVER,
        ITEM_STAFF_PHYSIC,
        ITEM_STAFF_FORTIFY,
    };

    TEST_ASSERT_EQUAL_INT(1, SkillHealRangeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_HEAL, eligible, 5));
    TEST_ASSERT_EQUAL_INT(1, SkillHealRangeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_FORTIFY, eligible, 5));
    TEST_ASSERT_EQUAL_INT(0, SkillHealRangeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_MOULDER, CLASS_MONK, ITEM_STAFF_RESCUE, eligible, 5));
    TEST_ASSERT_EQUAL_INT(0, SkillHealRangeBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, ITEM_STAFF_HEAL, eligible, 5));
}

static void test_malformed_big_personality_catalogs_rejected(void)
{
    static const struct SkillDef zeroIdDef[] = { { 0, SKILL_EFFECT_HEAL_RANGE, 1 } };
    static const struct SkillDef badKindDef[] = { { SKILL_BIG_PERSONALITY, 99 } };
    static const struct SkillDef dupDefs[] = {
        { SKILL_BIG_PERSONALITY, SKILL_EFFECT_HEAL_RANGE, 1 },
        { SKILL_BIG_PERSONALITY, SKILL_EFFECT_HEAL_RANGE, 1 },
    };
    static const struct SkillGrant zeroIdGrant[] = { { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, 0 } };
    static const struct SkillGrant missingDefGrant[] = { { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, 99 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, zeroIdDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, badKindDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, dupDefs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        zeroIdGrant, 1, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        missingDefGrant, 1, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, NULL, 0));
}

static void test_mixed_full_catalog_contains_big_personality(void)
{
    s32 i;
    s8 foundDef = 0;
    s8 foundGrant = 0;

    TEST_ASSERT_EQUAL_INT(62, SKILL_MIXED_FULL_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(2, SKILL_MIXED_FULL_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_MIXED_FULL_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(3, SKILL_MIXED_FULL_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_MIXED_FULL_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(112, SKILL_MIXED_FULL_GRANTS_COUNT);

    for (i = 0; i < SKILL_MIXED_FULL_DEFS_COUNT; i++)
    {
        if (sMixedFullDefs[i].skillId == SKILL_BIG_PERSONALITY)
        {
            foundDef = sMixedFullDefs[i].effectKind == SKILL_EFFECT_HEAL_RANGE;
        }
    }

    for (i = 0; i < SKILL_MIXED_FULL_GRANTS_COUNT; i++)
    {
        if (sMixedFullGrants[i].skillId == SKILL_BIG_PERSONALITY
            && sMixedFullGrants[i].ownerId == CHARACTER_MOULDER
            && sMixedFullGrants[i].source == SKILL_GRANT_CHARACTER)
        {
            foundGrant = 1;
        }
    }

    TEST_ASSERT_EQUAL_INT(1, foundDef);
    TEST_ASSERT_EQUAL_INT(1, foundGrant);

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        sMixedFullCritEffects, SKILL_MIXED_FULL_CRIT_COUNT,
        sMixedFullPhaseEffects, SKILL_MIXED_FULL_PHASE_COUNT,
        sMixedFullAdjacencyEffects, SKILL_MIXED_FULL_ADJACENCY_COUNT,
        sMixedFullIsolationEffects, SKILL_MIXED_FULL_ISOLATION_COUNT,
        sMixedFullInitiatorEffects, SKILL_MIXED_FULL_INITIATOR_COUNT,
        sMixedFullPairGuardEffects, SKILL_MIXED_FULL_PAIR_GUARD_COUNT,
        sMixedFullPairAttackEffects, SKILL_MIXED_FULL_PAIR_ATTACK_COUNT,
        sMixedFullAuraEffects, SKILL_MIXED_FULL_AURA_COUNT));

    TEST_ASSERT_EQUAL_INT(1, SkillHasHealRangeSkill(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_MOULDER, CLASS_MONK));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(0, SkillHasHealRangeSkill(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        SKILL_BIG_PERSONALITY, CHARACTER_SETH, CLASS_PALADIN));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_big_personality_catalog_configuration);
    RUN_TEST(test_big_personality_catalog_validates_without_extra_tables);
    RUN_TEST(test_big_personality_ownership_only_moulder);
    RUN_TEST(test_big_personality_eligible_staff_list_matches_adapter);
    RUN_TEST(test_malformed_big_personality_catalogs_rejected);
    RUN_TEST(test_mixed_full_catalog_contains_big_personality);
    return UNITY_END();
}