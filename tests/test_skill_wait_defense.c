#include "unity.h"
#include "engine_mechanics/skill_heal_range.h"
#include "constants/classes.h"
#include "constants/items.h"
#include "constants/characters.h"
#include "constants/skill_ids.h"

void setUp(void) {}
void tearDown(void) {}

static void test_repeated_grants_count_once_and_distinct_defense_skills_stack(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CLASS, CLASS_CLERIC, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
    };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_DEFENSE, 4 },
        { 42, SKILL_EFFECT_WAIT_DEFENSE, 1 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(grants, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(grants, 3, defs, 2, CHARACTER_EIRIKA, CLASS_CLERIC, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitDefenseBonus(grants, 3, defs, 2, CHARACTER_SETH, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillWaitDefenseBonus(grants, 3, defs, 2, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
}

static void test_wait_defense_and_heal_range_only_use_their_own_bonus(void)
{
    static const u16 items[] = { ITEM_STAFF_HEAL };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_BIG_PERSONALITY },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_CONTEMPLATIVE },
    };
    static const struct SkillDef defs[] =
    {
        { SKILL_BIG_PERSONALITY, SKILL_EFFECT_HEAL_RANGE, 1 },
        { SKILL_CONTEMPLATIVE, SKILL_EFFECT_WAIT_DEFENSE, 2 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(2, SkillWaitDefenseBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(1, SkillHealRangeBonus(grants, 2, defs, 2, SKILL_BIG_PERSONALITY,
        CHARACTER_EIRIKA, CLASS_CLERIC, ITEM_STAFF_HEAL, items, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHealRangeBonus(grants, 2, defs, 2, SKILL_CONTEMPLATIVE,
        CHARACTER_EIRIKA, CLASS_CLERIC, ITEM_STAFF_HEAL, items, 1));
}

static void test_missing_and_invalid_defense_skills_are_inert(void)
{
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, 10, 41 };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_DEFENSE, 0 },
        { 41, SKILL_EFFECT_WAIT_DEFENSE, -1 },
        { 41, SKILL_EFFECT_WAIT_DEFENSE, 2 },
        { 41, SKILL_EFFECT_HEAL_RANGE, 1 },
        { 41, SKILL_EFFECT_WAIT_DEFENSE, 3 },
    };
    int i;

    TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(&grant, 1, NULL, 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(NULL, 1, &defs[2], 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, &defs[2], 1, NULL, 0));
    for (i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &defs[i], 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(&grant, 1, &defs[i], 1, 10, 12, 1));
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(&grant, 1, &defs[i + 2], 2, NULL, 0));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitDefenseBonus(&grant, 1, &defs[i + 2], 2, 10, 12, 1));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_repeated_grants_count_once_and_distinct_defense_skills_stack);
    RUN_TEST(test_wait_defense_and_heal_range_only_use_their_own_bonus);
    RUN_TEST(test_missing_and_invalid_defense_skills_are_inert);
    return UNITY_END();
}
