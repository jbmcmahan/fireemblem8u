#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sHolder;
static struct BattleUnit sFoe;
static struct BattleHit sHit;
static int sRoll;
static int sCalls;
static int sChance;

static s8 MockRoll(int chance)
{
    sCalls++;
    sChance = chance;
    return sRoll < chance;
}

static s32 Resolve(int damage, int attack, int defense)
{
    return SkillLunaDamage(&sHolder, &sFoe, &sHit, damage, attack, defense, MockRoll);
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    memset(&sHolder, 0, sizeof(sHolder));
    memset(&sFoe, 0, sizeof(sFoe));
    memset(&sHit, 0, sizeof(sHit));
    sHolder.unit = sUnits[2];
    sFoe.unit = sUnits[130];
    sHolder.hpInitial = 40;
    sFoe.hpInitial = 60;
    sHolder.unit.skl = 16;
    sHolder.weapon = sHolder.weaponBefore = 0x1800 | ITEM_ANIMA_FIRE;
    sHolder.weaponType = ITYPE_ANIMA;
    sHolder.weaponAttributes = IA_WEAPON | IA_MAGIC;
    sFoe.unit.def = 2;
    sFoe.unit.res = 3;
    sHit.info = BATTLE_HIT_INFO_BEGIN;
    sRoll = 15;
    sCalls = sChance = 0;
}

void tearDown(void)
{
}

static void test_class_grant_and_skill_roll_boundary(void)
{
    TEST_ASSERT_EQUAL_INT(51, SKILL_LUNA);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_DEFENSE_PIERCE_PERCENT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(12, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(16, sChance);
    sRoll = 16;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    TEST_ASSERT_EQUAL_INT(0, sHit.hpChange);
    TEST_ASSERT_EQUAL_INT(60, sFoe.unit.curHP);
    TEST_ASSERT_EQUAL_INT(60, sUnits[130].curHP);
}

static void test_resolved_defense_used_on_counters_followups_and_criticals(void)
{
    sFoe.unit.curHP = 30;
    sHolder.unit.curHP = 18;
    sHit.info = BATTLE_HIT_INFO_RETALIATION;
    sHolder.canCounter = TRUE;
    sHolder.weapon = sHolder.weaponBefore = 0x100 | ITEM_SWORD_IRON;
    sHolder.weaponAttributes = IA_WEAPON;
    sHit.attributes = BATTLE_HIT_ATTR_CRIT;
    TEST_ASSERT_EQUAL_INT(30, Resolve(15, 15, 10));
    sHit.attributes = BATTLE_HIT_ATTR_FOLLOWUP;
    TEST_ASSERT_EQUAL_INT(12, Resolve(7, 17, 10));
    sHit.attributes = BATTLE_HIT_ATTR_BRAVE;
    sHolder.unit.skl = 127;
    TEST_ASSERT_EQUAL_INT(BATTLE_MAX_DAMAGE, Resolve(126, 130, 4));
    TEST_ASSERT_EQUAL_INT(100, sChance);
    TEST_ASSERT_EQUAL_INT(3, sCalls);
    sHolder.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(3, sCalls);
}

static void test_only_roll_if_the_new_margin_can_deal_extra_damage(void)
{
    TEST_ASSERT_EQUAL_INT(0, Resolve(0, 5, 10));
    TEST_ASSERT_EQUAL_INT(0, Resolve(0, 4, 10));
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 10, 0));
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 11, 1));
    TEST_ASSERT_EQUAL_INT(127, Resolve(127, 132, 5));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
    TEST_ASSERT_EQUAL_INT(1, Resolve(0, 6, 10));
    TEST_ASSERT_EQUAL_INT(5, Resolve(0, 10, 10));
    sHit.attributes = BATTLE_HIT_ATTR_CRIT;
    TEST_ASSERT_EQUAL_INT(3, Resolve(0, 6, 10));
    TEST_ASSERT_EQUAL_INT(3, sCalls);
}

static void test_special_weapons_and_bypass_skip_the_roll(void)
{
    sHolder.weapon = sHolder.weaponBefore = ITEM_ANIMA_FIRE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sHolder.weapon = sHolder.weaponBefore = 0x100 | ITEM_ANIMA_FIRE;
    sHolder.weaponAttributes |= IA_STAFF;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sHolder.weaponAttributes = IA_WEAPON | IA_MAGIC;
    sHolder.weapon = sHolder.weaponBefore = 0x100 | ITEM_DARK_ECLIPSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sHolder.weapon = sHolder.weaponBefore = 0x100 | ITEM_MONSTER_STONE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sHolder.weapon = sHolder.weaponBefore = 0x100 | ITEM_DARK_LUNA;
    sHolder.weaponAttributes |= IA_NEGATE_DEFENSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_invalid_hit_and_disabled_roll_preserve_damage(void)
{
    const u32 excluded[] =
    {
        BATTLE_HIT_ATTR_GREATSHLD, BATTLE_HIT_ATTR_SILENCER, BATTLE_HIT_ATTR_PIERCE,
        BATTLE_HIT_ATTR_MISS, BATTLE_HIT_ATTR_DEVIL, BATTLE_HIT_ATTR_CHAIN,
        BATTLE_HIT_ATTR_HPHALVE, BATTLE_HIT_ATTR_PETRIFY,
    };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(excluded); i++)
    {
        sHit.attributes = excluded[i];
        TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    }
    sHit.attributes = 0;
    sHit.info = BATTLE_HIT_INFO_END;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sHit.info = 0;
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDamage(&sHolder, &sFoe, NULL, 10, 15, 5, MockRoll));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDamage(&sHolder, &sFoe, &sHit, 10, 15, 5, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDamage(NULL, &sFoe, &sHit, 10, 15, 5, MockRoll));
    TEST_ASSERT_EQUAL_INT(-1, Resolve(-1, 15, 5));
    TEST_ASSERT_EQUAL_INT(1, Resolve(1, 15, 5));
    TEST_ASSERT_EQUAL_INT(1, Resolve(1, 32769, 32768));
    sHolder.unit.skl = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_only_live_holders_on_map_roll(void)
{
    sClassData[2].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sClassData[2].number = CLASS_EIRIKA_LORD;
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    gBmSt.gameStateBits = 0;
    sFoe.hpInitial = 41;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    sFoe.hpInitial = 60;
    sHolder.unit.curHP = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10, 15, 5));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_class_grant_and_skill_roll_boundary);
    RUN_TEST(test_resolved_defense_used_on_counters_followups_and_criticals);
    RUN_TEST(test_only_roll_if_the_new_margin_can_deal_extra_damage);
    RUN_TEST(test_special_weapons_and_bypass_skip_the_roll);
    RUN_TEST(test_invalid_hit_and_disabled_roll_preserve_damage);
    RUN_TEST(test_only_live_holders_on_map_roll);
    return UNITY_END();
}
