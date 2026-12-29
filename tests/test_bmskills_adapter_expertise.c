#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static const s16 sPersonal[UNIT_GROWTH_COUNT] = { 70, 40, 60, 60, 30, 30, 60 };

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    sCharacterData[2].growthHP = 70;
    sCharacterData[2].growthPow = 40;
    sCharacterData[2].growthSkl = 60;
    sCharacterData[2].growthSpd = 60;
    sCharacterData[2].growthDef = 30;
    sCharacterData[2].growthRes = 30;
    sCharacterData[2].growthLck = 60;
    sClassData[2].growthHP = 90;
    sClassData[2].growthPow = 45;
    sClassData[2].growthSkl = 40;
    sClassData[2].growthSpd = 45;
    sClassData[2].growthDef = 15;
    sClassData[2].growthRes = 20;
    sClassData[2].growthLck = 40;
}

void tearDown(void) {}

static void test_catalog_grants_expertise_to_eirika_only(void)
{
    TEST_ASSERT_EQUAL_INT(14, SKILL_EXPERTISE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EXPERTISE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_CLASS_GROWTH, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sSkillGrants,
        SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, NULL, 0));
}

static void test_expertise_adds_one_copy_of_each_lord_growth(void)
{
    const s16 expected[UNIT_GROWTH_COUNT] = { 160, 85, 100, 105, 45, 50, 100 };
    struct Unit copy = sUnits[2];
    s16 rates[UNIT_GROWTH_COUNT];

    copy.state = US_HIDDEN | US_UNSELECTABLE;
    SkillGetLevelUpGrowths(&copy, rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(expected, rates, UNIT_GROWTH_COUNT);
    SkillGetLevelUpGrowths(&copy, rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(expected, rates, UNIT_GROWTH_COUNT);
    TEST_ASSERT_EQUAL_HEX32(US_HIDDEN | US_UNSELECTABLE, copy.state);
    TEST_ASSERT_EQUAL_INT(70, sCharacterData[2].growthHP);
    TEST_ASSERT_EQUAL_INT(90, sClassData[2].growthHP);
}

static void test_active_class_and_signed_rates_are_used_without_byte_overflow(void)
{
    const s16 expected[UNIT_GROWTH_COUNT] = { 355, 0, 0, 59, 30, 31, 187 };
    const struct ClassData other =
    {
        .number = CLASS_PALADIN,
        .growthHP = 100,
        .growthPow = -40,
        .growthSkl = -100,
        .growthSpd = -1,
        .growthRes = 1,
        .growthLck = 127,
    };
    s16 rates[UNIT_GROWTH_COUNT];

    sCharacterData[2].growthHP = 255;
    sUnits[2].pClassData = &other;
    SkillGetLevelUpGrowths(&sUnits[2], rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(expected, rates, UNIT_GROWTH_COUNT);
}

static void test_class_alone_and_link_arena_keep_personal_growths(void)
{
    s16 rates[UNIT_GROWTH_COUNT];

    sCharacterData[2].number = CHARACTER_SETH;
    SkillGetLevelUpGrowths(&sUnits[2], rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(sPersonal, rates, UNIT_GROWTH_COUNT);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    SkillGetLevelUpGrowths(&sUnits[2], rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(sPersonal, rates, UNIT_GROWTH_COUNT);
}

static void test_invalid_data_cannot_leak_previous_rates(void)
{
    const s16 zero[UNIT_GROWTH_COUNT] = { 0 };
    s16 rates[UNIT_GROWTH_COUNT];

    SkillGetLevelUpGrowths(&sUnits[2], NULL);
    sClassData[2].number = CLASS_NONE;
    SkillGetLevelUpGrowths(&sUnits[2], rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(sPersonal, rates, UNIT_GROWTH_COUNT);
    sUnits[2].pClassData = NULL;
    SkillGetLevelUpGrowths(&sUnits[2], rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(sPersonal, rates, UNIT_GROWTH_COUNT);
    SkillGetLevelUpGrowths(NULL, rates);
    TEST_ASSERT_EQUAL_INT16_ARRAY(zero, rates, UNIT_GROWTH_COUNT);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_grants_expertise_to_eirika_only);
    RUN_TEST(test_expertise_adds_one_copy_of_each_lord_growth);
    RUN_TEST(test_active_class_and_signed_rates_are_used_without_byte_overflow);
    RUN_TEST(test_class_alone_and_link_arena_keep_personal_growths);
    RUN_TEST(test_invalid_data_cannot_leak_previous_rates);
    return UNITY_END();
}
