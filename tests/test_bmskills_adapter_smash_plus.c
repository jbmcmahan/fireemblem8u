#define SMASH_PLUS_TEST_HACK
#include "unity.h"
#include "constants/characters.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit actor;
static struct BattleUnit target;

static u8 * terrain[MAP_H];
static u8 terrainRow[MAP_W];
static s8 costs[TERRAIN_COUNT];
static struct BattleHit hits[BATTLE_HIT_MAX];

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
    actor.weaponAttributes |= IA_SMASH;
    sClassData[130].pMovCostTable[0] = costs;
    costs[TERRAIN_PLAINS] = 1;
    terrain[5] = terrainRow;
    memset(terrainRow, TERRAIN_PLAINS, sizeof(terrainRow));
    memset(hits, 0, sizeof(hits));
    hits[0].info = BATTLE_HIT_INFO_RETALIATION;
    hits[2].info = BATTLE_HIT_INFO_END;
}

void tearDown(void)
{
}

static int resolve(void)
{
    return SkillSmashDistance(&actor, &target, hits, terrain);
}

static void test_push_two_or_one_without_grant(void)
{
    TEST_ASSERT_EQUAL_INT(2, resolve());
    TEST_ASSERT_EQUAL_INT(5, sUnits[130].xPos);
    TEST_ASSERT_FALSE(target.unit.state & US_BROKEN);
    sClassData[2].number = CLASS_PALADIN;
    TEST_ASSERT_EQUAL_INT(1, resolve());
}

static void test_collision_and_hidden_tile(void)
{
    sMapRows[5][7] = 131;
    TEST_ASSERT_EQUAL_INT(1, resolve());
    TEST_ASSERT_TRUE(target.unit.state & US_BROKEN);
    TEST_ASSERT_FALSE(sUnits[130].state & US_BROKEN);
    sHiddenRows[5][6] = HIDDEN_BIT_UNIT;
    TEST_ASSERT_EQUAL_INT(0, resolve());
}

static void test_no_push_from_miss_counter_chain_or_normal_sword(void)
{
    hits[1].attributes = BATTLE_HIT_ATTR_MISS;
    TEST_ASSERT_EQUAL_INT(-1, resolve());
    hits[1].attributes = BATTLE_HIT_ATTR_CHAIN;
    TEST_ASSERT_EQUAL_INT(-1, resolve());
    hits[1].attributes = 0;
    actor.weaponAttributes = IA_WEAPON;
    TEST_ASSERT_EQUAL_INT(-1, resolve());
}

static void test_terrain_and_bounds(void)
{
    terrainRow[6] = TERRAIN_MOUNTAIN;
    TEST_ASSERT_EQUAL_INT(0, resolve());
    terrainRow[6] = TERRAIN_PLAINS;
    gBmMapSize.x = 7;
    TEST_ASSERT_EQUAL_INT(1, resolve());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_push_two_or_one_without_grant);
    RUN_TEST(test_collision_and_hidden_tile);
    RUN_TEST(test_no_push_from_miss_counter_chain_or_normal_sword);
    RUN_TEST(test_terrain_and_bounds);
    return UNITY_END();
}
