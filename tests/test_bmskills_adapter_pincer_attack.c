#define PINCER_ATTACK_TEST_HACK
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
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = TRUE;
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 25, 25, 0);
}

void tearDown(void)
{
}

static void test_ordinary_and_projected_attack_tiles(void)
{
    TEST_ASSERT_EQUAL_INT(55, SKILL_PINCER_ATTACK);
    actor.battleSpeed = 2;
    target.battleSpeed = 16;
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_EQUAL_INT(IA_WEAPON | BATTLE_WEAPON_PINCER, actor.weaponAttributes);
    TEST_ASSERT_EQUAL_INT(2, actor.battleSpeed);
    TEST_ASSERT_EQUAL_INT(0, target.weaponAttributes);
    actor.weaponAttributes = IA_WEAPON;
    actor.unit.xPos = 3;
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_TRUE(actor.weaponAttributes & BATTLE_WEAPON_PINCER);
    actor.weaponAttributes = IA_WEAPON;
    actor.unit.yPos--;
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_EQUAL_INT(IA_WEAPON, actor.weaponAttributes);
    actor.unit.xPos = 5;
    SetupUnit(4, CHARACTER_SETH, CLASS_PALADIN, 5, 6, 25, 25, 0);
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_TRUE(actor.weaponAttributes & BATTLE_WEAPON_PINCER);
}

static void test_only_opposite_eligible_ally(void)
{
    sUnits[3].state = US_RESCUED;
    ApplySkillPincerAttack(&actor, &target);
    sUnits[3].state = US_HIDDEN;
    ApplySkillPincerAttack(&actor, &target);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 6, 5, 25, 25, 0);
    ApplySkillPincerAttack(&actor, &target);
    gBmMapUnit[5][6] = 0;
    SetupUnit(4, CHARACTER_SETH, CLASS_PALADIN, 5, 6, 25, 25, 0);
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_EQUAL_INT(IA_WEAPON, actor.weaponAttributes);
}

static void test_no_pincer_on_special_weapons_or_wrong_class(void)
{
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_MONSTER_STONE;
    ApplySkillPincerAttack(&actor, &target);
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_DARK_ECLIPSE;
    ApplySkillPincerAttack(&actor, &target);
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    sClassData[2].number = CLASS_PALADIN;
    ApplySkillPincerAttack(&actor, &target);
    TEST_ASSERT_EQUAL_INT(IA_WEAPON, actor.weaponAttributes);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ordinary_and_projected_attack_tiles);
    RUN_TEST(test_only_opposite_eligible_ally);
    RUN_TEST(test_no_pincer_on_special_weapons_or_wrong_class);
    return UNITY_END();
}
