#include "unity.h"
#include "engine_mechanics/skill_adjacency.h"

void setUp(void) {}
void tearDown(void) {}

static void test_pair_requires_mutual_adjacency_inside_the_owners_range(void)
{
    struct SkillAllyPosition allies[] = { { 2, 5, 4, 0 }, { 3, 5, 5, 0 } };

    TEST_ASSERT_TRUE(SkillHasAdjacentAllyPair(1, 4, 4, 2, allies, 2));
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 4, 4, 1, allies, 2));
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 3, 4, 2, allies, 2));
    TEST_ASSERT_TRUE(SkillHasAdjacentAllyPair(1, 3, 4, 3, allies, 2));
    allies[1].x = 4;
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 4, 4, 2, allies, 2));
    allies[1].y = 4;
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 4, 4, 2, allies, 2));
}

static void test_only_distinct_non_owner_slots_of_the_same_faction_form_a_pair(void)
{
    static const u8 invalid[] = { 0, 0xFF, 1, 2, 0x41, 0x81 };
    struct SkillAllyPosition allies[] = { { 2, 0, 1, 0 }, { 3, 0, 2, 0 } };
    unsigned i;

    for (i = 0; i < sizeof(invalid); i++)
    {
        allies[1].depId = invalid[i];
        TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 0, 0, 2, allies, 2));
    }
}

static void test_red_owner_finds_a_later_pair_at_the_map_edge(void)
{
    static const struct SkillAllyPosition allies[] = { { 3, 0, 2, 0 }, { 0x82, 0, 1, 0 }, { 0x83, 1, 1, 0 } };

    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(0x81, 0, 0, 2, allies, 2));
    TEST_ASSERT_TRUE(SkillHasAdjacentAllyPair(0x81, 0, 0, 2, allies, 3));
}

static void test_invalid_inputs_and_off_map_positions_are_inert(void)
{
    struct SkillAllyPosition allies[] = { { 2, 0, 1, 0 }, { 3, 0, 2, 0 } };

    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(0, 0, 0, 2, allies, 2));
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, -1, 1, 2, allies, 2));
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 0, 0, 2, NULL, 2));
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 0, 0, 2, allies, 1));
    allies[1].x = -1;
    allies[1].y = 1;
    TEST_ASSERT_FALSE(SkillHasAdjacentAllyPair(1, 0, 0, 2, allies, 2));
}

static void test_guard_validation_rejects_invalid_parameters_and_duplicate_ids(void)
{
    static const struct SkillDef defs[] =
    {
        { 31, SKILL_EFFECT_FEMALE_PAIR_GUARD, 0 },
        { 31, SKILL_EFFECT_FEMALE_PAIR_GUARD, 1 },
    };
    static const struct SkillPairGuardEffect guards[] =
    {
        { 0, 2, 2 }, { 32, 2, 2 }, { 31, 1, 2 }, { 31, 2, 0 }, { 31, 2, 2 }, { 31, 3, 5 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairGuards(NULL, 1, guards, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairGuards(defs, 1, NULL, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairGuards(defs, 1, guards, -1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidatePairGuards(defs, 1, guards, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairGuards(defs, 1, guards + 1, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairGuards(defs, 1, guards + 2, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairGuards(defs, 1, guards + 3, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairGuards(defs + 1, 1, guards + 4, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidatePairGuards(defs, 2, guards + 4, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidatePairGuards(defs, 1, guards + 4, 2));
}

static void test_guard_requires_matching_definition_grant_and_effect(void)
{
    const struct SkillGrant grant = { SKILL_GRANT_CLASS, 4, 31 };
    struct SkillDef def = { 31, SKILL_EFFECT_FEMALE_PAIR_GUARD, 0 };
    const struct SkillPairGuardEffect guard = { 31, 2, 2 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        &grant, 1, &def, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &guard, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairGuards(
        NULL, 0, &def, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &guard, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairGuards(&def, 1, NULL, 0));
    def.effectKind = SKILL_EFFECT_INITIATOR_AVOID;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairGuards(&def, 1, &guard, 1));
}

static void test_mixed_pair_requires_exactly_one_female_flag(void)
{
    struct SkillAllyPosition allies[] = { { 2, 5, 4, 0 }, { 3, 5, 5, 1 } };

    TEST_ASSERT_TRUE(SkillHasMixedAllyPair(1, 4, 4, 2, allies, 2));
    TEST_ASSERT_TRUE(SkillHasAdjacentAllyPair(1, 4, 4, 2, allies, 2));
    TEST_ASSERT_FALSE(SkillHasFemaleAllyPair(1, 4, 4, 2, allies, 2));
    allies[0].isFemale = 1;
    TEST_ASSERT_FALSE(SkillHasMixedAllyPair(1, 4, 4, 2, allies, 2));
    TEST_ASSERT_TRUE(SkillHasFemaleAllyPair(1, 4, 4, 2, allies, 2));
    allies[0].isFemale = 0;
    allies[1].isFemale = 0;
    TEST_ASSERT_FALSE(SkillHasMixedAllyPair(1, 4, 4, 2, allies, 2));
    allies[0].isFemale = 2;
    TEST_ASSERT_TRUE(SkillHasMixedAllyPair(1, 4, 4, 2, allies, 2));
}

static void test_attack_validation_rejects_invalid_parameters_and_duplicate_ids(void)
{
    static const struct SkillDef defs[] = {
        { 31, SKILL_EFFECT_MIXED_PAIR_ATTACK, 0 },
        { 31, SKILL_EFFECT_MIXED_PAIR_ATTACK, 0 },
    };
    static const struct SkillPairAttackEffect attacks[] = {
        { 0, 2, 2 }, { 32, 2, 2 }, { 31, 1, 2 }, { 31, 2, 0 },
        { 31, 2, 2 }, { 31, 2, 2 }, { 31, 3, 5 },
    };
    struct SkillDef def = { 31, SKILL_EFFECT_MIXED_PAIR_ATTACK, 0 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairAttacks(NULL, 1, attacks, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairAttacks(defs, 1, NULL, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidatePairAttacks(defs, 1, attacks, -1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidatePairAttacks(defs, 1, attacks, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairAttacks(defs, 1, attacks + 1, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairAttacks(defs, 1, attacks + 2, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairAttacks(defs, 1, attacks + 3, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidatePairAttacks(defs, 2, attacks + 4, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidatePairAttacks(defs, 1, attacks + 4, 2));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairAttacks(&def, 1, NULL, 0));
    def.effectKind = SKILL_EFFECT_INITIATOR_AVOID;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidatePairAttacks(&def, 1, attacks + 4, 1));
    def.effectKind = SKILL_EFFECT_MIXED_PAIR_ATTACK;
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidatePairAttacks(&def, 1, attacks + 4, 1));
}

static void test_attack_requires_matching_definition_and_grant(void)
{
    const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, 4, 31 };
    const struct SkillDef def = { 31, SKILL_EFFECT_MIXED_PAIR_ATTACK, 0 };
    const struct SkillPairAttackEffect attack = { 31, 2, 2 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        &grant, 1, &def, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0, &attack, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairEffectsAndAura(
        NULL, 0, &def, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0, &attack, 1, NULL, 0));
}

static void CheckBadPairGrant(u16 skillId, u8 source, u16 ownerId, enum SkillCatalogError expected)
{
    static const struct SkillDef defs[] =
    {
        { 31, SKILL_EFFECT_MIXED_PAIR_ATTACK, 0 },
        { 32, SKILL_EFFECT_FEMALE_PAIR_GUARD, 0 },
    };
    static const struct SkillPairAttackEffect attack = { 31, 2, 2 };
    static const struct SkillPairGuardEffect guard = { 32, 2, 2 };
    const struct SkillGrant bad = { source, ownerId, skillId };
    const struct SkillGrant good = { SKILL_GRANT_CHARACTER, 1, skillId == 31 ? 32 : 31 };
    const struct SkillGrant grants[] = { bad, good, bad };
    int i;

    for (i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL_INT(expected, SkillValidateFullCatalogWithPairEffectsAndAura(
            grants + i, 2, defs, 2, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
            &guard, 1, &attack, 1, NULL, 0));
    }
}

static void test_pair_catalog_rejects_invalid_grant_sources_in_either_order(void)
{
    CheckBadPairGrant(31, 254, 1, SKILL_CATALOG_BAD_CONFIG);
    CheckBadPairGrant(32, 254, 1, SKILL_CATALOG_BAD_CONFIG);
}

static void test_pair_catalog_rejects_invalid_grant_owners_in_either_order(void)
{
    CheckBadPairGrant(31, SKILL_GRANT_CLASS, 0, SKILL_CATALOG_BAD_ID);
    CheckBadPairGrant(31, SKILL_GRANT_CHARACTER, 0x100, SKILL_CATALOG_BAD_ID);
    CheckBadPairGrant(32, SKILL_GRANT_CLASS, 0, SKILL_CATALOG_BAD_ID);
    CheckBadPairGrant(32, SKILL_GRANT_CHARACTER, 0x100, SKILL_CATALOG_BAD_ID);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pair_requires_mutual_adjacency_inside_the_owners_range);
    RUN_TEST(test_only_distinct_non_owner_slots_of_the_same_faction_form_a_pair);
    RUN_TEST(test_red_owner_finds_a_later_pair_at_the_map_edge);
    RUN_TEST(test_invalid_inputs_and_off_map_positions_are_inert);
    RUN_TEST(test_guard_validation_rejects_invalid_parameters_and_duplicate_ids);
    RUN_TEST(test_guard_requires_matching_definition_grant_and_effect);
    RUN_TEST(test_mixed_pair_requires_exactly_one_female_flag);
    RUN_TEST(test_attack_validation_rejects_invalid_parameters_and_duplicate_ids);
    RUN_TEST(test_attack_requires_matching_definition_and_grant);
    RUN_TEST(test_pair_catalog_rejects_invalid_grant_sources_in_either_order);
    RUN_TEST(test_pair_catalog_rejects_invalid_grant_owners_in_either_order);
    return UNITY_END();
}
