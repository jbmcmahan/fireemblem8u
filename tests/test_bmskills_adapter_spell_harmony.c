#define SPELL_HARMONY_TEST_HACK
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
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_ANIMA_FIRE;
    actor.weaponType = ITYPE_ANIMA;
    actor.weaponAttributes = IA_WEAPON | IA_MAGIC;
    actor.battleAttack = 15;
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 25, 25, 0);
    sUnits[3].items[0] = 0x1800 | ITEM_ANIMA_FIRE;
}

void tearDown(void)
{
}

static void test_each_ally_once_and_no_range_or_diagonal_leak(void)
{
    TEST_ASSERT_EQUAL_INT(65, SKILL_SPELL_HARMONY);
    sUnits[3].items[1] = 0x1800 | ITEM_LIGHT_LIGHTNING;
    SetupUnit(4, CHARACTER_SETH, CLASS_PALADIN, 4, 6, 25, 25, 0);
    SetupUnit(5, CHARACTER_SETH, CLASS_PALADIN, 3, 5, 25, 25, 0);
    SetupUnit(6, CHARACTER_SETH, CLASS_PALADIN, 3, 6, 25, 25, 0);
    sUnits[4].items[4] = 0x1800 | ITEM_DARK_FLUX;
    sUnits[5].items[0] = 0x1800 | ITEM_LIGHT_IVALDI;
    sUnits[6].items[0] = 0x1800 | ITEM_ANIMA_FIRE;
    ApplySkillSpellHarmony(&actor, &target);
    TEST_ASSERT_EQUAL_INT(18, actor.battleAttack);
    TEST_ASSERT_EQUAL_INT(0, target.battleAttack);
    actor.unit.xPos = 2;
    ApplySkillSpellHarmony(&actor, &target);
    TEST_ASSERT_EQUAL_INT(19, actor.battleAttack);
}

static void test_requires_tomes_on_both_sides(void)
{
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_SWORD_LIGHTBRAND;
    actor.weaponType = ITYPE_LIGHT;
    actor.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
    ApplySkillSpellHarmony(&actor, &target);
    actor.weapon = actor.weaponBefore = 0x1800 | ITEM_ANIMA_FIRE;
    actor.weaponType = ITYPE_ANIMA;
    actor.weaponAttributes = IA_WEAPON | IA_MAGIC;
    sUnits[3].items[0] = 0x1800 | ITEM_SWORD_LIGHTBRAND;
    sUnits[3].items[1] = 0x1800 | ITEM_STAFF_HEAL;
    sUnits[3].items[2] = ITEM_ANIMA_FIRE;
    sUnits[3].items[3] = 0x1800 | ITEM_MONSTER_STONE;
    ApplySkillSpellHarmony(&actor, &target);
    TEST_ASSERT_EQUAL_INT(15, actor.battleAttack);
}

static void test_stale_ally_nonholder_and_opponents_ignored(void)
{
    sUnits[3].state = US_RESCUED;
    ApplySkillSpellHarmony(&actor, &target);
    sUnits[3].state = 0;
    sClassData[2].number = CLASS_PALADIN;
    ApplySkillSpellHarmony(&actor, &target);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 4, 4, 25, 25, 0);
    sUnits[131].items[0] = 0x1800 | ITEM_ANIMA_FIRE;
    sClassData[2].number = CLASS_EIRIKA_LORD;
    ApplySkillSpellHarmony(&actor, &target);
    TEST_ASSERT_EQUAL_INT(15, actor.battleAttack);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_each_ally_once_and_no_range_or_diagonal_leak);
    RUN_TEST(test_requires_tomes_on_both_sides);
    RUN_TEST(test_stale_ally_nonholder_and_opponents_ignored);
    return UNITY_END();
}
