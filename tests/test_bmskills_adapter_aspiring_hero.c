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

static struct BattleUnit MakeBattleUnit(int depId, s8 x, s8 y, short hit, short avoid)
{
    struct BattleUnit bu;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleCritRate = 0;
    bu.battleHitRate = hit;
    bu.battleAvoidRate = avoid;
    bu.hpInitial = sUnits[depId].curHP;
    return bu;
}

static void ApplyPair(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY, short hit, short avoid, short * outHit, short * outAvoid)
{
    struct BattleUnit bu = MakeBattleUnit(depId, x, y, hit, avoid);
    struct BattleUnit other = MakeBattleUnit(otherDepId, otherX, otherY, 80, 20);
    ApplySkillRawCritBonusWithOther(&bu, &other);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
}

static void ApplySingle(int depId, s8 x, s8 y, short hit, short avoid, short * outHit, short * outAvoid)
{
    struct BattleUnit bu = MakeBattleUnit(depId, x, y, hit, avoid);
    ApplySkillRawCritBonus(&bu);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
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

static void SetVisiblePrepActive(int depId)
{
    struct Unit * unit = &sUnits[depId];
    if (unit->xPos >= 0 && unit->xPos < MAP_W && unit->yPos >= 0 && unit->yPos < MAP_H)
        sMapRows[unit->yPos][unit->xPos] = 0;
    unit->state &= ~US_HIDDEN;
    gActiveUnit = unit;
    gActiveUnitId = (u8)depId;
    gActiveUnitMoveOrigin.x = unit->xPos;
    gActiveUnitMoveOrigin.y = unit->yPos;
    gBmSt.gameStateBits |= BM_FLAG_PREPSCREEN;
}

static void SetFogHidden(int depId, u8 visionRange)
{
    struct Unit * unit = &sUnits[depId];
    if (unit->xPos >= 0 && unit->xPos < MAP_W && unit->yPos >= 0 && unit->yPos < MAP_H)
    {
        sMapRows[unit->yPos][unit->xPos] = 0;
        sHiddenRows[unit->yPos][unit->xPos] |= HIDDEN_BIT_UNIT;
    }
    unit->state |= US_BIT9;
    gPlaySt.chapterVisionRange = visionRange;
}

static void SetHiddenBits(s8 x, s8 y, u8 bits)
{
    if (x >= 0 && x < MAP_W && y >= 0 && y < MAP_H)
        sHiddenRows[y][x] |= bits;
}

void setUp(void) {}
void tearDown(void) {}

static void test_isolated_holder_attacker_gets_modifiers_and_foe_unchanged(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);

    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);

    ApplyPair(0x82, 4, 7, 1, 4, 5, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    TEST_ASSERT_EQUAL_INT(20, avoid);
}

static void test_isolated_holder_defender_role(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 6, 20, 20, 0);

    ApplyPair(0x82, 5, 6, 1, 5, 5, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    TEST_ASSERT_EQUAL_INT(20, avoid);
    ApplyPair(1, 5, 5, 0x82, 5, 6, 70, 6, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(0, avoid);
}

static void test_low_avoid_floored_at_zero(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);

    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 6, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(0, avoid);
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 10, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(0, avoid);
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 0, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(0, avoid);
}

static void test_ranged_combat_qualifies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 8, 20, 20, 0);

    ApplyPair(1, 4, 5, 0x82, 4, 8, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
}

static void test_blocker_beside_holder_in_each_direction(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        short hit, avoid;
        ResetWorld();
        SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
        SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 10, 20, 20, 0);
        SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, (s8)(5 + offsets[i][0]), (s8)(5 + offsets[i][1]), 30, 30, 0);
        ApplyPair(1, 5, 5, 0x82, 5, 10, 70, 25, &hit, &avoid);
        TEST_ASSERT_EQUAL_INT_MESSAGE(70, hit, "holder direction");
        TEST_ASSERT_EQUAL_INT_MESSAGE(25, avoid, "holder direction");
    }
}

static void test_blocker_beside_only_opponent_denies(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        short hit, avoid;
        ResetWorld();
        SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
        SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 6, 5, 20, 20, 0);
        if (offsets[i][0] == -1 && offsets[i][1] == 0)
            continue;
        SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, (s8)(6 + offsets[i][0]), (s8)(5 + offsets[i][1]), 30, 30, 0);
        ApplyPair(1, 4, 5, 0x82, 6, 5, 70, 25, &hit, &avoid);
        TEST_ASSERT_EQUAL_INT_MESSAGE(70, hit, "opponent direction");
        TEST_ASSERT_EQUAL_INT_MESSAGE(25, avoid, "opponent direction");
    }
}

static void test_diagonal_blockers_do_not_deny(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 6, 30, 30, 0);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_PALADIN, 6, 8, 30, 30, 0);
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
}

static void test_map_edge_isolated_and_blocked(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 0, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 0, 2, 20, 20, 0);
    ApplyPair(1, 0, 0, 0x82, 0, 2, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 0, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 0, 2, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 1, 0, 30, 30, 0);
    ApplyPair(1, 0, 0, 0x82, 0, 2, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_excluded_blockers_do_not_deny(void)
{
    static const u32 states[] = { US_DEAD, US_RESCUED, US_NOT_DEPLOYED, US_BIT16 };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        short hit, avoid;
        ResetWorld();
        SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
        SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
        SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, states[i]);
        ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
        TEST_ASSERT_EQUAL_INT_MESSAGE(90, hit, "excluded blocker");
        TEST_ASSERT_EQUAL_INT_MESSAGE(15, avoid, "excluded blocker");
    }
}

static void test_acted_blockers_deny(void)
{
    static const u32 states[] = { US_HAS_MOVED, US_UNSELECTABLE, US_CANTOING };
    s32 i;
    for (i = 0; i < 3; i++)
    {
        short hit, avoid;
        ResetWorld();
        SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
        SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
        SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, states[i]);
        ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
        TEST_ASSERT_EQUAL_INT_MESSAGE(70, hit, "acted blocker");
    }
}

static void test_red_deployment_ids(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x83, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    ApplyPair(0x82, 5, 5, 0x83, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_simulated_movement_into_and_out_of_isolation(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2, 2, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    ApplyPair(1, 8, 8, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(2, sUnits[1].yPos);
}

static void test_actor_stale_starting_tile_does_not_block_opponent(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
    ApplyPair(0x82, 5, 5, 1, 8, 8, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    ApplyPair(1, 8, 8, 0x82, 5, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
}

static void test_invalid_map_context_never_grants(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    gBmMapUnit = NULL;
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);

    gBmMapUnit = sMapPtrs;
    gBmMapSize.x = 0;
    gBmMapSize.y = 0;
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    sMapPtrs[5] = NULL;
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);

    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    ApplyPair(1, -1, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
}

static void test_stale_map_entry_rejected(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 9, 9, 30, 30, 0);
    sMapRows[5][6] = 2;
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
}

static void test_hidden_active_blocker_denies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    SetHiddenActive(2);
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    gActiveUnitId = 99;
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
}

static void test_prep_visible_active_blocker_denies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 30, 30, 0);
    SetVisiblePrepActive(2);
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
}

static void test_single_entry_point_and_link_arena_do_not_grant(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    ApplySingle(1, 4, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);

    gBmSt.gameStateBits |= BM_FLAG_LINKARENA;
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    gBmSt.gameStateBits &= ~BM_FLAG_LINKARENA;
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
}

static void test_repeated_previews_do_not_mutate_or_accumulate(void)
{
    struct Unit before[ADAPTER_MAX_ID];
    u8 mapBefore[MAP_H][MAP_W];
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    memcpy(before, sUnits, sizeof(before));
    memcpy(mapBefore, sMapRows, sizeof(mapBefore));
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(0, memcmp(before, sUnits, sizeof(before)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(mapBefore, sMapRows, sizeof(mapBefore)));
}

static void test_fog_hidden_third_unit_beside_foe_denies_both_roles(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 8, 5, 30, 30, 0);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ApplyPair(0x82, 7, 5, 1, 6, 5, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    TEST_ASSERT_EQUAL_INT(20, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 8, 5, 30, 30, 0);
    SetFogHidden(0x83, 5);
    TEST_ASSERT_EQUAL_INT(0, sMapRows[5][8]);
    TEST_ASSERT_EQUAL_INT(HIDDEN_BIT_UNIT, sHiddenRows[5][8]);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ApplyPair(0x82, 7, 5, 1, 6, 5, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    TEST_ASSERT_EQUAL_INT(20, avoid);
}

static void test_fog_hidden_unit_and_trap_bit_denies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 8, 5, 30, 30, 0);
    SetFogHidden(0x83, 5);
    SetHiddenBits(8, 5, HIDDEN_BIT_TRAP);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_fog_hidden_blocker_beside_only_holder_denies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 6, 6, 30, 30, 0);
    SetFogHidden(0x83, 5);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ApplyPair(0x82, 7, 5, 1, 6, 5, 80, 20, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(80, hit);
    TEST_ASSERT_EQUAL_INT(20, avoid);
}

static void test_fog_empty_and_trap_only_allow(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    gPlaySt.chapterVisionRange = 5;
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    gPlaySt.chapterVisionRange = 5;
    SetHiddenBits(8, 5, HIDDEN_BIT_TRAP);
    SetHiddenBits(6, 6, HIDDEN_BIT_TRAP);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
}

static void test_fog_hidden_diagonal_and_distant_allow(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 30, 30, 0);
    SetFogHidden(0x83, 5);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 10, 10, 30, 30, 0);
    SetFogHidden(0x83, 5);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
}

static void test_fog_hidden_map_edge(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 0, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 0, 2, 20, 20, 0);
    gPlaySt.chapterVisionRange = 5;
    ApplyPair(1, 0, 0, 0x82, 0, 2, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 0, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 0, 2, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 1, 0, 30, 30, 0);
    SetFogHidden(0x83, 5);
    ApplyPair(1, 0, 0, 0x82, 0, 2, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_red_phase_third_unit_on_unit_map_denies(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 8, 5, 30, 30, 0);
    gPlaySt.faction = FACTION_RED;
    gPlaySt.chapterVisionRange = 5;
    sUnits[0x83].state |= US_BIT9;
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_fog_movement_into_and_out_of_isolation(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_SETH, CLASS_PALADIN, 6, 6, 30, 30, 0);
    SetFogHidden(0x83, 5);
    ApplyPair(1, 4, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    TEST_ASSERT_EQUAL_INT(4, sUnits[1].xPos);
    TEST_ASSERT_EQUAL_INT(5, sUnits[1].yPos);
}

static void test_missing_hidden_map_under_fog_suppresses(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    gPlaySt.chapterVisionRange = 5;
    gBmMapHidden = NULL;
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 7, 5, 20, 20, 0);
    gPlaySt.chapterVisionRange = 5;
    sHiddenPtrs[5] = NULL;
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    sHiddenPtrs[5] = sHiddenRows[5];
    ApplyPair(1, 6, 5, 0x82, 7, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
}

static void test_excluded_opponent_never_grants(void)
{
    static const u32 states[] = { US_DEAD, US_RESCUED, US_NOT_DEPLOYED, US_BIT16 };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        short hit, avoid;
        ResetWorld();
        SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
        SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, states[i]);
        ApplyPair(1, 4, 5, 0x82, 4, 7, 70, 25, &hit, &avoid);
        TEST_ASSERT_EQUAL_INT_MESSAGE(70, hit, "excluded opponent");
        TEST_ASSERT_EQUAL_INT_MESSAGE(25, avoid, "excluded opponent");
    }
}

static void test_same_tile_and_unresolved_fighter_ids_never_grant(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    ApplyPair(1, 5, 5, 0x82, 5, 5, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ResetWorld();
    SetupUnit(0xFF, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    ApplyPair(0xFF, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0xFF, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    ApplyPair(1, 5, 5, 0xFF, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_unresolvable_adjacent_occupancy_suppresses(void)
{
    short hit, avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    sMapRows[5][6] = 0xFF;
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, 20, 20, 0);
    sMapRows[5][6] = 0x99;
    ApplyPair(1, 5, 5, 0x82, 5, 9, 70, 25, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_isolated_holder_attacker_gets_modifiers_and_foe_unchanged);
    RUN_TEST(test_isolated_holder_defender_role);
    RUN_TEST(test_low_avoid_floored_at_zero);
    RUN_TEST(test_ranged_combat_qualifies);
    RUN_TEST(test_blocker_beside_holder_in_each_direction);
    RUN_TEST(test_blocker_beside_only_opponent_denies);
    RUN_TEST(test_diagonal_blockers_do_not_deny);
    RUN_TEST(test_map_edge_isolated_and_blocked);
    RUN_TEST(test_excluded_blockers_do_not_deny);
    RUN_TEST(test_acted_blockers_deny);
    RUN_TEST(test_red_deployment_ids);
    RUN_TEST(test_simulated_movement_into_and_out_of_isolation);
    RUN_TEST(test_actor_stale_starting_tile_does_not_block_opponent);
    RUN_TEST(test_invalid_map_context_never_grants);
    RUN_TEST(test_stale_map_entry_rejected);
    RUN_TEST(test_hidden_active_blocker_denies);
    RUN_TEST(test_prep_visible_active_blocker_denies);
    RUN_TEST(test_single_entry_point_and_link_arena_do_not_grant);
    RUN_TEST(test_repeated_previews_do_not_mutate_or_accumulate);
    RUN_TEST(test_fog_hidden_third_unit_beside_foe_denies_both_roles);
    RUN_TEST(test_fog_hidden_unit_and_trap_bit_denies);
    RUN_TEST(test_fog_hidden_blocker_beside_only_holder_denies);
    RUN_TEST(test_fog_empty_and_trap_only_allow);
    RUN_TEST(test_fog_hidden_diagonal_and_distant_allow);
    RUN_TEST(test_fog_hidden_map_edge);
    RUN_TEST(test_red_phase_third_unit_on_unit_map_denies);
    RUN_TEST(test_fog_movement_into_and_out_of_isolation);
    RUN_TEST(test_missing_hidden_map_under_fog_suppresses);
    RUN_TEST(test_excluded_opponent_never_grants);
    RUN_TEST(test_same_tile_and_unresolved_fighter_ids_never_grant);
    RUN_TEST(test_unresolvable_adjacent_occupancy_suppresses);
    return UNITY_END();
}
