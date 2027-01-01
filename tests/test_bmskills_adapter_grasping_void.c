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

static s32 Resolve(int damage)
{
    return SkillGraspingVoidDamage(&sHolder, &sFoe, &sHit, damage, MockRoll);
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
    sFoe.unit.pow = 11;
    sHit.info = BATTLE_HIT_INFO_BEGIN;
    sRoll = 15;
    sCalls = sChance = 0;
}

void tearDown(void)
{
}

static void test_class_grant_and_skill_roll_boundary(void)
{
    TEST_ASSERT_EQUAL_INT(48, SKILL_GRASPING_VOID);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_TOME_FOE_POWER_PERCENT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    TEST_ASSERT_EQUAL_INT(16, sChance);
    sRoll = 16;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    TEST_ASSERT_EQUAL_INT(0, sHit.hpChange);
    TEST_ASSERT_EQUAL_INT(60, sFoe.unit.curHP);
    TEST_ASSERT_EQUAL_INT(60, sUnits[130].curHP);
}

static void test_strikes_use_raw_foe_power_after_crit_and_before_damage_cap(void)
{
    sFoe.battleAttack = 43;
    sFoe.unit.curHP = 30;
    sHolder.unit.curHP = 18;
    sHit.info = BATTLE_HIT_INFO_RETALIATION;
    sHolder.canCounter = TRUE;
    sHit.attributes = BATTLE_HIT_ATTR_CRIT;
    TEST_ASSERT_EQUAL_INT(35, Resolve(30));
    sHit.attributes = BATTLE_HIT_ATTR_FOLLOWUP;
    TEST_ASSERT_EQUAL_INT(5, Resolve(0));
    sHit.attributes = BATTLE_HIT_ATTR_BRAVE;
    sHolder.unit.skl = 127;
    TEST_ASSERT_EQUAL_INT(BATTLE_MAX_DAMAGE, Resolve(BATTLE_MAX_DAMAGE - 1));
    TEST_ASSERT_EQUAL_INT(100, sChance);
    TEST_ASSERT_EQUAL_INT(3, sCalls);
    sHolder.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(3, sCalls);
}

static void test_tome_schools_and_unbreakable_naglfar(void)
{
    sHolder.weapon = 0x100 | ITEM_ANIMA_AIRCALIBUR;
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    sHolder.weaponType = ITYPE_LIGHT;
    sHolder.weapon = 0x100 | ITEM_LIGHT_LIGHTNING;
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    sHolder.weapon = 0x100 | ITEM_LIGHT_IVALDI;
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    sHolder.weaponType = ITYPE_DARK;
    sHolder.weapon = 0x100 | ITEM_DARK_NOSFERATU;
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    sHolder.weaponAttributes |= IA_UNBREAKABLE;
    sHolder.weapon = ITEM_DARK_NAGLFAR;
    TEST_ASSERT_EQUAL_INT(15, Resolve(10));
    TEST_ASSERT_EQUAL_INT(5, sCalls);
}

static void test_special_and_non_tome_items_skip_roll(void)
{
    sHolder.weapon = ITEM_ANIMA_FIRE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weapon = 0x100 | ITEM_ANIMA_FIRE;
    sHolder.weaponAttributes |= IA_STAFF;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weaponAttributes = IA_WEAPON | IA_MAGICDAMAGE;
    sHolder.weapon = 0x100 | ITEM_SWORD_RUNESWORD;
    sHolder.weaponType = ITYPE_DARK;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weaponAttributes = IA_WEAPON | IA_MAGIC;
    sHolder.weapon = 0x100 | ITEM_DARK_ECLIPSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weapon = 0x100 | ITEM_MONSTER_STONE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weaponAttributes |= IA_UNBREAKABLE;
    sHolder.weapon = ITEM_MONSTER_EVILEYE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHolder.weapon = ITEM_ANIMA_FIRE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_no_roll_on_invalid_hit_or_no_effect(void)
{
    const u32 excluded[] =
    {
        BATTLE_HIT_ATTR_GREATSHLD, BATTLE_HIT_ATTR_SILENCER,
        BATTLE_HIT_ATTR_MISS, BATTLE_HIT_ATTR_DEVIL, BATTLE_HIT_ATTR_CHAIN,
        BATTLE_HIT_ATTR_HPHALVE, BATTLE_HIT_ATTR_PETRIFY,
    };
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(excluded); i++)
    {
        sHit.attributes = excluded[i];
        TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    }
    sHit.attributes = 0;
    sHit.info = BATTLE_HIT_INFO_END;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sHit.info = 0;
    TEST_ASSERT_EQUAL_INT(10, SkillGraspingVoidDamage(&sHolder, &sFoe, NULL, 10, MockRoll));
    TEST_ASSERT_EQUAL_INT(10, SkillGraspingVoidDamage(&sHolder, &sFoe, &sHit, 10, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillGraspingVoidDamage(NULL, &sFoe, &sHit, 10, MockRoll));
    TEST_ASSERT_EQUAL_INT(-1, Resolve(-1));
    TEST_ASSERT_EQUAL_INT(BATTLE_MAX_DAMAGE, Resolve(BATTLE_MAX_DAMAGE));
    sFoe.unit.pow = 1;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sFoe.unit.pow = 10;
    sHolder.unit.skl = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_only_live_holders_on_map_roll(void)
{
    sClassData[2].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sClassData[2].number = CLASS_EIRIKA_LORD;
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    gBmSt.gameStateBits = 0;
    sFoe.hpInitial = 41;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    sFoe.hpInitial = 60;
    sHolder.unit.curHP = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_class_grant_and_skill_roll_boundary);
    RUN_TEST(test_strikes_use_raw_foe_power_after_crit_and_before_damage_cap);
    RUN_TEST(test_tome_schools_and_unbreakable_naglfar);
    RUN_TEST(test_special_and_non_tome_items_skip_roll);
    RUN_TEST(test_no_roll_on_invalid_hit_or_no_effect);
    RUN_TEST(test_only_live_holders_on_map_roll);
    return UNITY_END();
}
