#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sAttacker;
static struct BattleUnit sDefender;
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

static s32 Resolve(int damage)
{
    return SkillResolveGoldenLotus(&sAttacker, &sDefender, &sHit, damage, MockRoll);
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    memset(&sAttacker, 0, sizeof(sAttacker));
    memset(&sDefender, 0, sizeof(sDefender));
    memset(&sHit, 0, sizeof(sHit));
    sAttacker.unit = sUnits[130];
    sDefender.unit = sUnits[2];
    sAttacker.hpInitial = 60;
    sDefender.hpInitial = 40;
    sDefender.unit.skl = 16;
    sAttacker.canCounter = TRUE;
    sAttacker.weapon = sAttacker.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    sAttacker.weaponAttributes = IA_WEAPON;
    sHit.info = BATTLE_HIT_INFO_BEGIN;
    sRoll = 15;
    sCalls = sChance = 0;
}

void tearDown(void)
{
}

static void test_grant_and_one_roll_at_skill_threshold(void)
{
    TEST_ASSERT_EQUAL_INT(47, SKILL_GOLDEN_LOTUS);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(4, Resolve(9));
    TEST_ASSERT_EQUAL_INT(16, sChance);
    sRoll = 16;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    TEST_ASSERT_EQUAL_INT(40, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(40, sDefender.unit.curHP);
    TEST_ASSERT_EQUAL_INT(0, sHit.hpChange);
}

static void test_counter_and_followup_use_initial_map_hp(void)
{
    sDefender.unit.curHP = 21;
    sAttacker.unit.curHP = 50;
    sAttacker.weapon -= 0x100;
    sHit.info = BATTLE_HIT_INFO_RETALIATION;
    sHit.attributes = BATTLE_HIT_ATTR_CRIT | BATTLE_HIT_ATTR_RETALIATE;
    TEST_ASSERT_EQUAL_INT(13, Resolve(27));
    sHit.attributes |= BATTLE_HIT_ATTR_BRAVE;
    TEST_ASSERT_EQUAL_INT(0, Resolve(1));
    sHit.attributes = BATTLE_HIT_ATTR_FOLLOWUP;
    TEST_ASSERT_EQUAL_INT(63, Resolve(127));
    sAttacker.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    TEST_ASSERT_EQUAL_INT(3, sCalls);
}

static void test_resolved_magic_attacks_and_special_weapons_do_not_roll(void)
{
    sAttacker.weaponAttributes |= IA_MAGIC;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sAttacker.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sAttacker.weaponAttributes = IA_WEAPON | IA_STAFF;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sAttacker.weaponAttributes = IA_WEAPON;
    sAttacker.weapon = sAttacker.weaponBefore = ITEM_DARK_ECLIPSE | 0x100;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sAttacker.weapon = sAttacker.weaponBefore = ITEM_MONSTER_STONE | 0x100;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sAttacker.weapon = sAttacker.weaponBefore = 0;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_invalid_hits_do_not_roll(void)
{
    static const int excluded[] =
    {
        BATTLE_HIT_ATTR_MISS, BATTLE_HIT_ATTR_DEVIL, BATTLE_HIT_ATTR_CHAIN,
        BATTLE_HIT_ATTR_GREATSHLD, BATTLE_HIT_ATTR_SILENCER, BATTLE_HIT_ATTR_PETRIFY,
        BATTLE_HIT_ATTR_HPHALVE,
    };
    int i;

    TEST_ASSERT_EQUAL_INT(9, SkillResolveGoldenLotus(&sAttacker, &sDefender, &sHit, 9, NULL));
    TEST_ASSERT_EQUAL_INT(9, SkillResolveGoldenLotus(&sAttacker, &sDefender, NULL, 9, MockRoll));
    TEST_ASSERT_EQUAL_INT(9, SkillResolveGoldenLotus(&sAttacker, NULL, &sHit, 9, MockRoll));
    TEST_ASSERT_EQUAL_INT(9, SkillResolveGoldenLotus(NULL, &sDefender, &sHit, 9, MockRoll));
    TEST_ASSERT_EQUAL_INT(0, Resolve(0));
    TEST_ASSERT_EQUAL_INT(-1, Resolve(-1));
    TEST_ASSERT_EQUAL_INT(128, Resolve(128));
    sHit.info = BATTLE_HIT_INFO_END;
    TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    sHit.info = 0;
    for (i = 0; i < (int)ARRAY_COUNT(excluded); i++)
    {
        sHit.attributes = excluded[i];
        TEST_ASSERT_EQUAL_INT(9, Resolve(9));
    }
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_live_holders_in_map_combat_only(void)
{
    sClassData[2].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sClassData[2].number = CLASS_EIRIKA_LORD;
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    gBmSt.gameStateBits = 0;
    sDefender.hpInitial = 41;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sDefender.hpInitial = 40;
    sDefender.unit.curHP = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_skill_limits(void)
{
    sDefender.unit.skl = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
    sDefender.unit.skl = 127;
    sRoll = 99;
    TEST_ASSERT_EQUAL_INT(5, Resolve(10));
    TEST_ASSERT_EQUAL_INT(100, sChance);
    TEST_ASSERT_EQUAL_INT(1, sCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_grant_and_one_roll_at_skill_threshold);
    RUN_TEST(test_counter_and_followup_use_initial_map_hp);
    RUN_TEST(test_resolved_magic_attacks_and_special_weapons_do_not_roll);
    RUN_TEST(test_invalid_hits_do_not_roll);
    RUN_TEST(test_live_holders_in_map_combat_only);
    RUN_TEST(test_skill_limits);
    return UNITY_END();
}
