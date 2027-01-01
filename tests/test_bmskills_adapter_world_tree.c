#define WORLD_TREE_TEST_HACK

#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sCaster;
static int sCalls;
static int sChance;
static int sValue;

static s8 Roll(int chance)
{
    sCalls++;
    sChance = chance;
    return sValue < chance;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_EIRIKA_LORD, 4, 4, 10, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_PALADIN, 4, 5, 24, 30, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memset(&sCaster, 0, sizeof(sCaster));
    sCaster.weapon = sCaster.weaponBefore = gActiveUnit->items[4] = (1 << 8) | ITEM_STAFF_HEAL;
    sCaster.weaponSlotIndex = 4;
    sCaster.unit = *gActiveUnit;
    sCaster.unit.skl = 15;
    sCaster.canCounter = TRUE;
    sCaster.weaponAttributes = IA_STAFF;
    sCalls = sValue = sChance = 0;
}

void tearDown(void)
{
}

static void test_uses_one_effective_skill_roll_at_last_use(void)
{
    struct BattleUnit copy = sCaster;

    TEST_ASSERT_EQUAL_INT(67, SKILL_WORLD_TREE);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    sValue = 14;
    TEST_ASSERT_TRUE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(1, sCalls);
    TEST_ASSERT_EQUAL_INT(15, sChance);
    sValue = 15;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    TEST_ASSERT_EQUAL_MEMORY(&copy, &sCaster, sizeof(copy));
}

static void test_all_consumable_staves_and_percent_boundaries(void)
{
    int items[] = { ITEM_STAFF_HEAL, ITEM_STAFF_MEND, ITEM_STAFF_RECOVER, ITEM_STAFF_PHYSIC,
        ITEM_STAFF_FORTIFY, ITEM_STAFF_LATONA, ITEM_STAFF_RESTORE, ITEM_STAFF_SILENCE, ITEM_STAFF_SLEEP,
        ITEM_STAFF_BERSERK, ITEM_STAFF_RESCUE, ITEM_STAFF_WARP, ITEM_STAFF_UNLOCK, ITEM_STAFF_TORCH,
        ITEM_STAFF_REPAIR, ITEM_STAFF_BARRIER };
    int i;

    sCaster.unit.skl = 0;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(0, sCalls);

    sCaster.unit.skl = 110;
    sValue = 99;
    for (i = 0; i < (int)ARRAY_COUNT(items); i++)
    {
        sCaster.weapon = sCaster.weaponBefore = gActiveUnit->items[4] = sCaster.unit.items[4]
            = (5 << 8) | items[i];
        TEST_ASSERT_TRUE(SkillWorldTreeSavesUse(&sCaster, Roll));
        TEST_ASSERT_EQUAL_INT(100, sChance);
        TEST_ASSERT_EQUAL_INT(i + 1, sCalls);
    }
}

static void test_nonstaff_unbreakable_and_nonholder_do_not_roll(void)
{
    sCaster.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.weaponAttributes = IA_STAFF | IA_UNBREAKABLE;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.weaponAttributes = IA_STAFF;
    sCaster.canCounter = FALSE;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.canCounter = TRUE;
    sClassData[1].number = CLASS_PALADIN;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_invalid_or_stale_equipment_does_not_roll(void)
{
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(NULL, Roll));
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, NULL));
    sCaster.weaponSlotIndex = 5;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.weaponSlotIndex = 4;
    gActiveUnit->items[4] = 0;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    gActiveUnit->items[4] = sCaster.weapon;
    sCaster.unit.items[4] = 0;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.unit.items[4] = sCaster.weapon;
    sCaster.weaponBefore--;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    sCaster.weaponBefore = sCaster.weapon;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    gBmSt.gameStateBits = 0;
    gActiveUnit->state = US_RESCUED;
    TEST_ASSERT_FALSE(SkillWorldTreeSavesUse(&sCaster, Roll));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_uses_one_effective_skill_roll_at_last_use);
    RUN_TEST(test_all_consumable_staves_and_percent_boundaries);
    RUN_TEST(test_nonstaff_unbreakable_and_nonholder_do_not_roll);
    RUN_TEST(test_invalid_or_stale_equipment_does_not_roll);
    return UNITY_END();
}
