#define MIXED_FULL_TEST_HACK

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
struct ProcCmd gProcScr_SkillPhaseHealDisplay[1];
struct Unit * gActiveUnit;
u8 gActiveUnitId;
struct Vec2 gActiveUnitMoveOrigin;
struct BmSt gBmSt;

static int sProcDummy;
static s32 sAddHpCalls;
static u16 sAddHpDepIds[16];
static s16 sAddHpAmounts[16];
static s32 sProcStartBlockingCalls;
static struct SkillPhaseDisplayQueue sCapturedQueue;
static s32 sDisplayHandoffCount;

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
    if (unit == NULL)
        return;
    if (sAddHpCalls < 16)
    {
        sAddHpDepIds[sAddHpCalls] = (u16)unit->index;
        sAddHpAmounts[sAddHpCalls] = (s16)amount;
    }
    sAddHpCalls++;
    unit->curHP = (s8)((s32)unit->curHP + (s32)amount);
}

ProcPtr Proc_StartBlocking(const struct ProcCmd * script, ProcPtr parent)
{
    (void)script;
    (void)parent;
    sProcStartBlockingCalls++;
    return (ProcPtr)&sProcDummy;
}

void SkillPhaseHealDisplay_Fill(ProcPtr proc, const struct SkillPhaseDisplayQueue * queue)
{
    (void)proc;
    sDisplayHandoffCount++;
    if (queue != NULL)
        sCapturedQueue = *queue;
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
    memset(gGenericBuffer, 0, sizeof(gGenericBuffer));
    sAddHpCalls = 0;
    memset(sAddHpDepIds, 0, sizeof(sAddHpDepIds));
    memset(sAddHpAmounts, 0, sizeof(sAddHpAmounts));
    sProcStartBlockingCalls = 0;
    memset(&sCapturedQueue, 0, sizeof(sCapturedQueue));
    sDisplayHandoffCount = 0;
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

static short CritDelta(int depId, s8 x, s8 y)
{
    struct BattleUnit bu;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    ApplySkillRawCritBonus(&bu);
    return bu.battleCritRate;
}

static short CritDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    return bu.battleCritRate;
}

static void StatsDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY, short * outHit, short * outAvoid, short * outCrit)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
    *outCrit = bu.battleCritRate;
}

static void HitAvoidDeltaWithOther(int depId, s8 x, s8 y, int otherDepId, s8 otherX, s8 otherY, short * outHit, short * outAvoid)
{
    struct BattleUnit bu;
    struct BattleUnit other;
    bu.unit = sUnits[depId];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.weapon = 0;
    bu.battleHitRate = 70;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 0;
    bu.hpInitial = sUnits[depId].curHP;
    other.unit = sUnits[otherDepId];
    other.unit.xPos = otherX;
    other.unit.yPos = otherY;
    other.weapon = 0;
    other.battleHitRate = 80;
    other.battleAvoidRate = 20;
    other.battleCritRate = 0;
    other.hpInitial = sUnits[otherDepId].curHP;
    ApplySkillRawCritBonusWithOther(&bu, &other);
    *outHit = bu.battleHitRate;
    *outAvoid = bu.battleAvoidRate;
}

static void test_mixed_full_isolated_eirika_gets_hit_and_avoid_modifiers(void)
{
    short hit;
    short avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    HitAvoidDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(90, hit);
    TEST_ASSERT_EQUAL_INT(15, avoid);
    HitAvoidDeltaWithOther(0x82, 4, 7, 1, 4, 5, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_mixed_full_blocked_eirika_keeps_raw_stats(void)
{
    short hit;
    short avoid;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    HitAvoidDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
}

static void test_mixed_full_blocked_eirika_keeps_hit_avoid_and_adjacency_crit(void)
{
    short hit;
    short avoid;
    short crit;
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, 20, 20, 0);
    SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    StatsDeltaWithOther(1, 4, 5, 0x82, 4, 7, &hit, &avoid, &crit);
    TEST_ASSERT_EQUAL_INT(70, hit);
    TEST_ASSERT_EQUAL_INT(25, avoid);
    TEST_ASSERT_EQUAL_INT(5, crit);
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(1, 4, 5, 0x82, 4, 7));
}

void setUp(void) {}
void tearDown(void) {}

static void test_mixed_full_catalog_validates_with_all_effect_tables(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacencyAndIsolation(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        sMixedFullCritEffects, SKILL_MIXED_FULL_CRIT_COUNT,
        sMixedFullPhaseEffects, SKILL_MIXED_FULL_PHASE_COUNT,
        sMixedFullAdjacencyEffects, SKILL_MIXED_FULL_ADJACENCY_COUNT,
        sMixedFullIsolationEffects, SKILL_MIXED_FULL_ISOLATION_COUNT));
}

static void test_mixed_full_phase_heals_wounded_seth_once_in_prologue_setup(void)
{
    u16 depId;
    u8 delta;

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(0, StartPhaseSkillHealDisplay((ProcPtr)&sProcDummy));

    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_UINT16(1, sAddHpDepIds[0]);
    TEST_ASSERT_EQUAL_INT(3, sAddHpAmounts[0]);
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(30, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(1, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(1, sDisplayHandoffCount);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sCapturedQueue));
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sCapturedQueue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(1, depId);
    TEST_ASSERT_EQUAL_INT(3, delta);
}

static void test_mixed_full_wounded_seth_adjacent_to_eirika_gets_blood_fury_plus_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(15, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
}

static void test_mixed_full_eirika_adjacent_to_seth_gets_adjacency_only(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(2, 4, 5, 1, 4, 4));
}

static void test_mixed_full_full_health_and_distant_seth_get_no_blood_fury(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(5, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
}

static void test_mixed_full_rescued_beneficiary_keeps_blood_fury_without_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_RESCUED | US_HIDDEN);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);

    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(10, CritDeltaWithOther(1, 4, 4, 2, 4, 5));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, US_RESCUED | US_HIDDEN);
    TEST_ASSERT_EQUAL_INT(0, CritDelta(2, 4, 5));
}

static void test_mixed_full_hidden_and_acted_beneficiaries_still_qualify(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_HIDDEN);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_CANTOING);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_UNSELECTABLE);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
}

static void test_mixed_full_link_arena_keeps_blood_fury_without_adjacency(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(15, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(5, CritDeltaWithOther(2, 4, 5, 1, 4, 4));

    gBmSt.gameStateBits |= BM_FLAG_LINKARENA;
    TEST_ASSERT_EQUAL_INT(10, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(10, CritDeltaWithOther(1, 4, 4, 2, 4, 5));
    TEST_ASSERT_EQUAL_INT(0, CritDelta(2, 4, 5));
    TEST_ASSERT_EQUAL_INT(0, CritDeltaWithOther(2, 4, 5, 1, 4, 4));

    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 30, 30, 0);
    TEST_ASSERT_EQUAL_INT(15, CritDelta(1, 4, 4));
    TEST_ASSERT_EQUAL_INT(5, CritDelta(2, 4, 5));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_mixed_full_catalog_validates_with_all_effect_tables);
    RUN_TEST(test_mixed_full_phase_heals_wounded_seth_once_in_prologue_setup);
    RUN_TEST(test_mixed_full_wounded_seth_adjacent_to_eirika_gets_blood_fury_plus_adjacency);
    RUN_TEST(test_mixed_full_eirika_adjacent_to_seth_gets_adjacency_only);
    RUN_TEST(test_mixed_full_full_health_and_distant_seth_get_no_blood_fury);
    RUN_TEST(test_mixed_full_rescued_beneficiary_keeps_blood_fury_without_adjacency);
    RUN_TEST(test_mixed_full_hidden_and_acted_beneficiaries_still_qualify);
    RUN_TEST(test_mixed_full_link_arena_keeps_blood_fury_without_adjacency);
    RUN_TEST(test_mixed_full_isolated_eirika_gets_hit_and_avoid_modifiers);
    RUN_TEST(test_mixed_full_blocked_eirika_keeps_raw_stats);
    RUN_TEST(test_mixed_full_blocked_eirika_keeps_hit_avoid_and_adjacency_crit);
    return UNITY_END();
}
