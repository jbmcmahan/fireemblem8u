#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_phase_display.h"

void setUp(void) {}
void tearDown(void) {}

static void TestCapacities(void)
{
    TEST_ASSERT_EQUAL_INT32(62, SkillPhaseDisplayCapacity(0x00));
    TEST_ASSERT_EQUAL_INT32(50, SkillPhaseDisplayCapacity(0x80));
    TEST_ASSERT_EQUAL_INT32(20, SkillPhaseDisplayCapacity(0x40));
    TEST_ASSERT_EQUAL_INT32(5, SkillPhaseDisplayCapacity(0xC0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCapacity(0x01));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCapacity(0xFF));
}

static void TestFirstDepIds(void)
{
    TEST_ASSERT_EQUAL_UINT16(1, SkillPhaseDisplayFirstDepId(0x00));
    TEST_ASSERT_EQUAL_UINT16(0x81, SkillPhaseDisplayFirstDepId(0x80));
    TEST_ASSERT_EQUAL_UINT16(0x41, SkillPhaseDisplayFirstDepId(0x40));
    TEST_ASSERT_EQUAL_UINT16(0xC1, SkillPhaseDisplayFirstDepId(0xC0));
}

static void TestInitRejectsInvalidFaction(void)
{
    struct SkillPhaseDisplayQueue queue;

    memset(&queue, 0xFF, sizeof(queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayInit(NULL, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayInit(&queue, 0x01));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayInit(&queue, 0xFF));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_UINT8(0x00, queue.faction);
    TEST_ASSERT_EQUAL_UINT8(0, queue.cursor);
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCount(&queue));
}

static void TestEmptyQueueHasNoNext(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    depId = 0xBEEF;
    delta = 0xEE;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(0xBEEF, depId);
    TEST_ASSERT_EQUAL_UINT8(0xEE, delta);
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCount(&queue));
}

static void TestOneHealedRecipient(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 5, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCount(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(5, depId);
    TEST_ASSERT_EQUAL_UINT8(3, delta);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCount(&queue));
}

static void TestMultipleRecipientsPlayBackInAscendingOrder(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 20, 4));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 3, 2));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 12, 6));
    TEST_ASSERT_EQUAL_INT32(3, SkillPhaseDisplayCount(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(3, depId);
    TEST_ASSERT_EQUAL_UINT8(2, delta);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(12, depId);
    TEST_ASSERT_EQUAL_UINT8(6, delta);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(20, depId);
    TEST_ASSERT_EQUAL_UINT8(4, delta);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
}

static void TestMultipleSourcesProduceOnePresentation(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 9, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 9, 4));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCount(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(9, depId);
    TEST_ASSERT_EQUAL_UINT8(7, delta);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
}

static void TestRecordRejectsZeroAndNegativeDeltas(void)
{
    struct SkillPhaseDisplayQueue queue;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 5, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 5, -2));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCount(&queue));
}

static void TestRecordRejectsInvalidDeploymentIds(void)
{
    struct SkillPhaseDisplayQueue queue;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 63, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0x81, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0xFF, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 62, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCount(NULL));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x80));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0x80, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0xB3, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0xB2, 3));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x40));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0x40, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0x55, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0x54, 3));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0xC0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0xC0, 3));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 0xC6, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0xC5, 3));
}

static void TestRecordRejectsOverflow(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 4, 200));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayRecord(&queue, 4, 56));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT8(200, delta);
}

static void TestMaximumBlueCapacity(void)
{
    struct SkillPhaseDisplayQueue queue;
    s32 i;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));

    for (i = 1; i <= 62; i++)
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, (u16)i, 1));

    TEST_ASSERT_EQUAL_INT32(62, SkillPhaseDisplayCount(&queue));

    for (i = 1; i <= 62; i++)
    {
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
        TEST_ASSERT_EQUAL_UINT16((u16)i, depId);
        TEST_ASSERT_EQUAL_UINT8(1, delta);
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    }

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
}

static void TestEnemyAndNpcDeploymentIds(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x80));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0x90, 5));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0x81, 2));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(0x81, depId);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(0x90, depId);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x40));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 0x45, 3));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(0x45, depId);
    TEST_ASSERT_EQUAL_UINT8(3, delta);
}

static void TestReconstructHp(void)
{
    s16 original;
    s16 finalHp;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayReconstructHp(20, 7, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT16(13, original);
    TEST_ASSERT_EQUAL_INT16(20, finalHp);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayReconstructHp(30, 1, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT16(29, original);
    TEST_ASSERT_EQUAL_INT16(30, finalHp);

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(20, 0, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(20, 20, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(20, 25, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(0, 1, &original, &finalHp));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(20, 7, NULL, &finalHp));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayReconstructHp(20, 7, &original, NULL));
}

static void TestPeekDoesNotConsume(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 7, 3));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(7, depId);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(7, depId);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
}

#define TEST_STATE_HIDDEN (1 << 0)
#define TEST_STATE_DEAD (1 << 2)
#define TEST_STATE_NOT_DEPLOYED (1 << 3)
#define TEST_STATE_RESCUED (1 << 5)
#define TEST_STATE_UNDER_A_ROOF (1 << 7)
#define TEST_STATE_BIT9 (1 << 9)
#define TEST_STATE_BIT16 (1 << 16)
#define TEST_REJECT_STATE_MASK (TEST_STATE_HIDDEN | TEST_STATE_BIT9 | TEST_STATE_UNDER_A_ROOF | TEST_STATE_DEAD | TEST_STATE_NOT_DEPLOYED | TEST_STATE_RESCUED | TEST_STATE_BIT16)
#define TEST_STATUS_NONE 0
#define TEST_STATUS_POISON 1
#define TEST_STATUS_SLEEP 2
#define TEST_STATUS_SILENCED 3
#define TEST_STATUS_BERSERK 4
#define TEST_STATUS_RECOVER 10
#define TEST_STATUS_PETRIFY 11
#define TEST_STATUS_13 13

static s8 TestValidateStub(s32 state, s32 xPos, s32 yPos, s32 curHp, s32 maxHp, u8 delta, u8 spriteHidden, u8 hasCharacter, u8 hasClass, u8 factionMatches)
{
    return SkillPhaseDisplayValidateRecipient(hasCharacter, hasClass, factionMatches, state, TEST_REJECT_STATE_MASK, xPos, yPos, 30, 20, curHp, maxHp, delta, spriteHidden);
}

struct StubUnit
{
    u16 depId;
    s32 state;
    s32 xPos;
    s32 yPos;
    s32 curHp;
    s32 maxHp;
    u8 spriteHiddenFlag;
    u8 hasCharacter;
    u8 hasClass;
    u8 faction;
    s32 fog;
};

struct StubMuConfig
{
    const void * mu;
};

struct StubMu
{
    struct StubUnit * unitRef;
    s32 slot;
    u8 muSlot;
    u8 configSlot;
    struct StubMuConfig * config;
    s32 state;
    s32 released;
};

struct StubWorld
{
    struct StubUnit * units;
    s32 unitCount;
    s32 chapterVisionRange;
    s32 mapWidth;
    s32 mapHeight;
    s32 gameLock;
    s32 hideCount;
    s32 showCount;
    s32 releaseCount;
    s32 animCount;
    u16 animDepIds[16];
    s16 animOriginals[16];
    u8 animDeltas[16];
    s32 cameraCount;
    s32 cameraX;
    s32 cameraY;
    s32 cameraHistoryX[16];
    s32 cameraHistoryY[16];
    s32 cameraEffectDepId;
    s32 cameraEffectFog;
    s32 cameraEffectSpriteHidden;
    struct StubUnit battleActorCopy;
    s8 battleActorIndex;
    struct StubMu mus[16];
    struct StubMuConfig configs[16];
    s32 muCount;
    struct StubMu * registeredMu;
    const void * mapAnimActorUnit;
    const void * mapAnimActorBu;
    s32 battleActorIdentity;
};

static struct StubWorld * gStubWorld;

static struct StubUnit MakeUnit(u16 depId, s32 state, s32 xPos, s32 yPos, s32 curHp, s32 maxHp, u8 spriteHiddenFlag, u8 hasCharacter, u8 hasClass, u8 faction, s32 fog)
{
    struct StubUnit unit;
    unit.depId = depId;
    unit.state = state;
    unit.xPos = xPos;
    unit.yPos = yPos;
    unit.curHp = curHp;
    unit.maxHp = maxHp;
    unit.spriteHiddenFlag = spriteHiddenFlag;
    unit.hasCharacter = hasCharacter;
    unit.hasClass = hasClass;
    unit.faction = faction;
    unit.fog = fog;
    return unit;
}

static struct StubUnit * StubFindUnit(u16 depId)
{
    s32 i;
    if (gStubWorld == NULL)
        return NULL;
    for (i = 0; i < gStubWorld->unitCount; i++)
    {
        if (gStubWorld->units[i].depId == depId)
            return &gStubWorld->units[i];
    }
    return NULL;
}

static s8 StubGetRecipient(u16 depId, u8 faction, struct SkillPhaseDisplayRecipient * outRecipient)
{
    struct StubUnit * unit;
    if (gStubWorld == NULL || outRecipient == NULL)
        return 0;
    unit = StubFindUnit(depId);
    if (unit == NULL)
        return 0;
    outRecipient->hasCharacterData = unit->hasCharacter;
    outRecipient->hasClassData = unit->hasClass;
    outRecipient->factionMatches = unit->faction == faction;
    outRecipient->state = unit->state;
    outRecipient->rejectStateMask = TEST_REJECT_STATE_MASK;
    outRecipient->xPos = unit->xPos;
    outRecipient->yPos = unit->yPos;
    outRecipient->mapWidth = gStubWorld->mapWidth;
    outRecipient->mapHeight = gStubWorld->mapHeight;
    outRecipient->curHp = unit->curHp;
    outRecipient->maxHp = unit->maxHp;
    outRecipient->spriteHidden = unit->spriteHiddenFlag != 0;
    outRecipient->chapterVisionRange = gStubWorld->chapterVisionRange;
    outRecipient->hasFogMap = 1;
    outRecipient->fogValue = unit->fog;
    return 1;
}

static void StubMoveCamera(void * context, s32 xPos, s32 yPos)
{
    struct StubUnit * unit;
    (void)context;
    if (gStubWorld == NULL)
        return;
    gStubWorld->cameraCount += 1;
    gStubWorld->cameraX = xPos;
    gStubWorld->cameraY = yPos;
    if (gStubWorld->cameraCount <= 16)
    {
        gStubWorld->cameraHistoryX[gStubWorld->cameraCount - 1] = xPos;
        gStubWorld->cameraHistoryY[gStubWorld->cameraCount - 1] = yPos;
    }
    if (gStubWorld->cameraEffectDepId != 0)
    {
        unit = StubFindUnit((u16)gStubWorld->cameraEffectDepId);
        if (unit != NULL)
        {
            unit->fog = gStubWorld->cameraEffectFog;
            unit->spriteHiddenFlag = (u8)gStubWorld->cameraEffectSpriteHidden;
        }
    }
}

static void StubHideSprite(u16 depId)
{
    struct StubUnit * unit;
    if (gStubWorld == NULL)
        return;
    gStubWorld->hideCount += 1;
    unit = StubFindUnit(depId);
    if (unit != NULL)
        unit->spriteHiddenFlag = 0x80;
}

static void StubShowSprite(u16 depId)
{
    struct StubUnit * unit;
    if (gStubWorld == NULL)
        return;
    unit = StubFindUnit(depId);
    if (unit == NULL || unit->spriteHiddenFlag == 0)
        return;
    gStubWorld->showCount += 1;
    unit->spriteHiddenFlag = 0;
}

static struct StubMu * StubGetMu(s32 lookupIndex)
{
    s32 i;
    if (gStubWorld == NULL || lookupIndex < 0)
        return NULL;
    for (i = 0; i < gStubWorld->muCount; i++)
    {
        if (gStubWorld->mus[i].slot == lookupIndex)
            return &gStubWorld->mus[i];
    }
    return NULL;
}

static struct StubMu * StubAllocMu(struct StubUnit * unitRef)
{
    s32 lookupIndex;
    s32 i;
    if (gStubWorld == NULL || unitRef == NULL || gStubWorld->muCount >= 16)
        return NULL;
    for (lookupIndex = 0; lookupIndex < 4; lookupIndex++)
    {
        s32 used = 0;
        for (i = 0; i < gStubWorld->muCount; i++)
        {
            if (gStubWorld->mus[i].slot == lookupIndex)
                used = 1;
        }
        if (!used)
            break;
    }
    if (lookupIndex >= 4)
        return NULL;
    gStubWorld->mus[gStubWorld->muCount].unitRef = unitRef;
    gStubWorld->mus[gStubWorld->muCount].slot = lookupIndex;
    gStubWorld->mus[gStubWorld->muCount].muSlot = (u8)lookupIndex;
    gStubWorld->mus[gStubWorld->muCount].configSlot = (u8)(lookupIndex + 1);
    gStubWorld->mus[gStubWorld->muCount].config = &gStubWorld->configs[gStubWorld->muCount];
    gStubWorld->configs[gStubWorld->muCount].mu = &gStubWorld->mus[gStubWorld->muCount];
    gStubWorld->mus[gStubWorld->muCount].state = 1;
    gStubWorld->mus[gStubWorld->muCount].released = 0;
    gStubWorld->muCount += 1;
    return &gStubWorld->mus[gStubWorld->muCount - 1];
}

static void StubAddUnrelatedMu(struct StubUnit * unitRef)
{
    (void)StubAllocMu(unitRef);
}

static void StubReleaseMuEntry(struct StubMu * mu)
{
    if (mu == NULL)
        return;
    mu->slot = -1;
    mu->state = 0;
    mu->released = 1;
    gStubWorld->releaseCount += 1;
}

static s32 StubHasActiveMuFor(struct StubUnit * unitRef)
{
    s32 i;
    if (gStubWorld == NULL || unitRef == NULL)
        return 0;
    for (i = 0; i < gStubWorld->muCount; i++)
    {
        if (!gStubWorld->mus[i].released && gStubWorld->mus[i].slot >= 0 && gStubWorld->mus[i].unitRef == unitRef)
            return 1;
    }
    return 0;
}

static s32 StubActiveMuCount(void)
{
    s32 i;
    s32 count;
    if (gStubWorld == NULL)
        return 0;
    count = 0;
    for (i = 0; i < gStubWorld->muCount; i++)
    {
        if (!gStubWorld->mus[i].released && gStubWorld->mus[i].slot >= 0)
            count += 1;
    }
    return count;
}

static void StubStartHealAnim(u16 depId, s16 originalHp, u8 delta)
{
    struct StubUnit * unit;
    if (gStubWorld == NULL)
        return;
    if (gStubWorld->animCount < 16)
    {
        gStubWorld->animDepIds[gStubWorld->animCount] = depId;
        gStubWorld->animOriginals[gStubWorld->animCount] = originalHp;
        gStubWorld->animDeltas[gStubWorld->animCount] = delta;
    }
    gStubWorld->animCount += 1;
    gStubWorld->gameLock = 1;
    unit = StubFindUnit(depId);
    if (unit == NULL)
        return;
    gStubWorld->battleActorCopy = *unit;
    gStubWorld->battleActorIndex = (s8)(u8)unit->depId;
    gStubWorld->mapAnimActorUnit = &gStubWorld->battleActorCopy;
    gStubWorld->mapAnimActorBu = &gStubWorld->battleActorIdentity;
    gStubWorld->registeredMu = StubAllocMu(&gStubWorld->battleActorCopy);
}

static void StubReleaseMovingSprite(u16 depId)
{
    struct SkillPhaseDisplayMovingSprite candidate;
    s32 lookupIndex;
    if (gStubWorld == NULL || gStubWorld->registeredMu == NULL)
        return;
    for (lookupIndex = 0; lookupIndex < SKILL_PHASE_DISPLAY_MU_MAX_COUNT; lookupIndex++)
    {
        struct StubMu * mu;
        mu = StubGetMu(lookupIndex);
        if (mu == NULL)
            continue;
        candidate.lookupIndex = lookupIndex;
        candidate.mu = mu;
        candidate.registeredMu = gStubWorld->registeredMu;
        candidate.muUnit = mu->unitRef;
        candidate.battleActorUnit = &gStubWorld->battleActorCopy;
        candidate.liveUnit = StubFindUnit(depId);
        candidate.actorUnit = gStubWorld->mapAnimActorUnit;
        candidate.actorBu = gStubWorld->mapAnimActorBu;
        candidate.battleActor = &gStubWorld->battleActorIdentity;
        candidate.config = mu->config;
        candidate.configMu = mu->config != NULL ? mu->config->mu : NULL;
        candidate.muSlot = mu->muSlot;
        candidate.configSlot = mu->configSlot;
        candidate.state = mu->state;
        if (SkillPhaseDisplayShouldReleaseMovingSprite(depId, gStubWorld->battleActorIndex, &candidate))
            StubReleaseMuEntry(mu);
        if (mu == gStubWorld->registeredMu)
            return;
    }
}

static s32 StubGameLock(void)
{
    if (gStubWorld == NULL)
        return 0;
    return gStubWorld->gameLock;
}

static const struct SkillPhaseDisplayEngine gStubEngine = {
    StubGetRecipient,
    StubMoveCamera,
    StubHideSprite,
    StubShowSprite,
    StubStartHealAnim,
    StubReleaseMovingSprite,
    StubGameLock,
};

struct DisplaySession
{
    struct SkillPhaseDisplayQueue queue;
    u8 displayActive;
    u16 hiddenDepId;
    struct SkillPhaseDisplayCleanup cleanup;
};

static void SessionInit(struct DisplaySession * session, struct StubWorld * world, u8 faction)
{
    gStubWorld = world;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&session->queue, faction));
    session->displayActive = 0;
    session->hiddenDepId = 0;
}

static s8 SessionRunOnce(struct DisplaySession * session)
{
    s8 result;
    result = SkillPhaseDisplayStepCheck(&session->queue, &gStubEngine);
    if (result != SKILL_PHASE_DISPLAY_STEP_DONE)
        return result;
    result = SkillPhaseDisplayStepWatch(&session->queue, &gStubEngine, session);
    if (result != SKILL_PHASE_DISPLAY_STEP_DONE)
        return result;
    return SkillPhaseDisplayStepDisplay(&session->queue, &session->displayActive, &session->hiddenDepId, &gStubEngine, NULL);
}

static void SessionPlayAll(struct DisplaySession * session)
{
    s32 iteration;
    for (iteration = 0; iteration < 128; iteration++)
    {
        s8 result;
        result = SessionRunOnce(session);
        if (result == SKILL_PHASE_DISPLAY_STEP_END)
            return;
        if (result == SKILL_PHASE_DISPLAY_STEP_SKIP)
            continue;
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldWaitForAnim(session->displayActive, gStubWorld->gameLock));
        gStubWorld->gameLock = 0;
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session->displayActive, &session->hiddenDepId, &gStubEngine));
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&session->queue));
    }
    TEST_FAIL_MESSAGE("display loop did not finish");
}

static void StubWorldInit(struct StubWorld * world, struct StubUnit * units, s32 unitCount, s32 chapterVisionRange, s32 mapWidth, s32 mapHeight)
{
    memset(world, 0, sizeof(*world));
    gStubWorld = world;
    world->units = units;
    world->unitCount = unitCount;
    world->chapterVisionRange = chapterVisionRange;
    world->mapWidth = mapWidth;
    world->mapHeight = mapHeight;
}
static void TestHiddenRecipientStillConsumedOnce(void)
{
    struct SkillPhaseDisplayQueue queue;
    u16 depId;
    u8 delta;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayInit(&queue, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 2, 2));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&queue, 8, 4));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(2, depId);
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_HIDDEN, 5, 6, 12, 20, delta, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(8, depId);
    TEST_ASSERT_EQUAL_INT32(1, TestValidateStub(0, 5, 6, 14, 20, delta, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&queue));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPeekNext(&queue, &depId, &delta));
}

static void TestDepIdIsValidForFaction(void)
{
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(1, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(62, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(0, 0x00));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(63, 0x00));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(0x81, 0x80));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(0xB2, 0x80));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(0x80, 0x80));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(0xB3, 0x80));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(0x54, 0x40));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(0x55, 0x40));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayDepIdIsValidForFaction(0xC5, 0xC0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(0xC6, 0xC0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayDepIdIsValidForFaction(1, 0x01));
}

static void TestValidateRecipientAcceptsVisible(void)
{
    TEST_ASSERT_EQUAL_INT32(1, TestValidateStub(0, 0, 0, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(1, TestValidateStub(0, 29, 19, 2, 20, 1, 0, 1, 1, 1));
}

static void TestValidateRecipientRejectsHiddenStates(void)
{
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_HIDDEN, 5, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_BIT9, 5, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_UNDER_A_ROOF, 5, 6, 14, 20, 4, 0, 1, 1, 1));
}

static void TestValidateRecipientRejectsUnavailableAndRescued(void)
{
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_DEAD, 5, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_NOT_DEPLOYED, 5, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_RESCUED, 5, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(TEST_STATE_BIT16, 5, 6, 14, 20, 4, 0, 1, 1, 1));
}

static void TestValidateRecipientRejectsInvalidCoordinates(void)
{
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, -1, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, -1, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 30, 6, 14, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 20, 14, 20, 4, 0, 1, 1, 1));
}

static void TestValidateRecipientRejectsMissingDataWrongFactionAndHiddenSprite(void)
{
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 4, 0, 0, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 4, 0, 1, 0, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 4, 0, 1, 1, 0));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 4, 0x80, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 4, 1, 1, 1, 1));
}

static void TestValidateRecipientRejectsInvalidHp(void)
{
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 0, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 20, 0, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 4, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 3, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 21, 20, 4, 0, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT32(0, TestValidateStub(0, 5, 6, 14, 0, 4, 0, 1, 1, 1));
}

static void TestFogVisibility(void)
{
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayIsFogHidden(0, 1, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayIsFogHidden(0, 0, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayIsFogHidden(8, 1, 1));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayIsFogHidden(8, 1, 0));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayIsFogHidden(8, 0, 1));
}

static void TestClearRecoverStatusPreservesOtherStatuses(void)
{
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_NONE, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_PETRIFY, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_PETRIFY, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_SILENCED, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_SILENCED, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_SLEEP, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_SLEEP, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_POISON, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_POISON, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_BERSERK, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_BERSERK, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_13, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_13, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_NONE, SkillPhaseDisplayClearRecoverStatus(TEST_STATUS_NONE, TEST_STATUS_RECOVER, TEST_STATUS_NONE));
}

static void TestHealAnimValidationBoundaries(void)
{
    s16 originalHp;
    s16 finalHp;
    u8 statusIndex;

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayHealAnimIsValid(13, 7, 20));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayHealAnimIsValid(10, 10, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(13, 8, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(10, 11, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(0, 1, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(-1, 1, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(10, 0, 20));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayHealAnimIsValid(10, 1, 0));

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayReconstructHp(20, 7, &originalHp, &finalHp));
    TEST_ASSERT_EQUAL_INT16(13, originalHp);
    TEST_ASSERT_EQUAL_INT16(20, finalHp);

    statusIndex = TEST_STATUS_POISON;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(originalHp, 7, 20, TEST_STATUS_POISON, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_POISON, statusIndex);
}

static void TestShouldRestoreSpriteOnlyWhenActiveAndHidden(void)
{
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldRestoreSprite(1, 0x80));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldRestoreSprite(1, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldRestoreSprite(0, 0x80));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldRestoreSprite(0, 0));
}

static void TestPrepareHealAnimClearsOnlyRecoverStatus(void)
{
    u8 statusIndex;

    statusIndex = TEST_STATUS_POISON;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_NONE, statusIndex);

    statusIndex = TEST_STATUS_POISON;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_POISON, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_POISON, statusIndex);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_PETRIFY, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_PETRIFY, statusIndex);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_SILENCED, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_SILENCED, statusIndex);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_SLEEP, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_SLEEP, statusIndex);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_BERSERK, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_BERSERK, statusIndex);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_13, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_13, statusIndex);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_NONE, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_NONE, statusIndex);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPrepareHealAnim(10, 10, 20, TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(TEST_STATUS_NONE, statusIndex);

    statusIndex = 0xEE;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPrepareHealAnim(13, 8, 20, TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(0xEE, statusIndex);
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPrepareHealAnim(0, 1, 20, TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE, &statusIndex));
    TEST_ASSERT_EQUAL_UINT8(0xEE, statusIndex);
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayPrepareHealAnim(13, 7, 20, TEST_STATUS_RECOVER, TEST_STATUS_RECOVER, TEST_STATUS_NONE, NULL));
}

static void TestCleanupInitRejectsInvalidInput(void)
{
    struct SkillPhaseDisplayCleanup cleanup;

    memset(&cleanup, 0xFF, sizeof(cleanup));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCleanupInit(NULL, 5));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCleanupInit(&cleanup, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCleanupIsPending(NULL));
}

static void TestCleanupInitOverwritesStaleState(void)
{
    struct SkillPhaseDisplayCleanup cleanup;

    memset(&cleanup, 0xFF, sizeof(cleanup));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&cleanup, 9));
    TEST_ASSERT_EQUAL_UINT8(1, cleanup.active);
    TEST_ASSERT_EQUAL_UINT16(9, cleanup.depId);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupIsPending(&cleanup));

    cleanup.active = 1;
    cleanup.depId = 99;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&cleanup, 5));
    TEST_ASSERT_EQUAL_UINT8(1, cleanup.active);
    TEST_ASSERT_EQUAL_UINT16(5, cleanup.depId);
}

static void TestShouldSpawnCleanupOnEnd(void)
{
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldSpawnCleanupOnEnd(0, 5));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldSpawnCleanupOnEnd(1, 0));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldSpawnCleanupOnEnd(1, 5));
}

static void TestShouldWaitForAnim(void)
{
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldWaitForAnim(1, 1));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldWaitForAnim(1, 2));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldWaitForAnim(1, 0));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldWaitForAnim(1, -1));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldWaitForAnim(0, 1));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldWaitForAnim(0, 0));
}

struct MovingSpriteFixture
{
    struct StubUnit liveUnit;
    struct StubUnit battleActorUnit;
    struct StubUnit otherUnit;
    s32 muIdentity;
    s32 registeredIdentity;
    s32 battleActorIdentity;
    s32 configIdentity;
};

static struct SkillPhaseDisplayMovingSprite MakeValidMovingSprite(struct MovingSpriteFixture * fixture)
{
    struct SkillPhaseDisplayMovingSprite candidate;
    memset(fixture, 0, sizeof(*fixture));
    memset(&candidate, 0, sizeof(candidate));
    candidate.lookupIndex = 2;
    candidate.mu = &fixture->muIdentity;
    candidate.registeredMu = &fixture->muIdentity;
    candidate.muUnit = &fixture->battleActorUnit;
    candidate.battleActorUnit = &fixture->battleActorUnit;
    candidate.liveUnit = &fixture->liveUnit;
    candidate.actorUnit = &fixture->battleActorUnit;
    candidate.actorBu = &fixture->battleActorIdentity;
    candidate.battleActor = &fixture->battleActorIdentity;
    candidate.config = &fixture->configIdentity;
    candidate.configMu = &fixture->muIdentity;
    candidate.muSlot = 2;
    candidate.configSlot = 3;
    candidate.state = 1;
    return candidate;
}

static void TestShouldReleaseMovingSpriteAcceptsRegisteredBattleActorSprite(void)
{
    struct MovingSpriteFixture fixture;
    struct SkillPhaseDisplayMovingSprite candidate;
    candidate = MakeValidMovingSprite(&fixture);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate.lookupIndex = 0;
    candidate.muSlot = 0;
    candidate.configSlot = 1;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldReleaseMovingSprite(0x81, -127, &candidate));
    candidate.lookupIndex = 3;
    candidate.muSlot = 3;
    candidate.configSlot = 4;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldReleaseMovingSprite(0xC5, -59, &candidate));
}

static void TestShouldReleaseMovingSpriteRejectsWrongDepIdOrIndex(void)
{
    struct MovingSpriteFixture fixture;
    struct SkillPhaseDisplayMovingSprite candidate;
    candidate = MakeValidMovingSprite(&fixture);
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(0, 0, &candidate));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(10, 9, &candidate));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(0x81, -126, &candidate));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, NULL));
}

static void TestShouldReleaseMovingSpriteRejectsWrongIdentityOrNoneState(void)
{
    struct MovingSpriteFixture fixture;
    struct SkillPhaseDisplayMovingSprite candidate;
    candidate = MakeValidMovingSprite(&fixture);
    candidate.muUnit = &fixture.liveUnit;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.muUnit = &fixture.otherUnit;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.mu = NULL;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.registeredMu = &fixture.registeredIdentity;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.actorUnit = &fixture.liveUnit;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.actorBu = &fixture.registeredIdentity;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.state = SKILL_PHASE_DISPLAY_MU_STATE_NONE;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
}

static void TestShouldReleaseMovingSpriteRejectsBadSlotOrConfig(void)
{
    struct MovingSpriteFixture fixture;
    struct SkillPhaseDisplayMovingSprite candidate;
    candidate = MakeValidMovingSprite(&fixture);
    candidate.lookupIndex = -1;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.lookupIndex = 4;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.muSlot = 1;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.configSlot = 2;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.configSlot = 0;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.config = NULL;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
    candidate = MakeValidMovingSprite(&fixture);
    candidate.configMu = &fixture.registeredIdentity;
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldReleaseMovingSprite(9, 9, &candidate));
}

static void TestDriverVisibleRecipientAnimatesOnceWithReconstructedHp(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(1, world.animCount);
    TEST_ASSERT_EQUAL_UINT16(9, world.animDepIds[0]);
    TEST_ASSERT_EQUAL_INT16(13, world.animOriginals[0]);
    TEST_ASSERT_EQUAL_UINT8(7, world.animDeltas[0]);
    TEST_ASSERT_EQUAL_INT32(1, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(0, session.displayActive);
    TEST_ASSERT_EQUAL_UINT16(0, session.hiddenDepId);
}

static void TestDriverSkippedRecipientsDoNotPreventNextValidRecipient(void)
{
    struct StubUnit units[] = {
        MakeUnit(2, TEST_STATE_HIDDEN, 5, 6, 12, 20, 0, 1, 1, 0x00, 1),
        MakeUnit(3, TEST_STATE_UNDER_A_ROOF, 5, 6, 12, 20, 0, 1, 1, 0x00, 1),
        MakeUnit(4, 0, 5, 6, 12, 20, 0, 1, 1, 0x00, 0),
        MakeUnit(5, 0, 5, 6, 12, 20, 0x80, 1, 1, 0x00, 1),
        MakeUnit(6, 0, -1, 6, 12, 20, 0, 1, 1, 0x00, 1),
        MakeUnit(7, 0, 5, 6, 12, 20, 0, 1, 0, 0x00, 1),
        MakeUnit(8, 0, 5, 6, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;
    s32 i;

    StubWorldInit(&world, units, 7, 8, 30, 20);
    SessionInit(&session, &world, 0x00);
    for (i = 0; i < 7; i++)
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, units[i].depId, units[i].depId == 8 ? 7 : 2));

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(1, world.animCount);
    TEST_ASSERT_EQUAL_UINT16(8, world.animDepIds[0]);
    TEST_ASSERT_EQUAL_INT16(13, world.animOriginals[0]);
    TEST_ASSERT_EQUAL_UINT8(7, world.animDeltas[0]);
    TEST_ASSERT_EQUAL_INT32(1, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[6].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0x80, units[3].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());
}

static void TestDriverMissingRecipientIsSkipped(void)
{
    struct StubUnit units[] = {
        MakeUnit(16, 0, 2, 3, 18, 25, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 15, 2));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 16, 4));

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(1, world.animCount);
    TEST_ASSERT_EQUAL_UINT16(16, world.animDepIds[0]);
    TEST_ASSERT_EQUAL_INT16(14, world.animOriginals[0]);
    TEST_ASSERT_EQUAL_UINT8(4, world.animDeltas[0]);
}

static void TestDriverVisibilityChangingAfterCameraMovement(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
        MakeUnit(10, 0, 5, 6, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 2, 8, 30, 20);
    world.cameraEffectDepId = 9;
    world.cameraEffectFog = 0;
    world.cameraEffectSpriteHidden = 0;
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 10, 3));

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(1, world.animCount);
    TEST_ASSERT_EQUAL_UINT16(10, world.animDepIds[0]);
    TEST_ASSERT_EQUAL_INT16(17, world.animOriginals[0]);
    TEST_ASSERT_EQUAL_UINT8(3, world.animDeltas[0]);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, units[1].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(1, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
}

static void TestDriverMultipleRecipientsPlayInOrder(void)
{
    struct StubUnit units[] = {
        MakeUnit(3, 0, 1, 2, 12, 20, 0, 1, 1, 0x00, 1),
        MakeUnit(12, 0, 4, 5, 20, 30, 0, 1, 1, 0x00, 1),
        MakeUnit(20, 0, 7, 8, 25, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 3, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 20, 4));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 3, 2));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 12, 6));

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(3, world.animCount);
    TEST_ASSERT_EQUAL_UINT16(3, world.animDepIds[0]);
    TEST_ASSERT_EQUAL_INT16(10, world.animOriginals[0]);
    TEST_ASSERT_EQUAL_UINT8(2, world.animDeltas[0]);
    TEST_ASSERT_EQUAL_UINT16(12, world.animDepIds[1]);
    TEST_ASSERT_EQUAL_INT16(14, world.animOriginals[1]);
    TEST_ASSERT_EQUAL_UINT8(6, world.animDeltas[1]);
    TEST_ASSERT_EQUAL_UINT16(20, world.animDepIds[2]);
    TEST_ASSERT_EQUAL_INT16(21, world.animOriginals[2]);
    TEST_ASSERT_EQUAL_UINT8(4, world.animDeltas[2]);
    TEST_ASSERT_EQUAL_INT32(3, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(3, world.showCount);
    TEST_ASSERT_EQUAL_INT32(3, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(3, world.cameraCount);
    TEST_ASSERT_EQUAL_INT32(1, world.cameraHistoryX[0]);
    TEST_ASSERT_EQUAL_INT32(2, world.cameraHistoryY[0]);
    TEST_ASSERT_EQUAL_INT32(4, world.cameraHistoryX[1]);
    TEST_ASSERT_EQUAL_INT32(5, world.cameraHistoryY[1]);
    TEST_ASSERT_EQUAL_INT32(7, world.cameraHistoryX[2]);
    TEST_ASSERT_EQUAL_INT32(8, world.cameraHistoryY[2]);
}

static void TestDriverEmptyQueueEndsWithoutSideEffects(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(0, world.animCount);
    TEST_ASSERT_EQUAL_INT32(0, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
}

static void TestDriverFinishReleasesOwnedSpriteExactlyOnce(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(1, world.gameLock);
    TEST_ASSERT_EQUAL_INT32(1, session.displayActive);
    TEST_ASSERT_EQUAL_UINT16(9, session.hiddenDepId);
    TEST_ASSERT_EQUAL_INT32(0x80, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(0, session.displayActive);
    TEST_ASSERT_EQUAL_UINT16(0, session.hiddenDepId);

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&session.queue));
}

static void TestDriverConsumeDoesNotRestoreOrRelease(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayConsume(&session.queue));
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
}

static void TestDriverInterruptedCleanupBeforePlaybackBegins(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayShouldSpawnCleanupOnEnd(session.displayActive, session.hiddenDepId));
    TEST_ASSERT_EQUAL_INT32(0, world.hideCount);
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, world.animCount);

    SessionPlayAll(&session);

    TEST_ASSERT_EQUAL_INT32(1, world.animCount);
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
}

static void TestDriverInterruptedCleanupDuringPlayback(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(1, world.gameLock);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayShouldSpawnCleanupOnEnd(session.displayActive, session.hiddenDepId));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&session.cleanup, session.hiddenDepId));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupIsPending(&session.cleanup));
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0x80, units[0].spriteHiddenFlag);

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0x80, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupIsPending(&session.cleanup));

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCleanupIsPending(&session.cleanup));

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
}

static void TestDriverInterruptedCleanupAfterNativeCompletesBeforeFinish(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;
    u16 depId;
    u8 delta;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&session.cleanup, session.hiddenDepId));
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0x80, units[0].spriteHiddenFlag);

    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubActiveMuCount());

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayPeekNext(&session.queue, &depId, &delta));
    TEST_ASSERT_EQUAL_UINT16(9, depId);
}

static void TestDriverCleanupInitOnRecycledSlotWithPreviousRecipient(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
        MakeUnit(99, 0, 6, 7, 18, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 2, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    memset(&session.cleanup, 0xFF, sizeof(session.cleanup));
    session.cleanup.active = 1;
    session.cleanup.depId = 99;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&session.cleanup, session.hiddenDepId));
    TEST_ASSERT_EQUAL_UINT16(9, session.cleanup.depId);

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[1].spriteHiddenFlag);

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.showCount);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, units[0].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, units[1].spriteHiddenFlag);
    TEST_ASSERT_EQUAL_INT32(0, StubHasActiveMuFor(&world.battleActorCopy));
}

static void TestDriverCleanupWaitsWhileNativeAnimLocked(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;
    s32 iteration;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&session.cleanup, session.hiddenDepId));

    for (iteration = 0; iteration < 4; iteration++)
    {
        TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
        TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupIsPending(&session.cleanup));
    }
    TEST_ASSERT_EQUAL_INT32(0, world.showCount);
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayCleanupIsPending(&session.cleanup));
}

static void TestDriverFinishReleasesBattleActorMuPreservingLiveAndOtherMus(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
        MakeUnit(10, 0, 5, 6, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 2, 0, 30, 20);
    StubAddUnrelatedMu(&units[0]);
    StubAddUnrelatedMu(&units[1]);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[1]));
    TEST_ASSERT_EQUAL_INT32(3, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[1]));
    TEST_ASSERT_EQUAL_INT32(2, StubActiveMuCount());

    StubReleaseMovingSprite(9);
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[1]));
}

static void TestDriverInterruptedCleanupReleasesBattleActorMuPreservingLiveMu(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    StubAddUnrelatedMu(&units[0]);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayCleanupInit(&session.cleanup, session.hiddenDepId));
    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
    TEST_ASSERT_EQUAL_INT32(1, StubActiveMuCount());

    TEST_ASSERT_EQUAL_INT32(0, SkillPhaseDisplayStepCleanup(&session.cleanup, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
}

static void TestDriverFinishReleasesEnemyBattleActorMuWithSignedIndex(void)
{
    struct StubUnit units[] = {
        MakeUnit(0x81, 0, 3, 4, 20, 30, 0, 1, 1, 0x80, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    StubAddUnrelatedMu(&units[0]);
    SessionInit(&session, &world, 0x80);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 0x81, 7));

    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_EQUAL_INT32(-127, world.battleActorIndex);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(1, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(0, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
}

static void TestInconsistentRegisteredMuCase(s32 corruptKind)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    StubAddUnrelatedMu(&units[0]);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));
    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_NOT_NULL(world.registeredMu);

    switch (corruptKind) {
    case 0:
        world.registeredMu->configSlot = (u8)(world.registeredMu->slot + 2);
        break;
    case 1:
        world.registeredMu->muSlot = (u8)(world.registeredMu->slot + 1);
        break;
    case 2:
        world.registeredMu->config = NULL;
        break;
    case 3:
        world.registeredMu->config->mu = &units[0];
        break;
    case 4:
        world.registeredMu->state = SKILL_PHASE_DISPLAY_MU_STATE_NONE;
        break;
    case 5:
        world.mapAnimActorUnit = &units[0];
        break;
    case 6:
        world.mapAnimActorBu = &units[0];
        break;
    default:
        world.battleActorIndex = (s8)(u8)10;
        break;
    }

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
    TEST_ASSERT_EQUAL_INT32(2, StubActiveMuCount());
}

static void TestDriverFinishReleasesNothingForInconsistentRegisteredMu(void)
{
    s32 kind;
    for (kind = 0; kind < 8; kind++)
        TestInconsistentRegisteredMuCase(kind);
}

static void TestDriverFinishReplacedRegisteredMuReleasesNothing(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
        MakeUnit(10, 0, 5, 6, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;
    struct StubMu * liveMu;

    StubWorldInit(&world, units, 2, 0, 30, 20);
    liveMu = StubAllocMu(&units[0]);
    TEST_ASSERT_NOT_NULL(liveMu);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));
    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    TEST_ASSERT_NOT_NULL(world.registeredMu);
    world.registeredMu = liveMu;

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(2, StubActiveMuCount());
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
}

static void TestDriverFinishWithMissingRegisteredMuReleasesNothing(void)
{
    struct StubUnit units[] = {
        MakeUnit(9, 0, 3, 4, 20, 30, 0, 1, 1, 0x00, 1),
    };
    struct StubWorld world;
    struct DisplaySession session;

    StubWorldInit(&world, units, 1, 0, 30, 20);
    StubAddUnrelatedMu(&units[0]);
    SessionInit(&session, &world, 0x00);
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayRecord(&session.queue, 9, 7));
    TEST_ASSERT_EQUAL_INT32(SKILL_PHASE_DISPLAY_STEP_DONE, SessionRunOnce(&session));
    world.registeredMu = NULL;

    world.gameLock = 0;
    TEST_ASSERT_EQUAL_INT32(1, SkillPhaseDisplayStepFinish(&session.displayActive, &session.hiddenDepId, &gStubEngine));
    TEST_ASSERT_EQUAL_INT32(0, world.releaseCount);
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&world.battleActorCopy));
    TEST_ASSERT_EQUAL_INT32(1, StubHasActiveMuFor(&units[0]));
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(TestCapacities);
    RUN_TEST(TestFirstDepIds);
    RUN_TEST(TestInitRejectsInvalidFaction);
    RUN_TEST(TestEmptyQueueHasNoNext);
    RUN_TEST(TestOneHealedRecipient);
    RUN_TEST(TestMultipleRecipientsPlayBackInAscendingOrder);
    RUN_TEST(TestMultipleSourcesProduceOnePresentation);
    RUN_TEST(TestRecordRejectsZeroAndNegativeDeltas);
    RUN_TEST(TestRecordRejectsInvalidDeploymentIds);
    RUN_TEST(TestRecordRejectsOverflow);
    RUN_TEST(TestMaximumBlueCapacity);
    RUN_TEST(TestEnemyAndNpcDeploymentIds);
    RUN_TEST(TestReconstructHp);
    RUN_TEST(TestPeekDoesNotConsume);
    RUN_TEST(TestHiddenRecipientStillConsumedOnce);
    RUN_TEST(TestDepIdIsValidForFaction);
    RUN_TEST(TestValidateRecipientAcceptsVisible);
    RUN_TEST(TestValidateRecipientRejectsHiddenStates);
    RUN_TEST(TestValidateRecipientRejectsUnavailableAndRescued);
    RUN_TEST(TestValidateRecipientRejectsInvalidCoordinates);
    RUN_TEST(TestValidateRecipientRejectsMissingDataWrongFactionAndHiddenSprite);
    RUN_TEST(TestValidateRecipientRejectsInvalidHp);
    RUN_TEST(TestFogVisibility);
    RUN_TEST(TestClearRecoverStatusPreservesOtherStatuses);
    RUN_TEST(TestHealAnimValidationBoundaries);
    RUN_TEST(TestShouldRestoreSpriteOnlyWhenActiveAndHidden);
    RUN_TEST(TestPrepareHealAnimClearsOnlyRecoverStatus);
    RUN_TEST(TestCleanupInitRejectsInvalidInput);
    RUN_TEST(TestCleanupInitOverwritesStaleState);
    RUN_TEST(TestShouldSpawnCleanupOnEnd);
    RUN_TEST(TestShouldWaitForAnim);
    RUN_TEST(TestShouldReleaseMovingSpriteAcceptsRegisteredBattleActorSprite);
    RUN_TEST(TestShouldReleaseMovingSpriteRejectsWrongDepIdOrIndex);
    RUN_TEST(TestShouldReleaseMovingSpriteRejectsWrongIdentityOrNoneState);
    RUN_TEST(TestShouldReleaseMovingSpriteRejectsBadSlotOrConfig);
    RUN_TEST(TestDriverVisibleRecipientAnimatesOnceWithReconstructedHp);
    RUN_TEST(TestDriverSkippedRecipientsDoNotPreventNextValidRecipient);
    RUN_TEST(TestDriverMissingRecipientIsSkipped);
    RUN_TEST(TestDriverVisibilityChangingAfterCameraMovement);
    RUN_TEST(TestDriverMultipleRecipientsPlayInOrder);
    RUN_TEST(TestDriverEmptyQueueEndsWithoutSideEffects);
    RUN_TEST(TestDriverFinishReleasesOwnedSpriteExactlyOnce);
    RUN_TEST(TestDriverConsumeDoesNotRestoreOrRelease);
    RUN_TEST(TestDriverInterruptedCleanupBeforePlaybackBegins);
    RUN_TEST(TestDriverInterruptedCleanupDuringPlayback);
    RUN_TEST(TestDriverInterruptedCleanupAfterNativeCompletesBeforeFinish);
    RUN_TEST(TestDriverCleanupInitOnRecycledSlotWithPreviousRecipient);
    RUN_TEST(TestDriverCleanupWaitsWhileNativeAnimLocked);
    RUN_TEST(TestDriverFinishReleasesBattleActorMuPreservingLiveAndOtherMus);
    RUN_TEST(TestDriverInterruptedCleanupReleasesBattleActorMuPreservingLiveMu);
    RUN_TEST(TestDriverFinishReleasesEnemyBattleActorMuWithSignedIndex);
    RUN_TEST(TestDriverFinishReleasesNothingForInconsistentRegisteredMu);
    RUN_TEST(TestDriverFinishReplacedRegisteredMuReleasesNothing);
    RUN_TEST(TestDriverFinishWithMissingRegisteredMuReleasesNothing);

    return UNITY_END();
}
