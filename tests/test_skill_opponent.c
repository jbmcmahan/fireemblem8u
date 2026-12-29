#include "unity.h"
#include "engine_mechanics/skill_condition.h"

void setUp(void) {}
void tearDown(void) {}

static const struct SkillGrant sGrants[] =
{
    { SKILL_GRANT_CHARACTER, 10, 21 },
    { SKILL_GRANT_CLASS, 12, 21 },
};

static const struct SkillDef sDef = { 21, SKILL_EFFECT_FOE_CRIT, 0 };
static const struct SkillCritEffect sEffect = { 21, -4, SKILL_COND_RECENT_OPPONENT };

static void test_repeat_uses_configured_value_and_deduplicates_grants(void)
{
    struct SkillCritContext self = { 10, 12, 12, 20 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sGrants, 2, &sDef, 1, &sEffect, 1));
    TEST_ASSERT_EQUAL_INT(16, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 10, 12, 1, 20));
    TEST_ASSERT_EQUAL_INT(16, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 10, 13, 1, 20));
    TEST_ASSERT_EQUAL_INT(16, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 11, 12, 1, 20));
    TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 11, 13, 1, 20));
    TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 10, 12, 0, 20));
    TEST_ASSERT_EQUAL_INT(0, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 10, 12, 1, 3));
    TEST_ASSERT_EQUAL_INT(0, SkillOpponentCrit(sGrants, 2, &sDef, 1, &sEffect, 1, 10, 12, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(sGrants, 2, &sDef, 1, &sEffect, 1, &self, NULL));
}

static void test_bad_crit_rules_are_rejected_and_inert(void)
{
    static const struct SkillCritEffect bad[] =
    {
        { 21, 0, SKILL_COND_RECENT_OPPONENT },
        { 21, 4, SKILL_COND_RECENT_OPPONENT },
        { 21, -4, SKILL_COND_ALWAYS },
        { 21, -4, SKILL_COND_WOUNDED },
        { 21, -4, 0xFF },
    };
    struct SkillDef self = { 21, SKILL_EFFECT_RAW_CRIT, 0 };
    struct SkillDef range = { 21, SKILL_EFFECT_FOE_CRIT, 1 };
    unsigned i;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sGrants, 2, &sDef, 1, &bad[i], 1));
        TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &sDef, 1, &bad[i], 1, 10, 12, 1, 20));
    }
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sGrants, 2, &self, 1, &sEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(sGrants, 2, &range, 1, &sEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(sGrants, 2, &sDef, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, &sDef, 1, &sEffect, 1));
    TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &self, 1, &sEffect, 1, 10, 12, 1, 20));
    TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &range, 1, &sEffect, 1, 10, 12, 1, 20));
    TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &sDef, 1, NULL, 1, 10, 12, 1, 20));
}

static void test_duplicate_tables_are_rejected_in_either_order(void)
{
    struct SkillDef defs[] = { sDef, { 21, SKILL_EFFECT_RAW_CRIT, 0 }, sDef };
    struct SkillCritEffect effects[] = { sEffect, { 21, 4, SKILL_COND_ALWAYS }, sEffect };
    int i;

    for (i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(sGrants, 2, &defs[i], 2, &sEffect, 1));
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalog(sGrants, 2, &sDef, 1, &effects[i], 2));
        TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &defs[i], 2, &sEffect, 1, 10, 12, 1, 20));
        TEST_ASSERT_EQUAL_INT(20, SkillOpponentCrit(sGrants, 2, &sDef, 1, &effects[i], 2, 10, 12, 1, 20));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_repeat_uses_configured_value_and_deduplicates_grants);
    RUN_TEST(test_bad_crit_rules_are_rejected_and_inert);
    RUN_TEST(test_duplicate_tables_are_rejected_in_either_order);
    return UNITY_END();
}
