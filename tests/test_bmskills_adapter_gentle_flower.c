#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static void SetupScenario(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    gActiveUnitMoveOrigin.x = 1;
    gActiveUnitMoveOrigin.y = 1;
}

void setUp(void)
{
    SetupScenario();
}

void tearDown(void) {}

static struct BattleUnit MakeItemUnit(int depId, u16 item)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[depId];
    bu.hpInitial = bu.unit.curHP;
    bu.weapon = item;
    return bu;
}

static void MoveHolder(int x, int y)
{
    sMapRows[sUnits[2].yPos][sUnits[2].xPos] = 0;
    sUnits[2].xPos = (s8)x;
    sUnits[2].yPos = (s8)y;
    sMapRows[y][x] = 2;
}

static void test_gentle_flower_catalog_is_standalone_and_valid(void)
{
    TEST_ASSERT_EQUAL_INT(19, SKILL_GENTLE_FLOWER);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GENTLE_FLOWER, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ITEM_HEAL_AURA, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(50, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_GENTLE_FLOWER, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_gentle_flower_supports_both_vulneraries_and_rounding(void)
{
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY | 0x0300);

    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    TEST_ASSERT_EQUAL_INT(13, SkillBattleUnitItemHealAmount(&bu, 9));
    TEST_ASSERT_EQUAL_INT(1, SkillBattleUnitItemHealAmount(&bu, 1));
    bu.weapon = ITEM_VULNERARY_2 | 0x0200;
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    bu.weapon = ITEM_VULNERARY | 0x0100;
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    bu.weapon = ITEM_VULNERARY;
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_uses_manhattan_range_and_final_tile(void)
{
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY);

    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    MoveHolder(4, 6);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    MoveHolder(5, 5);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    MoveHolder(6, 4);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    MoveHolder(4, 7);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    MoveHolder(6, 5);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_checks_all_twelve_tiles_and_rejects_enemy_holders(void)
{
    static const s8 tiles[][2] =
    {
        { 4, 2 }, { 3, 3 }, { 4, 3 }, { 5, 3 },
        { 2, 4 }, { 3, 4 }, { 5, 4 }, { 6, 4 },
        { 3, 5 }, { 4, 5 }, { 5, 5 }, { 4, 6 },
    };
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY);
    int i;

    for (i = 0; i < (int)ARRAY_COUNT(tiles); i++)
        SetupUnit(i + 2, CHARACTER_FRANZ, CLASS_CAVALIER, tiles[i][0], tiles[i][1], 5, 16, 0);

    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    for (i = 0; i < (int)ARRAY_COUNT(tiles); i++)
    {
        sCharacterData[i + 2].number = CHARACTER_EIRIKA;
        TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
        sCharacterData[i + 2].number = CHARACTER_FRANZ;
    }

    SetupUnit(0x81, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 5, 16, 0);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_checks_edge_tiles_and_ignores_stale_map_entries(void)
{
    struct BattleUnit bu;

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 0, 0, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 0, 3, 16, 0);
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));

    MoveHolder(3, 0);
    sMapRows[0][2] = 2;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    sMapRows[0][2] = 0xFF;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_excludes_self_and_nonholders(void)
{
    struct BattleUnit bu;

    SetupUnit(1, CHARACTER_EIRIKA, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 5, 3, 16, 0);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));

    SetupScenario();
    sUnitAllocated[2] = 0;
    sMapRows[5][4] = 0;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_duplicate_and_acted_holders_do_not_stack(void)
{
    struct BattleUnit bu;

    sUnits[2].state = US_UNSELECTABLE;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 12, 16, 0);
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_allows_hidden_active_user(void)
{
    struct BattleUnit bu;

    sUnits[1].state = US_HIDDEN;
    sMapRows[4][4] = 0;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    TEST_ASSERT_EQUAL_UINT32(US_HIDDEN, bu.unit.state);
    TEST_ASSERT_EQUAL_UINT32(US_HIDDEN, sUnits[1].state);
}

static void test_gentle_flower_handles_green_and_red_deployments(void)
{
    struct BattleUnit bu;

    ResetWorld();
    gPlaySt.faction = FACTION_GREEN;
    SetupUnit(0x41, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(0x42, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gActiveUnit = &sUnits[0x41];
    gActiveUnitId = 0x41;
    bu = MakeItemUnit(0x41, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));

    ResetWorld();
    gPlaySt.faction = FACTION_RED;
    SetupUnit(0x81, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 3, 16, 0);
    gActiveUnit = &sUnits[0x81];
    gActiveUnitId = 0x81;
    bu = MakeItemUnit(0x81, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_rejects_stale_hidden_and_unavailable_holders(void)
{
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY);
    u32 states[] = { US_HIDDEN, US_RESCUED, US_DEAD, US_NOT_DEPLOYED };
    s32 i;

    sMapRows[5][4] = 7;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    sMapRows[5][4] = 2;
    for (i = 0; i < 4; i++)
    {
        sUnits[2].state = states[i];
        bu = MakeItemUnit(1, ITEM_VULNERARY);
        TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    }
    sUnits[2].state = 0;
    sUnits[2].curHP = 0;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    sUnits[2].curHP = 3;
    sUnits[2].pClassData = NULL;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_supports_fog_but_not_trap_markers(void)
{
    struct BattleUnit bu;

    sUnits[2].state = US_BIT9;
    sMapRows[5][4] = 0;
    gPlaySt.chapterVisionRange = 3;
    sHiddenRows[5][4] = HIDDEN_BIT_UNIT;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    TEST_ASSERT_EQUAL_INT(15, SkillBattleUnitItemHealAmount(&bu, 10));
    sHiddenRows[5][4] = HIDDEN_BIT_TRAP;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    gBmMapUnit = NULL;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    gBmMapUnit = sMapPtrs;
    sMapPtrs[5] = NULL;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_rejects_inactive_items_and_actions(void)
{
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY);

    bu.weapon = ITEM_STAFF_HEAL;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu.weapon = ITEM_ELIXIR;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu.weapon = ITEM_PUREWATER;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu.weapon = 0;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    gBmSt.gameStateBits = 0;
    gActiveUnit = &sUnits[2];
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 2;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(NULL, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillBattleUnitItemHealAmount(&bu, 0));
}

static void test_gentle_flower_rejects_stale_or_mismatched_battle_data(void)
{
    struct BattleUnit bu = MakeItemUnit(1, ITEM_VULNERARY);

    bu.unit.yPos = 6;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    sUnits[1].curHP = 14;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    sUnits[1].curHP = 13;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    bu.unit.pClassData = sUnits[2].pClassData;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    bu.hpInitial = 0;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    bu.hpInitial = 12;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    bu.hpInitial = 14;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    bu.unit.xPos = -1;
    sUnits[1].xPos = -1;
    TEST_ASSERT_EQUAL_INT(10, SkillBattleUnitItemHealAmount(&bu, 10));
}

static void test_gentle_flower_returns_raw_amount_without_side_effects(void)
{
    struct BattleUnit bu;
    struct BattleUnit copy;
    struct Unit saved[ADAPTER_MAX_ID];
    s32 result;
    s32 again;

    sUnits[1].curHP = 29;
    bu = MakeItemUnit(1, ITEM_VULNERARY);
    memcpy(&copy, &bu, sizeof copy);
    memcpy(saved, sUnits, sizeof saved);
    result = SkillBattleUnitItemHealAmount(&bu, 10);
    again = SkillBattleUnitItemHealAmount(&bu, 10);
    TEST_ASSERT_EQUAL_INT(15, result);
    TEST_ASSERT_EQUAL_INT(15, again);
    TEST_ASSERT_EQUAL_INT(29, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(0, memcmp(&copy, &bu, sizeof bu));
    TEST_ASSERT_EQUAL_INT(0, memcmp(saved, sUnits, sizeof saved));
    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(0, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(0, sDisplayHandoffCount);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_gentle_flower_catalog_is_standalone_and_valid);
    RUN_TEST(test_gentle_flower_supports_both_vulneraries_and_rounding);
    RUN_TEST(test_gentle_flower_uses_manhattan_range_and_final_tile);
    RUN_TEST(test_gentle_flower_checks_all_twelve_tiles_and_rejects_enemy_holders);
    RUN_TEST(test_gentle_flower_checks_edge_tiles_and_ignores_stale_map_entries);
    RUN_TEST(test_gentle_flower_excludes_self_and_nonholders);
    RUN_TEST(test_gentle_flower_duplicate_and_acted_holders_do_not_stack);
    RUN_TEST(test_gentle_flower_allows_hidden_active_user);
    RUN_TEST(test_gentle_flower_handles_green_and_red_deployments);
    RUN_TEST(test_gentle_flower_rejects_stale_hidden_and_unavailable_holders);
    RUN_TEST(test_gentle_flower_supports_fog_but_not_trap_markers);
    RUN_TEST(test_gentle_flower_rejects_inactive_items_and_actions);
    RUN_TEST(test_gentle_flower_rejects_stale_or_mismatched_battle_data);
    RUN_TEST(test_gentle_flower_returns_raw_amount_without_side_effects);
    return UNITY_END();
}
