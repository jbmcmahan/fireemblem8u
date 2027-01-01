#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sHolder;
static struct BattleUnit sFoe;
static struct BattleHit sHits[BATTLE_HIT_MAX];

static void Resolve(void)
{
    SkillApplyHobble(&sHolder, &sFoe, sHits, 1);
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    memset(&sHolder, 0, sizeof(sHolder));
    memset(&sFoe, 0, sizeof(sFoe));
    memset(sHits, 0, sizeof(sHits));
    sClassData[130].baseMov = 5;
    sHolder.unit = sUnits[2];
    sFoe.unit = sUnits[130];
    sHolder.hpInitial = 40;
    sFoe.hpInitial = 60;
    sHolder.weaponBefore = ITEM_KNIFE_IRON | (1 << 8);
    sHolder.weaponAttributes = IA_WEAPON | IA_KNIFE;
    sHits[0].info = BATTLE_HIT_INFO_BEGIN;
    sHits[1].info = BATTLE_HIT_INFO_END;
}

void tearDown(void)
{
}

static void test_last_knife_use_marks_battle_copy_and_preserves_other_effects(void)
{
    TEST_ASSERT_EQUAL_INT(49, SKILL_HOBBLE);
    TEST_ASSERT_EQUAL_INT(0xCF, ITEM_KNIFE_IRON);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(2, sSkillDefs[0].bonus);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());

    sFoe.unit.state = US_ENERGIZED | US_WAIT_DEFENSE;
    sFoe.unit.statusIndex = UNIT_STATUS_POISON;
    sHolder.unit.curHP = 18;
    sFoe.unit.curHP = 38;
    Resolve();
    Resolve();
    TEST_ASSERT_EQUAL_HEX32(US_HOBBLED | US_ENERGIZED | US_WAIT_DEFENSE, sFoe.unit.state);
    TEST_ASSERT_EQUAL_UINT8(UNIT_STATUS_POISON, sFoe.unit.statusIndex);
    TEST_ASSERT_EQUAL_INT(38, sFoe.unit.curHP);
    TEST_ASSERT_EQUAL_UINT32(0, sUnits[130].state);
    TEST_ASSERT_EQUAL_UINT32(0, sHolder.unit.state);

    sUnits[130].state = sFoe.unit.state;
    TEST_ASSERT_EQUAL_INT(3, UNIT_MOV(&sUnits[130]));
    TEST_ASSERT_EQUAL_INT(0, sUnits[130].movBonus);
    SkillExpireHobble(&sUnits[130]);
    TEST_ASSERT_EQUAL_HEX32(US_ENERGIZED | US_WAIT_DEFENSE, sUnits[130].state);
    TEST_ASSERT_EQUAL_INT(5, UNIT_MOV(&sUnits[130]));
}

static void test_movement_floor_and_permanent_bonuses(void)
{
    int mov;

    for (mov = 0; mov <= 15; mov++)
    {
        TEST_ASSERT_EQUAL_INT(mov, SkillAdjustedMovement(mov, US_GET_BEHIND_ME));
        TEST_ASSERT_EQUAL_INT(mov > 2 ? mov - 2 : 0, SkillAdjustedMovement(mov, US_HOBBLED));
    }
    sUnits[130].movBonus = 3;
    sUnits[130].state = US_HOBBLED;
    TEST_ASSERT_EQUAL_INT(6, UNIT_MOV(&sUnits[130]));
    TEST_ASSERT_EQUAL_INT(3, sUnits[130].movBonus);
    SkillExpireHobble(&sUnits[130]);
    TEST_ASSERT_EQUAL_INT(8, UNIT_MOV(&sUnits[130]));
}

static void test_chain_and_counter_cannot_apply_but_missed_initiation_counts(void)
{
    sHits[0].attributes = BATTLE_HIT_ATTR_CHAIN;
    Resolve();
    sHits[1].info = BATTLE_HIT_INFO_RETALIATION;
    SkillApplyHobble(&sHolder, &sFoe, sHits, 2);
    TEST_ASSERT_EQUAL_UINT32(0, sFoe.unit.state);
    sHits[1].info = 0;
    sHits[1].attributes = BATTLE_HIT_ATTR_MISS;
    SkillApplyHobble(&sHolder, &sFoe, sHits, 2);
    TEST_ASSERT_EQUAL_HEX32(US_HOBBLED, sFoe.unit.state);
}

static void test_zero_uses_nonknife_and_nonholder_are_inactive(void)
{
    sHolder.weaponBefore = ITEM_KNIFE_IRON;
    Resolve();
    sHolder.weaponBefore = ITEM_SWORD_IRON | (4 << 8);
    sHolder.weaponAttributes = IA_WEAPON;
    Resolve();
    sHolder.weaponBefore = ITEM_KNIFE_IRON | (2 << 8);
    sHolder.weaponAttributes = IA_WEAPON | IA_MAGIC | IA_KNIFE;
    Resolve();
    sHolder.weaponAttributes = IA_WEAPON | IA_KNIFE;
    sClassData[2].number = CLASS_PALADIN;
    Resolve();
    TEST_ASSERT_EQUAL_UINT32(0, sFoe.unit.state);
}

static void test_missing_or_invalid_attacks_do_nothing(void)
{
    SkillApplyHobble(NULL, &sFoe, sHits, 1);
    SkillApplyHobble(&sHolder, NULL, sHits, 1);
    SkillApplyHobble(&sHolder, &sFoe, NULL, 1);
    SkillApplyHobble(&sHolder, &sFoe, sHits, 0);
    SkillApplyHobble(&sHolder, &sFoe, sHits, BATTLE_HIT_MAX);
    sHits[0].info = BATTLE_HIT_INFO_END;
    Resolve();
    TEST_ASSERT_EQUAL_UINT32(0, sFoe.unit.state);
}

static void test_invalid_combatants_and_unavailable_targets(void)
{
    sFoe.unit.curHP = 0;
    Resolve();
    sFoe.unit.curHP = 45;
    sFoe.hpInitial--;
    Resolve();
    sFoe.hpInitial++;
    sUnits[130].state = US_RESCUED;
    Resolve();
    sUnits[130].state = US_HIDDEN;
    Resolve();
    sUnits[130].state = 0;
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    Resolve();
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    Resolve();
    gBmSt.gameStateBits = 0;
    sMapRows[5][5] = 0;
    Resolve();
    TEST_ASSERT_EQUAL_UINT32(0, sFoe.unit.state);
}

static void test_moved_initiator_can_apply_hobble(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    gActiveUnit->state = US_HIDDEN;
    sMapRows[5][4] = 0;
    sHolder.unit.xPos = 3;
    Resolve();
    TEST_ASSERT_EQUAL_HEX32(US_HOBBLED, sFoe.unit.state);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_last_knife_use_marks_battle_copy_and_preserves_other_effects);
    RUN_TEST(test_movement_floor_and_permanent_bonuses);
    RUN_TEST(test_chain_and_counter_cannot_apply_but_missed_initiation_counts);
    RUN_TEST(test_zero_uses_nonknife_and_nonholder_are_inactive);
    RUN_TEST(test_missing_or_invalid_attacks_do_nothing);
    RUN_TEST(test_invalid_combatants_and_unavailable_targets);
    RUN_TEST(test_moved_initiator_can_apply_hobble);
    return UNITY_END();
}
