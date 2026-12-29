#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"

#define ADAPTER_MAX_UNITS 62
#define ADAPTER_EVENT_MAX 256

#define ADAPTER_CHAR_GENERIC 50
#define ADAPTER_CLASS_GENERIC 1

static struct Unit sUnits[ADAPTER_MAX_UNITS];
static u8 sUnitAllocated[ADAPTER_MAX_UNITS];
static struct CharacterData sCharacterData[ADAPTER_MAX_UNITS];
static struct ClassData sClassData[ADAPTER_MAX_UNITS];

static s32 sAddHpCalls;
static u16 sAddHpDepIds[ADAPTER_EVENT_MAX];
static s16 sAddHpAmounts[ADAPTER_EVENT_MAX];

static s32 sGetUnitMaxHpCalls;
static s32 sGetUnitMaxHpOnInvalid;
static s32 sGetUnitMaxHpBonus;

static s32 sProcStartBlockingCalls;
static ProcPtr sProcStartBlockingResult;
static s32 sProcStarted;

static s32 sAddHpBeforeProc;
static s32 sAddHpAfterProc;

static struct SkillPhaseDisplayQueue sCapturedQueue;
static s32 sDisplayHandoffCount;

u8 gGenericBuffer[0x2000];
struct PlaySt gPlaySt;
struct Unit * gActiveUnit;
u8 gActiveUnitId;
struct Vec2 gActiveUnitMoveOrigin;
struct BmSt gBmSt;
struct Vec2 gBmMapSize;
u8 ** gBmMapUnit;
u8 ** gBmMapHidden;
struct ProcCmd gProcScr_SkillPhaseHealDisplay[1];

static int sProcDummy;

struct Unit * GetUnit(int id)
{
    if (id < 1 || id > ADAPTER_MAX_UNITS)
        return NULL;
    if (!sUnitAllocated[id - 1])
        return NULL;
    return &sUnits[id - 1];
}

int GetUnitMaxHp(struct Unit * unit)
{
    if (unit != NULL && !UNIT_IS_VALID(unit))
        sGetUnitMaxHpOnInvalid = 1;
    sGetUnitMaxHpCalls++;
    if (unit == NULL)
        return 0;
    return unit->maxHP + sGetUnitMaxHpBonus;
}

void AddUnitHp(struct Unit * unit, int amount)
{
    s32 slot;

    if (unit == NULL)
        return;

    slot = sAddHpCalls;
    if (slot < ADAPTER_EVENT_MAX)
    {
        sAddHpDepIds[slot] = (u16)unit->index;
        sAddHpAmounts[slot] = (s16)amount;
    }
    sAddHpCalls++;

    unit->curHP = (s8)((s32)unit->curHP + (s32)amount);

    if (sProcStarted)
        sAddHpAfterProc++;
    else
        sAddHpBeforeProc++;
}

ProcPtr Proc_StartBlocking(const struct ProcCmd * script, ProcPtr parent)
{
    (void)script;
    (void)parent;
    sProcStartBlockingCalls++;
    sProcStarted = 1;
    return sProcStartBlockingResult;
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
    memset(sUnits, 0, sizeof(sUnits));
    memset(sUnitAllocated, 0, sizeof(sUnitAllocated));
    memset(sCharacterData, 0, sizeof(sCharacterData));
    memset(sClassData, 0, sizeof(sClassData));

    sAddHpCalls = 0;
    memset(sAddHpDepIds, 0, sizeof(sAddHpDepIds));
    memset(sAddHpAmounts, 0, sizeof(sAddHpAmounts));

    sGetUnitMaxHpCalls = 0;
    sGetUnitMaxHpOnInvalid = 0;
    sGetUnitMaxHpBonus = 0;

    sProcStartBlockingCalls = 0;
    sProcStartBlockingResult = (ProcPtr)&sProcDummy;
    sProcStarted = 0;

    sAddHpBeforeProc = 0;
    sAddHpAfterProc = 0;

    memset(&sCapturedQueue, 0, sizeof(sCapturedQueue));
    sDisplayHandoffCount = 0;

    memset(gGenericBuffer, 0, sizeof(gGenericBuffer));
    gPlaySt.faction = FACTION_BLUE;
    gPlaySt.chapterVisionRange = 0;
    gActiveUnit = NULL;
    gActiveUnitId = 0;
    gActiveUnitMoveOrigin.x = 0;
    gActiveUnitMoveOrigin.y = 0;
    gBmSt.gameStateBits = 0;
}

static void SetupUnit(u16 depId, u8 charId, u8 classId, s8 x, s8 y, s8 curHp, s8 maxHp, u32 state)
{
    struct Unit * unit = &sUnits[depId - 1];

    sCharacterData[depId - 1].number = charId;
    sClassData[depId - 1].number = classId;
    unit->pCharacterData = &sCharacterData[depId - 1];
    unit->pClassData = &sClassData[depId - 1];
    unit->index = (s8)depId;
    unit->state = state;
    unit->xPos = x;
    unit->yPos = y;
    unit->curHP = curHp;
    unit->maxHP = maxHp;
    sUnitAllocated[depId - 1] = 1;
}

static s8 RunAdapter(void)
{
    return StartPhaseSkillHealDisplay((ProcPtr)&sProcDummy);
}

static s32 CountAddHpForDepId(u16 depId)
{
    s32 i;
    s32 count = 0;

    for (i = 0; i < sAddHpCalls; i++)
    {
        if (sAddHpDepIds[i] == depId)
            count++;
    }

    return count;
}

static s16 GetAddHpAmountForDepId(u16 depId)
{
    s32 i;

    for (i = 0; i < sAddHpCalls; i++)
    {
        if (sAddHpDepIds[i] == depId)
            return sAddHpAmounts[i];
    }

    return -1;
}

static s32 ExtractQueuePlayback(u16 * outDepIds, u8 * outDeltas, s32 maxCount)
{
    s32 count = 0;
    u16 depId;
    u8 delta;

    while (count < maxCount)
    {
        if (!SkillPhaseDisplayPeekNext(&sCapturedQueue, &depId, &delta))
            break;
        outDepIds[count] = depId;
        outDeltas[count] = delta;
        SkillPhaseDisplayConsume(&sCapturedQueue);
        count++;
    }

    return count;
}

static void SetupOneOwnerManyRecipients(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, ADAPTER_CLASS_GENERIC, 5, 5, 20, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 4, 13, 30, 0);
    SetupUnit(3, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 6, 5, 10, 20, 0);
    SetupUnit(4, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 4, 5, 24, 25, 0);
    SetupUnit(5, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 7, 10, 18, 0);
    SetupUnit(6, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 3, 16, 16, 0);
    SetupUnit(7, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 1, 10, 20, 0);
}

void setUp(void) {}
void tearDown(void) {}

void test_adapter_one_owner_heals_many_recipients_with_distinct_deltas(void)
{
    SetupOneOwnerManyRecipients();

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(4, sAddHpCalls);

    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(3, GetAddHpAmountForDepId(2));
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(3));
    TEST_ASSERT_EQUAL_INT(2, GetAddHpAmountForDepId(3));
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(4));
    TEST_ASSERT_EQUAL_INT(1, GetAddHpAmountForDepId(4));
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(5));
    TEST_ASSERT_EQUAL_INT(1, GetAddHpAmountForDepId(5));

    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(1));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(6));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(7));

    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(12, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(25, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(11, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(16, sUnits[5].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[6].curHP);

    TEST_ASSERT_EQUAL_INT(1, sDisplayHandoffCount);
    TEST_ASSERT_EQUAL_INT(4, SkillPhaseDisplayCount(&sCapturedQueue));
}

void test_adapter_all_hp_changes_precede_display_proc(void)
{
    SetupOneOwnerManyRecipients();

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(4, sAddHpBeforeProc);
    TEST_ASSERT_EQUAL_INT(0, sAddHpAfterProc);
    TEST_ASSERT_EQUAL_INT(1, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(1, sProcStarted);
}

void test_adapter_queue_contents_and_deployment_order_playback(void)
{
    u16 expectedDepIds[4] = { 2, 3, 4, 5 };
    u8 expectedDeltas[4] = { 3, 2, 1, 1 };
    u16 actualDepId;
    u8 actualDelta;
    s32 iterations = 0;
    s32 i;

    SetupOneOwnerManyRecipients();

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());
    TEST_ASSERT_EQUAL_INT(4, SkillPhaseDisplayCount(&sCapturedQueue));

    for (i = 0; i < 4; i++)
    {
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, SkillPhaseDisplayPeekNext(&sCapturedQueue, &actualDepId, &actualDelta), "peek");
        TEST_ASSERT_EQUAL_INT_MESSAGE(expectedDepIds[i], actualDepId, "depId order");
        TEST_ASSERT_EQUAL_INT_MESSAGE(expectedDeltas[i], actualDelta, "delta");
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, SkillPhaseDisplayConsume(&sCapturedQueue), "consume");
        iterations++;
    }

    TEST_ASSERT_EQUAL_INT(4, iterations);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayPeekNext(&sCapturedQueue, &actualDepId, &actualDelta));
}

void test_adapter_heals_from_effective_max_hp(void)
{
    ResetWorld();
    sGetUnitMaxHpBonus = 10;
    SetupUnit(1, CHARACTER_EIRIKA, ADAPTER_CLASS_GENERIC, 5, 5, 30, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 4, 13, 20, 0);

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(3, GetAddHpAmountForDepId(2));
    TEST_ASSERT_EQUAL_INT(16, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(1));
    TEST_ASSERT_EQUAL_INT(30, sUnits[0].curHP);
}

void test_adapter_highest_value_overlap_does_not_stack(void)
{
    ResetWorld();
    SetupUnit(1, ADAPTER_CHAR_GENERIC, CLASS_CLERIC, 5, 5, 20, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, CLASS_CLERIC, 6, 5, 20, 20, 0);
    SetupUnit(3, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 6, 13, 30, 0);

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(3));
    TEST_ASSERT_EQUAL_INT(3, GetAddHpAmountForDepId(3));
    TEST_ASSERT_EQUAL_INT(16, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(1));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sCapturedQueue));
}

void test_adapter_two_wounded_owners_heal_each_other(void)
{
    ResetWorld();
    SetupUnit(1, ADAPTER_CHAR_GENERIC, CLASS_CLERIC, 5, 5, 10, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, CLASS_CLERIC, 5, 6, 10, 20, 0);

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(2, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(1));
    TEST_ASSERT_EQUAL_INT(2, GetAddHpAmountForDepId(1));
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(2, GetAddHpAmountForDepId(2));
    TEST_ASSERT_EQUAL_INT(12, sUnits[0].curHP);
    TEST_ASSERT_EQUAL_INT(12, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(2, SkillPhaseDisplayCount(&sCapturedQueue));
}

void test_adapter_skips_ineligible_and_zero_value_recipients(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, ADAPTER_CLASS_GENERIC, 5, 5, 20, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 4, 10, 20, US_DEAD);
    SetupUnit(3, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 6, 5, 10, 20, US_RESCUED);
    SetupUnit(4, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 4, 5, 20, 20, 0);
    SetupUnit(5, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 7, 3, 5, 0);
    SetupUnit(6, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 3, 10, 20, 0);

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(6));
    TEST_ASSERT_EQUAL_INT(2, GetAddHpAmountForDepId(6));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(3));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(4));
    TEST_ASSERT_EQUAL_INT(0, CountAddHpForDepId(5));
    TEST_ASSERT_EQUAL_INT(12, sUnits[5].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(10, sUnits[2].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[3].curHP);
    TEST_ASSERT_EQUAL_INT(3, sUnits[4].curHP);
    TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayCount(&sCapturedQueue));
}

void test_adapter_no_display_proc_without_hp_changes(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, ADAPTER_CLASS_GENERIC, 5, 5, 20, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 4, 20, 20, 0);

    TEST_ASSERT_EQUAL_INT(1, RunAdapter());

    TEST_ASSERT_EQUAL_INT(0, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(0, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(0, sDisplayHandoffCount);
}

void test_adapter_hp_preserved_when_proc_start_blocking_fails(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_EIRIKA, ADAPTER_CLASS_GENERIC, 5, 5, 20, 20, 0);
    SetupUnit(2, ADAPTER_CHAR_GENERIC, ADAPTER_CLASS_GENERIC, 5, 4, 10, 20, 0);
    sProcStartBlockingResult = NULL;

    TEST_ASSERT_EQUAL_INT(1, RunAdapter());

    TEST_ASSERT_EQUAL_INT(1, sAddHpCalls);
    TEST_ASSERT_EQUAL_INT(1, CountAddHpForDepId(2));
    TEST_ASSERT_EQUAL_INT(2, GetAddHpAmountForDepId(2));
    TEST_ASSERT_EQUAL_INT(12, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(1, sProcStartBlockingCalls);
    TEST_ASSERT_EQUAL_INT(0, sDisplayHandoffCount);
    TEST_ASSERT_EQUAL_INT(1, sAddHpBeforeProc);
    TEST_ASSERT_EQUAL_INT(0, sAddHpAfterProc);
}

void test_adapter_queue_reflects_commits_independent_of_generic_buffer(void)
{
    u16 queueDepIds[8];
    u8 queueDeltas[8];
    s32 queueCount;
    s32 i;

    SetupOneOwnerManyRecipients();

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    memset(gGenericBuffer, 0xFF, sizeof(gGenericBuffer));

    queueCount = ExtractQueuePlayback(queueDepIds, queueDeltas, 8);

    TEST_ASSERT_EQUAL_INT(sAddHpCalls, queueCount);
    for (i = 0; i < queueCount; i++)
    {
        TEST_ASSERT_EQUAL_INT(sAddHpDepIds[i], queueDepIds[i]);
        TEST_ASSERT_EQUAL_INT(sAddHpAmounts[i], queueDeltas[i]);
    }
}

void test_adapter_max_capacity_62_owners_heal_full_roster(void)
{
    u16 expectedDepIds[62];
    u8 expectedDeltas[62];
    u16 actualDepId;
    u8 actualDelta;
    s32 iterations = 0;
    s32 i;
    s32 depId;

    ResetWorld();
    for (depId = 1; depId <= 62; depId++)
    {
        s32 col = (depId - 1) % 8;
        s32 row = (depId - 1) / 8;
        SetupUnit((u16)depId, ADAPTER_CHAR_GENERIC, CLASS_CLERIC, (s8)col, (s8)row, 8, 20, 0);
    }

    TEST_ASSERT_EQUAL_INT(0, RunAdapter());

    TEST_ASSERT_EQUAL_INT(62, sAddHpCalls);
    for (depId = 1; depId <= 62; depId++)
    {
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, CountAddHpForDepId((u16)depId), "commit count");
        TEST_ASSERT_EQUAL_INT_MESSAGE(2, GetAddHpAmountForDepId((u16)depId), "delta");
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, sUnits[depId - 1].curHP, "final hp");
    }

    TEST_ASSERT_EQUAL_INT(62, SkillPhaseDisplayCount(&sCapturedQueue));

    for (i = 0; i < 62; i++)
    {
        expectedDepIds[i] = (u16)(i + 1);
        expectedDeltas[i] = 2;
    }

    for (i = 0; i < 62; i++)
    {
        TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayPeekNext(&sCapturedQueue, &actualDepId, &actualDelta));
        TEST_ASSERT_EQUAL_INT(expectedDepIds[i], actualDepId);
        TEST_ASSERT_EQUAL_INT(expectedDeltas[i], actualDelta);
        TEST_ASSERT_EQUAL_INT(1, SkillPhaseDisplayConsume(&sCapturedQueue));
        iterations++;
    }

    TEST_ASSERT_EQUAL_INT(62, iterations);
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseDisplayPeekNext(&sCapturedQueue, &actualDepId, &actualDelta));
}

void test_adapter_apply_check_rejects_invalid_unit_before_max_hp_read(void)
{
    u8 activeFaction = FACTION_BLUE;

    ResetWorld();
    sUnitAllocated[0] = 1;
    sUnits[0].index = 1;
    sUnits[0].pClassData = &sClassData[0];
    sUnits[0].pCharacterData = NULL;

    sGetUnitMaxHpCalls = 0;
    sGetUnitMaxHpOnInvalid = 0;

    TEST_ASSERT_EQUAL_INT(0, SkillPhaseStartApplyCheckLive(1, 3, &activeFaction));
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseStartApplyCheckLive(0, 3, &activeFaction));
    TEST_ASSERT_EQUAL_INT(0, SkillPhaseStartApplyCheckLive(99, 3, &activeFaction));
    TEST_ASSERT_EQUAL_INT(0, sGetUnitMaxHpCalls);
    TEST_ASSERT_EQUAL_INT(0, sGetUnitMaxHpOnInvalid);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_adapter_one_owner_heals_many_recipients_with_distinct_deltas);
    RUN_TEST(test_adapter_all_hp_changes_precede_display_proc);
    RUN_TEST(test_adapter_queue_contents_and_deployment_order_playback);
    RUN_TEST(test_adapter_heals_from_effective_max_hp);
    RUN_TEST(test_adapter_highest_value_overlap_does_not_stack);
    RUN_TEST(test_adapter_two_wounded_owners_heal_each_other);
    RUN_TEST(test_adapter_skips_ineligible_and_zero_value_recipients);
    RUN_TEST(test_adapter_no_display_proc_without_hp_changes);
    RUN_TEST(test_adapter_hp_preserved_when_proc_start_blocking_fails);
    RUN_TEST(test_adapter_queue_reflects_commits_independent_of_generic_buffer);
    RUN_TEST(test_adapter_max_capacity_62_owners_heal_full_roster);
    RUN_TEST(test_adapter_apply_check_rejects_invalid_unit_before_max_hp_read);
    return UNITY_END();
}