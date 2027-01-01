#define REFORGE_TEST_HACK
#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit actor;
static struct BattleUnit target;

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    memset(&actor, 0, sizeof(actor));
    memset(&target, 0, sizeof(target));
    actor.unit = sUnits[2];
    target.unit = sUnits[130];
    actor.hpInitial = 40;
    target.hpInitial = 60;
    actor.canCounter = TRUE;
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.battleAttack = 16;
    target.battleDefense = 5;
    SetupUnit(131, CHARACTER_SETH, CLASS_EIRIKA_LORD, 6, 5, 11, 60, 0);
}

void tearDown(void)
{
}

static void test_pay_once_with_eleven_hp(void)
{
    TEST_ASSERT_TRUE(SkillBreakEnabled());
    TEST_ASSERT_TRUE(SkillTryBreak(&actor, &target, 11, 15));
    target.unit.curHP = 49;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_FALSE(target.unit.state & US_BROKEN);
    TEST_ASSERT_EQUAL_INT(1, sUnits[131].curHP);
    TEST_ASSERT_EQUAL_INT(49, target.unit.curHP);
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_EQUAL_INT(1, sUnits[131].curHP);
}

static void test_skip_low_hp_hidden_foes_and_dead_targets(void)
{
    target.unit.state |= US_BROKEN;
    sUnits[131].curHP = 10;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_TRUE(target.unit.state & US_BROKEN);
    TEST_ASSERT_EQUAL_INT(10, sUnits[131].curHP);
    sUnits[131].curHP = 11;
    sUnits[131].state |= US_HIDDEN;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_TRUE(target.unit.state & US_BROKEN);
    sUnits[131].state = 0;
    target.unit.curHP = 0;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_EQUAL_INT(11, sUnits[131].curHP);
    TEST_ASSERT_EQUAL_INT(40, sUnits[2].curHP);
}

static void test_exclude_diagonal_and_two_tiles_away(void)
{
    sUnits[131].state |= US_HIDDEN;
    SetupUnit(132, CHARACTER_SETH, CLASS_EIRIKA_LORD, 5, 3, 60, 60, 0);
    SetupUnit(133, CHARACTER_SETH, CLASS_EIRIKA_LORD, 6, 4, 60, 60, 0);
    target.unit.state |= US_BROKEN;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_TRUE(target.unit.state & US_BROKEN);
    TEST_ASSERT_EQUAL_INT(60, sUnits[132].curHP);
    TEST_ASSERT_EQUAL_INT(60, sUnits[133].curHP);
}

static void test_post_combat_adjacency_uses_landing_tile(void)
{
    SetupUnit(132, CHARACTER_SETH, CLASS_EIRIKA_LORD, 5, 3, 60, 60, 0);
    target.unit.state |= US_BROKEN;
    SkillApplyReforge(&target, 5, 4);
    TEST_ASSERT_EQUAL_INT(11, sUnits[131].curHP);
    TEST_ASSERT_EQUAL_INT(50, sUnits[132].curHP);
    TEST_ASSERT_FALSE(target.unit.state & US_BROKEN);
}

static void test_lowest_eligible_deployment_pays(void)
{
    SetupUnit(132, CHARACTER_SETH, CLASS_EIRIKA_LORD, 5, 4, 60, 60, 0);
    target.unit.state |= US_BROKEN;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_EQUAL_INT(1, sUnits[131].curHP);
    TEST_ASSERT_EQUAL_INT(60, sUnits[132].curHP);
    target.unit.state |= US_BROKEN;
    SkillApplyReforge(&target, 5, 5);
    TEST_ASSERT_EQUAL_INT(50, sUnits[132].curHP);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pay_once_with_eleven_hp);
    RUN_TEST(test_skip_low_hp_hidden_foes_and_dead_targets);
    RUN_TEST(test_exclude_diagonal_and_two_tiles_away);
    RUN_TEST(test_post_combat_adjacency_uses_landing_tile);
    RUN_TEST(test_lowest_eligible_deployment_pays);
    return UNITY_END();
}
