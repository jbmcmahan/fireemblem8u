#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"

#define ADAPTER_MAX_ID 256
#define MAP_W 16
#define MAP_H 16

static struct Unit sUnits[ADAPTER_MAX_ID];
static u8 sUnitAllocated[ADAPTER_MAX_ID];
static struct CharacterData sCharacterData[ADAPTER_MAX_ID];
static struct ClassData sClassData[ADAPTER_MAX_ID];

static u8 sMapRows[MAP_H][MAP_W];
static u8 * sMapPtrs[MAP_H];
static u8 sHiddenRows[MAP_H][MAP_W];
static u8 * sHiddenPtrs[MAP_H];
struct Vec2 gBmMapSize;
u8 ** gBmMapUnit = sMapPtrs;
u8 ** gBmMapHidden = sHiddenPtrs;

u8 gGenericBuffer[0x2000];
struct PlaySt gPlaySt;
struct Unit * gActiveUnit;
u8 gActiveUnitId;
struct Vec2 gActiveUnitMoveOrigin;
struct BmSt gBmSt;
struct ProcCmd gProcScr_SkillPhaseHealDisplay[1];

static int sProcDummy;

struct Unit * GetUnit(int id)
{
    if (id < 1 || id >= ADAPTER_MAX_ID)
        return NULL;
    if (!sUnitAllocated[id])
        return NULL;
    return &sUnits[id];
}

int GetUnitMaxHp(struct Unit * unit)
{
    if (unit == NULL)
        return 0;
    return unit->maxHP;
}

void AddUnitHp(struct Unit * unit, int amount)
{
    (void)unit;
    (void)amount;
}

ProcPtr Proc_StartBlocking(const struct ProcCmd * script, ProcPtr parent)
{
    (void)script;
    (void)parent;
    return (ProcPtr)&sProcDummy;
}

void SkillPhaseHealDisplay_Fill(ProcPtr proc, const struct SkillPhaseDisplayQueue * queue)
{
    (void)proc;
    (void)queue;
}

int GetItemHpBonus(int item)
{
    (void)item;
    return 0;
}

u16 GetUnitEquippedWeapon(struct Unit * unit)
{
    (void)unit;
    return 0;
}

int GetItemIndex(int item)
{
    return item & 0xFF;
}

int GetItemMaxRange(int item)
{
    (void)item;
    return 0;
}

int GetItemEncodedRange(int item)
{
    switch (item & 0xFF)
    {
    case ITEM_STAFF_PHYSIC:
    case ITEM_STAFF_FORTIFY:
    case ITEM_STAFF_SILENCE:
    case ITEM_STAFF_RESCUE:
        return 0x10;
    case ITEM_STAFF_LATONA:
        return 0xFF;
    default:
        return 0x11;
    }
}

int GetUnitMagBy2Range(struct Unit * unit)
{
    (void)unit;
    return 5;
}

static void ResetWorld(void)
{
    s32 i;
    memset(sUnits, 0, sizeof(sUnits));
    memset(sUnitAllocated, 0, sizeof(sUnitAllocated));
    memset(sCharacterData, 0, sizeof(sCharacterData));
    memset(sClassData, 0, sizeof(sClassData));
    memset(sMapRows, 0, sizeof(sMapRows));
    memset(sHiddenRows, 0, sizeof(sHiddenRows));
    for (i = 0; i < MAP_H; i++)
    {
        sMapPtrs[i] = sMapRows[i];
        sHiddenPtrs[i] = sHiddenRows[i];
    }
    gBmMapUnit = sMapPtrs;
    gBmMapHidden = sHiddenPtrs;
    gBmMapSize.x = MAP_W;
    gBmMapSize.y = MAP_H;
    gPlaySt.faction = FACTION_BLUE;
    gPlaySt.chapterVisionRange = 0;
    gActiveUnit = NULL;
    gActiveUnitId = 0;
    gActiveUnitMoveOrigin.x = 0;
    gActiveUnitMoveOrigin.y = 0;
    gBmSt.gameStateBits = 0;
}

static void SetupUnit(int depId, u8 charId, u8 classId, s8 x, s8 y, s8 curHp, s8 maxHp, u32 state)
{
    struct Unit * unit = &sUnits[depId];
    sCharacterData[depId].number = charId;
    sClassData[depId].number = classId;
    unit->pCharacterData = &sCharacterData[depId];
    unit->pClassData = &sClassData[depId];
    unit->index = (s8)depId;
    unit->state = state;
    unit->xPos = x;
    unit->yPos = y;
    unit->curHP = curHp;
    unit->maxHP = maxHp;
    sUnitAllocated[depId] = 1;
    if (x >= 0 && x < MAP_W && y >= 0 && y < MAP_H)
        sMapRows[y][x] = (u8)depId;
}

static struct BattleUnit MakeBattleUnit(int depId, s8 x, s8 y, short baseCrit)
{
    struct BattleUnit bu;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleCritRate = baseCrit;
    bu.hpInitial = sUnits[depId].curHP;
    return bu;
}

static short CritAfter(int depId, s8 x, s8 y)
{
    struct BattleUnit bu = MakeBattleUnit(depId, x, y, 10);
    ApplySkillRawCritBonus(&bu);
    return bu.battleCritRate;
}

static short CritAfterWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY)
{
    struct BattleUnit bu = MakeBattleUnit(depId, x, y, 10);
    struct BattleUnit other = MakeBattleUnit(otherDepId, otherX, otherY, 10);
    ApplySkillRawCritBonusWithOther(&bu, &other);
    return bu.battleCritRate;
}

static void SetHiddenActive(int depId)
{
    struct Unit * unit = &sUnits[depId];
    if (unit->xPos >= 0 && unit->xPos < MAP_W && unit->yPos >= 0 && unit->yPos < MAP_H)
        sMapRows[unit->yPos][unit->xPos] = 0;
    unit->state |= US_HIDDEN;
    gActiveUnit = unit;
    gActiveUnitId = (u8)depId;
}

static void ClearActive(void)
{
    gActiveUnit = NULL;
    gActiveUnitId = 0;
}

static void SetVisibleActive(int depId)
{
    struct Unit * unit = &sUnits[depId];
    if (unit->xPos >= 0 && unit->xPos < MAP_W && unit->yPos >= 0 && unit->yPos < MAP_H)
        sMapRows[unit->yPos][unit->xPos] = 0;
    unit->state &= ~US_HIDDEN;
    gActiveUnit = unit;
    gActiveUnitId = (u8)depId;
    gActiveUnitMoveOrigin.x = unit->xPos;
    gActiveUnitMoveOrigin.y = unit->yPos;
}

static void SetVisiblePrepActive(int depId)
{
    SetVisibleActive(depId);
    gBmSt.gameStateBits |= BM_FLAG_PREPSCREEN;
}

static void SetHiddenPrepActive(int depId)
{
    SetHiddenActive(depId);
    gActiveUnitMoveOrigin.x = sUnits[depId].xPos;
    gActiveUnitMoveOrigin.y = sUnits[depId].yPos;
    gBmSt.gameStateBits |= BM_FLAG_PREPSCREEN;
}

static void SetLinkArena(s8 enabled)
{
    if (enabled)
        gBmSt.gameStateBits |= BM_FLAG_LINKARENA;
    else
        gBmSt.gameStateBits &= ~BM_FLAG_LINKARENA;
}

void setUp(void) {}
void tearDown(void) {}

static void test_adapter_seth_adjacent_to_eirika(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_eirika_adjacent_to_seth(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
}

static void test_adapter_all_four_neighbors(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        ResetWorld();
        SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
        SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, (s8)(5 + offsets[i][0]), (s8)(5 + offsets[i][1]), 30, 30, 0);
        TEST_ASSERT_EQUAL_INT_MESSAGE(15, CritAfter(1, 5, 5), "neighbor direction");
    }
}

static void test_adapter_diagonal_and_distance_two(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 6, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 7, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_wrong_partner_enemy_and_ineligible(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_FRANZ, CLASS_PALADIN, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_DEAD);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_RESCUED);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_NOT_DEPLOYED);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_BIT16);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_acted_partner_still_qualifies(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_HAS_MOVED);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_multiple_neighbors_apply_once(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_map_edge(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 0, 0, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 0, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 0, 0));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 1, 0));
}

static void test_adapter_absent_map(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    gBmMapUnit = NULL;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    gBmMapUnit = sMapPtrs;
    gBmMapSize.x = 0;
    gBmMapSize.y = 0;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_stale_map_entry_rejected(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 9, 30, 30, 0);
    sMapRows[4][5] = 2;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_simulated_movement_into_range(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 2, 2, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
    TEST_ASSERT_EQUAL_INT(10, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].yPos);
}

static void test_adapter_simulated_movement_out_of_range(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 8, 8));
    TEST_ASSERT_EQUAL_INT(10, CritAfterWithOther(2, 5, 4, 1, 8, 8));
    TEST_ASSERT_EQUAL_INT(5, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(5, sUnits[1].yPos);
}

static void test_adapter_repeated_previews_do_not_accumulate_or_mutate(void)
{
    struct Unit before[ADAPTER_MAX_ID];
    u8 mapBefore[MAP_H][MAP_W];
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    memcpy(before, sUnits, sizeof(before));
    memcpy(mapBefore, sMapRows, sizeof(mapBefore));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(0, memcmp(before, sUnits, sizeof(before)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(mapBefore, sMapRows, sizeof(mapBefore)));
}

static void test_adapter_invalid_inputs(void)
{
    struct BattleUnit bu;
    ResetWorld();
    ApplySkillRawCritBonus(NULL);
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    memset(&bu, 0, sizeof(bu));
    bu.unit.pCharacterData = NULL;
    bu.battleCritRate = 10;
    ApplySkillRawCritBonus(&bu);
    TEST_ASSERT_EQUAL_INT(10, bu.battleCritRate);
    ApplySkillRawCritBonusWithOther(NULL, NULL);
    ApplySkillRawCritBonusWithOther(&bu, NULL);
    TEST_ASSERT_EQUAL_INT(10, bu.battleCritRate);
}

static void test_adapter_hidden_active_partner_preserved_both_directions(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(1);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
}

static void test_adapter_hidden_partner_not_double_counted_when_map_entry_remains(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    sUnits[2].state |= US_HIDDEN;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_hidden_partner_cancellation_restores_map_path_only(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    sUnits[2].state &= ~US_HIDDEN;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    sMapRows[4][5] = 2;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_hidden_partner_stale_or_missing_context_ignored(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    gActiveUnitId = 99;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    ClearActive();
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(1);
    sMapRows[4][5] = 0;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    sUnits[2].xPos = 99;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    sUnits[2].xPos = 5;
    gBmMapUnit = NULL;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    gBmMapUnit = sMapPtrs;
    gBmMapSize.x = 0;
    gBmMapSize.y = 0;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_hidden_partner_prospective_position_into_and_out_of_range(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 2, 2, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 8, 8));
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].yPos);

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenActive(1);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(10, CritAfter(2, 8, 8));
    TEST_ASSERT_EQUAL_INT(5, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(5, sUnits[1].yPos);
}

static void test_adapter_hidden_partner_spent_canto_and_rescued(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_UNSELECTABLE);
    SetHiddenActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_CANTOING);
    SetHiddenActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_RESCUED);
    SetHiddenActive(2);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
}

static void test_adapter_unavailable_beneficiaries_get_no_adjacency(void)
{
    static const u32 states[] = { US_DEAD, US_NOT_DEPLOYED, US_BIT16, US_RESCUED, US_RESCUED | US_HIDDEN };
    s32 i;
    for (i = 0; i < 5; i++)
    {
        ResetWorld();
        SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, states[i]);
        SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, CritAfter(1, 5, 5), "seth beneficiary");
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, CritAfterWithOther(1, 5, 5, 2, 5, 4), "seth beneficiary with other");

        ResetWorld();
        SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
        SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, states[i]);
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, CritAfter(2, 5, 4), "eirika beneficiary");
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, CritAfterWithOther(2, 5, 4, 1, 5, 5), "eirika beneficiary with other");
    }
}

static void test_adapter_hidden_and_acted_beneficiaries_still_get_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, US_HIDDEN);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, US_HAS_MOVED);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, US_UNSELECTABLE);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_HIDDEN);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
}

static void test_adapter_spent_and_hidden_partners_via_map_and_other(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_UNSELECTABLE);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_HIDDEN);
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
}

static void test_adapter_prep_visible_first_view_both_directions(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(1);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
}

static void test_adapter_prep_first_view_reopen_and_cancel_both_directions(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    sUnits[2].state |= US_HIDDEN;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    sUnits[2].state &= ~US_HIDDEN;
    sMapRows[4][5] = 2;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(1);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    sUnits[1].state |= US_HIDDEN;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    sUnits[1].state &= ~US_HIDDEN;
    sMapRows[5][5] = 1;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
}

static void test_adapter_prep_visible_active_requires_prep_context(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisibleActive(2);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetHiddenPrepActive(2);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
}

static void test_adapter_prep_visible_active_stale_unrelated_and_invalid(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 9, 30, 30, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(3);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(2);
    gActiveUnitMoveOrigin.x = 0;
    gActiveUnitMoveOrigin.y = 0;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(2);
    gBmMapUnit = NULL;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    gBmMapUnit = sMapPtrs;
    sMapRows[4][5] = 2;
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(0x82);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, US_RESCUED);
    SetVisiblePrepActive(2);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetVisiblePrepActive(2);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 8, 8));
}

static void test_adapter_red_hidden_active_partner_both_directions(void)
{
    ResetWorld();
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 8, 6, 30, 30, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 6, 16, 16, 0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(0x82, 8, 6));
    SetHiddenActive(0x83);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(0x82, 8, 6));

    ResetWorld();
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 8, 6, 30, 30, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 6, 16, 16, 0);
    SetHiddenActive(0x82);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(0x83, 9, 6));
}

static void test_adapter_red_prep_visible_active_partner(void)
{
    ResetWorld();
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 8, 6, 30, 30, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 9, 6, 16, 16, 0);
    SetVisiblePrepActive(0x82);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(0x83, 9, 6));
    gActiveUnitId = 0x83;
    TEST_ASSERT_EQUAL_INT(10, CritAfter(0x83, 9, 6));
}

static void test_adapter_link_arena_excludes_adjacency_both_entry_points(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, 30, 30, 0);
    SetLinkArena(0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(1, 5, 5, 2, 5, 4));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));

    SetLinkArena(1);
    TEST_ASSERT_EQUAL_INT(10, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(10, CritAfter(2, 5, 4));
    TEST_ASSERT_EQUAL_INT(10, CritAfterWithOther(1, 5, 5, 2, 5, 4));
    TEST_ASSERT_EQUAL_INT(10, CritAfterWithOther(2, 5, 4, 1, 5, 5));

    SetLinkArena(0);
    TEST_ASSERT_EQUAL_INT(15, CritAfter(1, 5, 5));
    TEST_ASSERT_EQUAL_INT(15, CritAfterWithOther(2, 5, 4, 1, 5, 5));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_adapter_seth_adjacent_to_eirika);
    RUN_TEST(test_adapter_eirika_adjacent_to_seth);
    RUN_TEST(test_adapter_all_four_neighbors);
    RUN_TEST(test_adapter_diagonal_and_distance_two);
    RUN_TEST(test_adapter_wrong_partner_enemy_and_ineligible);
    RUN_TEST(test_adapter_acted_partner_still_qualifies);
    RUN_TEST(test_adapter_multiple_neighbors_apply_once);
    RUN_TEST(test_adapter_map_edge);
    RUN_TEST(test_adapter_absent_map);
    RUN_TEST(test_adapter_stale_map_entry_rejected);
    RUN_TEST(test_adapter_simulated_movement_into_range);
    RUN_TEST(test_adapter_simulated_movement_out_of_range);
    RUN_TEST(test_adapter_repeated_previews_do_not_accumulate_or_mutate);
    RUN_TEST(test_adapter_invalid_inputs);
    RUN_TEST(test_adapter_hidden_active_partner_preserved_both_directions);
    RUN_TEST(test_adapter_hidden_partner_not_double_counted_when_map_entry_remains);
    RUN_TEST(test_adapter_hidden_partner_cancellation_restores_map_path_only);
    RUN_TEST(test_adapter_hidden_partner_stale_or_missing_context_ignored);
    RUN_TEST(test_adapter_hidden_partner_prospective_position_into_and_out_of_range);
    RUN_TEST(test_adapter_hidden_partner_spent_canto_and_rescued);
    RUN_TEST(test_adapter_unavailable_beneficiaries_get_no_adjacency);
    RUN_TEST(test_adapter_hidden_and_acted_beneficiaries_still_get_adjacency);
    RUN_TEST(test_adapter_spent_and_hidden_partners_via_map_and_other);
    RUN_TEST(test_adapter_prep_visible_first_view_both_directions);
    RUN_TEST(test_adapter_prep_first_view_reopen_and_cancel_both_directions);
    RUN_TEST(test_adapter_prep_visible_active_requires_prep_context);
    RUN_TEST(test_adapter_prep_visible_active_stale_unrelated_and_invalid);
    RUN_TEST(test_adapter_red_hidden_active_partner_both_directions);
    RUN_TEST(test_adapter_red_prep_visible_active_partner);
    RUN_TEST(test_adapter_link_arena_excludes_adjacency_both_entry_points);
    return UNITY_END();
}
