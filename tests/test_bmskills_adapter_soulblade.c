#define SOULBLADE_TEST_HACK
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
    target.unit.def = 10;
    target.unit.res = 3;
}

void tearDown(void)
{
}

static void test_mean_replaces_only_defensive_stat_both_directions(void)
{
    TEST_ASSERT_EQUAL_INT(63, SKILL_SOULBLADE);
    TEST_ASSERT_EQUAL_INT(6, SkillSoulbladeDefense(&actor, &target, FALSE, ITYPE_SWORD, 10));
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_LIGHTBRAND;
    actor.weaponType = ITYPE_LIGHT;
    actor.weaponAttributes |= IA_MAGICDAMAGE;
    TEST_ASSERT_EQUAL_INT(6, SkillSoulbladeDefense(&actor, &target, FALSE, ITYPE_SWORD, 3));
    target.unit.def = 2;
    target.unit.res = 20;
    TEST_ASSERT_EQUAL_INT(11, SkillSoulbladeDefense(&actor, &target, TRUE, ITYPE_SWORD, 2));
}

static void test_knives_and_other_weapon_types_excluded(void)
{
    TEST_ASSERT_EQUAL_INT(3, SkillSoulbladeDefense(&actor, &target, FALSE, ITYPE_DARK, 3));
    actor.weaponAttributes |= IA_KNIFE;
    TEST_ASSERT_EQUAL_INT(10, SkillSoulbladeDefense(&actor, &target, FALSE, ITYPE_SWORD, 10));
    actor.weaponAttributes = IA_WEAPON;
    actor.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(10, SkillSoulbladeDefense(&actor, &target, TRUE, ITYPE_SWORD, 10));
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_EQUAL_INT(10, SkillSoulbladeDefense(&actor, &target, FALSE, ITYPE_SWORD, 10));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_mean_replaces_only_defensive_stat_both_directions);
    RUN_TEST(test_knives_and_other_weapon_types_excluded);
    return UNITY_END();
}
