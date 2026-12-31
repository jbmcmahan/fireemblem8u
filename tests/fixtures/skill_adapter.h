#ifndef TESTS_FIXTURES_SKILL_ADAPTER_H
#define TESTS_FIXTURES_SKILL_ADAPTER_H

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

#ifndef FE8U_HOST_STUB_BMUNIT_H
const s8 * GetUnitMovementCost(struct Unit * unit)
{
    switch (gPlaySt.chapterWeatherId)
    {
    case WEATHER_RAIN:
        return unit->pClassData->pMovCostTable[1];
    case WEATHER_SNOW:
    case WEATHER_SNOWSTORM:
        return unit->pClassData->pMovCostTable[2];
    default:
        return unit->pClassData->pMovCostTable[0];
    }
}
#endif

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

#ifndef FE8U_HOST_STUB_BMITEM_H
int GetItemRequiredExp(int item)
{
    switch (GetItemIndex(item))
    {
    case ITEM_SWORD_IRON:
    case ITEM_AXE_IRON:
        return WPN_EXP_E;
    case ITEM_SWORD_STEEL:
        return WPN_EXP_D;
    case ITEM_SWORD_SILVER:
        return WPN_EXP_A;
    default:
        return WPN_EXP_0;
    }
}

int GetWeaponLevelFromExp(int exp)
{
    if (exp < WPN_EXP_E)
        return WPN_LEVEL_0;
    if (exp < WPN_EXP_D)
        return WPN_LEVEL_E;
    if (exp < WPN_EXP_C)
        return WPN_LEVEL_D;
    if (exp < WPN_EXP_B)
        return WPN_LEVEL_C;
    if (exp < WPN_EXP_A)
        return WPN_LEVEL_B;
    if (exp < WPN_EXP_S)
        return WPN_LEVEL_A;
    return WPN_LEVEL_S;
}

int GetItemWeaponEffect(int item)
{
    if (GetItemIndex(item) == ITEM_DARK_ECLIPSE)
        return WPN_EFFECT_HPHALVE;
    return 0;
}
#endif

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

#endif
