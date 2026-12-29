#include "unity.h"
#include "engine_mechanics/skill_condition.h"

void setUp(void) {}
void tearDown(void) {}

static const struct SkillGrant sGrants[] =
{
    { SKILL_GRANT_CHARACTER, 11, 31 },
    { SKILL_GRANT_CLASS, 4, 31 },
};

static const struct SkillDef sDef = { 31, SKILL_EFFECT_INITIATOR_AVOID, 0 };

static enum SkillCatalogError Validate(const struct SkillInitiatorEffect * effects, s32 count)
{
    return SkillValidateFullCatalog(sGrants, 2, &sDef, 1,
        NULL, 0, NULL, 0, NULL, 0, NULL, 0, effects, count);
}

static void test_configured_penalty_applies_once_per_matching_skill(void)
{
    struct SkillInitiatorEffect effect = { 31, -4 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, Validate(&effect, 1));
    TEST_ASSERT_EQUAL_INT(18, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, &effect, 1, 11, 2, 22));
    TEST_ASSERT_EQUAL_INT(18, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, &effect, 1, 12, 4, 22));
    TEST_ASSERT_EQUAL_INT(18, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, &effect, 1, 11, 4, 22));
    TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, &effect, 1, 12, 2, 22));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, &effect, 1, 11, 4, 3));
}

static void test_invalid_effects_fail_validation_and_cannot_lower_avoid(void)
{
    static const struct SkillInitiatorEffect effects[] =
    {
        { 0, -4 }, { 32, -4 }, { 31, 0 }, { 31, 4 }, { 31, -4 }, { 31, -4 },
    };
    int i;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, Validate(NULL, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, Validate(effects, -1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, Validate(NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, Validate(effects, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, Validate(effects + 1, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, Validate(effects + 2, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, Validate(effects + 3, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, Validate(effects + 4, 2));
    for (i = 0; i < 4; i++)
        TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, effects + i, 1, 11, 4, 22));
    TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, effects + 4, 2, 11, 4, 22));
    TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, &sDef, 1, NULL, 1, 11, 4, 22));
}

static void test_duplicate_definitions_never_apply_even_when_the_first_matches(void)
{
    static const struct SkillDef pairs[][2] =
    {
        { { 31, SKILL_EFFECT_INITIATOR_AVOID, 0 }, { 31, SKILL_EFFECT_INITIATOR_AVOID, 0 } },
        { { 31, SKILL_EFFECT_INITIATOR_AVOID, 0 }, { 31, SKILL_EFFECT_HEAL_RANGE, 1 } },
        { { 31, SKILL_EFFECT_HEAL_RANGE, 1 }, { 31, SKILL_EFFECT_INITIATOR_AVOID, 0 } },
    };
    struct SkillInitiatorEffect effect = { 31, -4 };
    unsigned i;

    for (i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateFullCatalog(
            sGrants, 2, pairs[i], 2, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &effect, 1));
        TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(
            sGrants, 2, pairs[i], 2, &effect, 1, 11, 4, 22));
    }
}

static void test_inconsistent_definitions_rejected(void)
{
    struct SkillDef defs[] = { {31, SKILL_EFFECT_HEAL_RANGE, 1}, {31, SKILL_EFFECT_INITIATOR_AVOID, 1} };
    struct SkillInitiatorEffect effect = { 31, -4 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalog(
        sGrants, 2, defs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &effect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalog(
        sGrants, 2, defs + 1, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &effect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalog(
        NULL, 0, &sDef, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, &effect, 1));
    TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, defs, 1, &effect, 1, 11, 4, 22));
    TEST_ASSERT_EQUAL_INT(22, SkillInitiatorTargetAvoid(sGrants, 2, defs + 1, 1, &effect, 1, 11, 4, 22));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_configured_penalty_applies_once_per_matching_skill);
    RUN_TEST(test_invalid_effects_fail_validation_and_cannot_lower_avoid);
    RUN_TEST(test_duplicate_definitions_never_apply_even_when_the_first_matches);
    RUN_TEST(test_inconsistent_definitions_rejected);
    return UNITY_END();
}
