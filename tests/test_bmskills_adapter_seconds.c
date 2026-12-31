#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static int sCalls;
static int sLuck;
static int sRN;

static s8 RollMeal(int chance)
{
    sCalls++;
    sLuck = chance;
    return sRN < chance;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 32, 40, 0);
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    gActiveUnit->items[0] = ITEM_SWORD_RAPIER | (10 << 8);
    gActiveUnit->items[1] = ITEM_PACKED_MEAL | (1 << 8);
    gActiveUnit->items[2] = ITEM_VULNERARY | (3 << 8);
    memset(&sActor, 0, sizeof(sActor));
    sActor.unit = *gActiveUnit;
    sActor.unit.lck = 17;
    sActor.hpInitial = 12;
    sActor.weaponSlotIndex = 1;
    sActor.unit.items[1] = 0;
    sCalls = sLuck = sRN = 0;
}

void tearDown(void) {}

static void checkMeal(int rolls, int replaces)
{
    struct BattleUnit actor;
    struct Unit original;

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&original, &sUnits[2], sizeof(original));
    SkillOnPackedMealConsumed(&actor, RollMeal);
    TEST_ASSERT_EQUAL_INT(rolls, sCalls);
    if (replaces)
    {
        TEST_ASSERT_EQUAL_HEX16(ITEM_PACKED_MEAL | (1 << 8), actor.unit.items[1]);
        actor.unit.items[1] = 0;
    }
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&original, &sUnits[2], sizeof(original));
    sCalls = 0;
}

static void test_seconds_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(28, SKILL_SECONDS);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_SECONDS, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_MEAL_REPLACEMENT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(1, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
}

static void test_one_roll_at_effective_luck(void)
{
    sRN = 16;
    checkMeal(1, 1);
    TEST_ASSERT_EQUAL_INT(17, sLuck);
    sRN = 17;
    checkMeal(1, 0);
    sActor.unit.lck = 0;
    checkMeal(0, 0);
    sActor.unit.lck = 100;
    checkMeal(0, 1);
    sCharacterData[2].number = CHARACTER_SETH;
    checkMeal(0, 0);
}

static void test_consumed_slot_in_full_inventory(void)
{
    sActor.unit.items[3] = sUnits[2].items[3] = ITEM_ELIXIR | (3 << 8);
    sActor.unit.items[4] = sUnits[2].items[4] = ITEM_VULNERARY | (1 << 8);
    checkMeal(1, 1);
    sActor.unit.items[1] = sUnits[2].items[1];
    checkMeal(0, 0);
    sActor.unit.items[1] = 0;
    sActor.weaponSlotIndex = 5;
    checkMeal(0, 0);
    sActor.weaponSlotIndex = 0xFF;
    checkMeal(0, 0);
}

static void test_excludes_other_items_and_no_healing(void)
{
    u16 meal = sUnits[2].items[1];

    sUnits[2].items[1] = ITEM_VULNERARY | (1 << 8);
    checkMeal(0, 0);
    sUnits[2].items[1] = ITEM_ELIXIR | (1 << 8);
    checkMeal(0, 0);
    sUnits[2].items[1] = ITEM_PACKED_MEAL | (2 << 8);
    checkMeal(0, 0);
    sUnits[2].items[1] = meal;
    sActor.hpInitial = 32;
    checkMeal(0, 0);
    sActor.hpInitial = 31;
    checkMeal(1, 1);
}

static void test_invalid_context_never_rolls(void)
{
    SkillOnPackedMealConsumed(NULL, RollMeal);
    SkillOnPackedMealConsumed(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(0, sCalls);
    TEST_ASSERT_EQUAL_INT(0, sActor.unit.items[1]);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    checkMeal(0, 0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    checkMeal(0, 0);
    gBmSt.gameStateBits = 0;
    gActiveUnitId = 3;
    checkMeal(0, 0);
    gActiveUnitId = 2;
    sUnits[2].state = US_RESCUED;
    checkMeal(0, 0);
    sUnits[2].state = 0;
    sActor.unit.pClassData = NULL;
    checkMeal(0, 0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_seconds_catalog);
    RUN_TEST(test_one_roll_at_effective_luck);
    RUN_TEST(test_consumed_slot_in_full_inventory);
    RUN_TEST(test_excludes_other_items_and_no_healing);
    RUN_TEST(test_invalid_context_never_rolls);
    return UNITY_END();
}
