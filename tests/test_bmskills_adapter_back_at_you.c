#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct BattleHit sHits[BATTLE_HIT_MAX];
static int sRoll;
static int sCalls;
static int sChance;

static s8 MockRoll(int chance)
{
    sCalls++;
    sChance = chance;
    return sRoll < chance;
}

static s32 Resolve(int current, int damage)
{
    return SkillBackAtYouDamage(&sActor, &sTarget, sHits, current, damage, MockRoll);
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 60, 60, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 40, 60, 0);
    memset(&sActor, 0, sizeof(sActor));
    memset(&sTarget, 0, sizeof(sTarget));
    memset(sHits, 0, sizeof(sHits));
    sActor.unit = sUnits[130];
    sTarget.unit = sUnits[2];
    sActor.hpInitial = 60;
    sTarget.hpInitial = 40;
    sTarget.unit.curHP = 31;
    sTarget.unit.skl = 16;
    sTarget.canCounter = TRUE;
    sTarget.weapon = sTarget.weaponBefore = 0x1800 | ITEM_SWORD_IRON;
    sHits[0].info = BATTLE_HIT_INFO_BEGIN;
    sHits[0].hpChange = 9;
    sHits[1].info = BATTLE_HIT_INFO_RETALIATION;
    sRoll = 15;
    sCalls = sChance = 0;
}

void tearDown(void)
{
}

static void test_class_grant_and_skill_roll_boundary(void)
{
    TEST_ASSERT_EQUAL_INT(39, SKILL_BACK_AT_YOU);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_EIRIKA_LORD, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(14, Resolve(1, 10));
    TEST_ASSERT_EQUAL_INT(16, sChance);
    sRoll = 16;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    TEST_ASSERT_EQUAL_INT(40, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(31, sTarget.unit.curHP);
    TEST_ASSERT_EQUAL_INT(9, sHits[0].hpChange);
}

static void test_counter_uses_total_incoming_damage_not_missing_hp(void)
{
    sHits[0].attributes = BATTLE_HIT_ATTR_CHAIN;
    sHits[0].hpChange = 5;
    sHits[1].info = 0;
    sHits[1].attributes = BATTLE_HIT_ATTR_BRAVE;
    sHits[1].hpChange = 4;
    sHits[2].info = BATTLE_HIT_INFO_RETALIATION;
    sHits[2].attributes = BATTLE_HIT_ATTR_CRIT;
    TEST_ASSERT_EQUAL_INT(34, Resolve(2, 30));
    sHits[2].hpChange = 34;
    sActor.unit.curHP = 26;
    sHits[3].info = BATTLE_HIT_INFO_RETALIATION;
    sHits[3].attributes = BATTLE_HIT_ATTR_FOLLOWUP;
    TEST_ASSERT_EQUAL_INT(14, Resolve(3, 10));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
    sHits[1].attributes = BATTLE_HIT_ATTR_DEVIL;
    TEST_ASSERT_EQUAL_INT(12, Resolve(3, 10));
}

static void test_no_randomness_on_miss_or_no_useful_bonus(void)
{
    sHits[0].attributes = BATTLE_HIT_ATTR_MISS;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sHits[0].attributes = 0;
    sHits[0].hpChange = 1;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sHits[0].hpChange = 10;
    sHits[1].attributes = BATTLE_HIT_ATTR_MISS;
    TEST_ASSERT_EQUAL_INT(0, Resolve(1, 0));
    sHits[1].attributes = BATTLE_HIT_ATTR_GREATSHLD;
    TEST_ASSERT_EQUAL_INT(0, Resolve(1, 0));
    sHits[1].attributes = BATTLE_HIT_ATTR_SILENCER;
    TEST_ASSERT_EQUAL_INT(127, Resolve(1, 127));
    sHits[1].attributes = 0;
    sTarget.weapon = ITEM_MONSTER_STONE;
    TEST_ASSERT_EQUAL_INT(0, Resolve(1, 0));
    sTarget.weapon = ITEM_DARK_ECLIPSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_only_counters_by_live_holders(void)
{
    sHits[1].info = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sHits[1].info = BATTLE_HIT_INFO_RETALIATION;
    sClassData[2].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sClassData[2].number = CLASS_EIRIKA_LORD;
    sTarget.canCounter = FALSE;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sTarget.canCounter = TRUE;
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    gBmSt.gameStateBits = 0;
    sTarget.hpInitial = 41;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    sTarget.hpInitial = 40;
    sTarget.unit.curHP = 0;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_invalid_buffers_and_disabled_roll_do_nothing(void)
{
    TEST_ASSERT_EQUAL_INT(10, SkillBackAtYouDamage(&sActor, &sTarget, sHits, 1, 10, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillBackAtYouDamage(&sActor, &sTarget, NULL, 1, 10, MockRoll));
    TEST_ASSERT_EQUAL_INT(10, SkillBackAtYouDamage(&sActor, NULL, sHits, 1, 10, MockRoll));
    TEST_ASSERT_EQUAL_INT(10, Resolve(0, 10));
    TEST_ASSERT_EQUAL_INT(10, Resolve(BATTLE_HIT_MAX, 10));
    sHits[0].info |= BATTLE_HIT_INFO_END;
    TEST_ASSERT_EQUAL_INT(10, Resolve(1, 10));
    TEST_ASSERT_EQUAL_INT(0, sCalls);
}

static void test_flat_bonus_and_damage_limit(void)
{
    TEST_ASSERT_EQUAL_INT(4, Resolve(1, 0));
    TEST_ASSERT_EQUAL_INT(BATTLE_MAX_DAMAGE, Resolve(1, BATTLE_MAX_DAMAGE - 1));
    TEST_ASSERT_EQUAL_INT(2, sCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_class_grant_and_skill_roll_boundary);
    RUN_TEST(test_counter_uses_total_incoming_damage_not_missing_hp);
    RUN_TEST(test_no_randomness_on_miss_or_no_useful_bonus);
    RUN_TEST(test_only_counters_by_live_holders);
    RUN_TEST(test_invalid_buffers_and_disabled_roll_do_nothing);
    RUN_TEST(test_flat_bonus_and_damage_limit);
    return UNITY_END();
}
