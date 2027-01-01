#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct SkillGrant sSavedGrant;
static struct Unit * sMover;

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 24, 30, 0);
    sMover = &sUnits[2];
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_only_the_holder_tile_and_cardinal_neighbors_receive_a_discount(void)
{
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];
    int x, y, i;

    TEST_ASSERT_EQUAL_INT(43, SKILL_CLEAR_THE_WAY);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_PALADIN, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CLEAR_THE_WAY, sSkillGrants[0].skillId);
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    for (i = 0; i < 2; i++)
        for (x = 4; x <= 8; x++)
            for (y = 3; y <= 7; y++)
            {
                int near = (x == 6 && y >= 4 && y <= 6) || (y == 5 && x >= 5 && x <= 7);
                TEST_ASSERT_EQUAL_INT(near ? 1 : 5, SkillMovementCostAt(sMover, x, y, 5));
                TEST_ASSERT_EQUAL_INT(-1, SkillMovementCostAt(sMover, x, y, -1));
                TEST_ASSERT_EQUAL_INT(255, SkillMovementCostAt(sMover, x, y, 255));
            }
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_move_class_and_multiple_providers(void)
{
    u8 ids[SKILL_ROSTER_MAX_SLOTS];

    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(&sUnits[1], 5, 5, 5));
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 5, 5, 5));
    sClassData[1].number = CLASS_CAVALIER;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
    sClassData[1].number = CLASS_PALADIN;
    SetupUnit(3, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 24, 30, US_UNSELECTABLE);
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 5, 5, 5));
    TEST_ASSERT_EQUAL_INT(2, SkillCollectClearTheWayHolders(sMover, ids, SKILL_ROSTER_MAX_SLOTS));
    TEST_ASSERT_EQUAL_INT(1, ids[0]);
    TEST_ASSERT_EQUAL_INT(3, ids[1]);
    TEST_ASSERT_EQUAL_INT(0, SkillCollectClearTheWayHolders(sMover, ids, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillCollectClearTheWayHolders(sMover, NULL, 0));
}

static void test_unavailable_or_stale_providers(void)
{
    const u32 states[] = { US_HIDDEN, US_NOT_DEPLOYED, US_DEAD, US_RESCUED, US_BIT16 };
    int i;

    for (i = 0; i < 5; i++)
    {
        sUnits[1].state = states[i];
        TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
    }
    sUnits[1].state = US_UNSELECTABLE;
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 5, 5, 5));
    sUnits[1].curHP = 0;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
    sUnits[1].curHP = 20;
    gBmMapUnit[5][6] = 3;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
    gBmMapUnit[5][6] = 1;
    sUnits[1].index = 3;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
    sUnits[1].index = 1;
    sUnits[1].xPos = -1;
    TEST_ASSERT_EQUAL_INT(5, SkillMovementCostAt(sMover, 5, 5, 5));
}

static void test_only_same_faction_including_ai(void)
{
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 6, 20, 20, 0);
    SetupUnit(65, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 4, 12, 12, 0);
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(&sUnits[130], 5, 5, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(&sUnits[65], 5, 5, 3));
    SetupUnit(131, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(&sUnits[130], 5, 5, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(&sUnits[65], 5, 5, 3));
}

static void test_selected_mover_and_bad_inputs(void)
{
    struct Unit copy = *sMover;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(&copy, 5, 5, 4));
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(NULL, 5, 5, 4));
    sMover->state = US_HIDDEN;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(sMover, 5, 5, 4));
    gActiveUnit = sMover;
    gActiveUnitId = 2;
    gBmMapUnit[5][4] = 0;
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 5, 5, 4));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(sMover, 5, 5, 4));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(sMover, 5, 5, 4));
    gBmSt.gameStateBits = 0;
    sSkillGrants[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(sMover, 5, 5, 4));
    sSkillGrants[0] = sSavedGrant;
    gBmMapUnit = NULL;
    TEST_ASSERT_EQUAL_INT(4, SkillMovementCostAt(sMover, 5, 5, 4));
}

static void test_map_edges(void)
{
    gBmMapUnit[5][6] = 0;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 0, 0, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 0, 0, 3));
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, 1, 0, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(sMover, -1, 0, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(sMover, 0, -1, 3));
    gBmMapUnit[0][0] = 0;
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, MAP_W - 1, MAP_H - 1, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(1, SkillMovementCostAt(sMover, MAP_W - 1, MAP_H - 2, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(sMover, MAP_W, MAP_H - 1, 3));
    TEST_ASSERT_EQUAL_INT(3, SkillMovementCostAt(sMover, MAP_W - 1, MAP_H, 3));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_only_the_holder_tile_and_cardinal_neighbors_receive_a_discount);
    RUN_TEST(test_move_class_and_multiple_providers);
    RUN_TEST(test_unavailable_or_stale_providers);
    RUN_TEST(test_only_same_faction_including_ai);
    RUN_TEST(test_selected_mover_and_bad_inputs);
    RUN_TEST(test_map_edges);
    return UNITY_END();
}
