#include "engine_mechanics/skill_phase_display.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

s32 SkillPhaseDisplayCapacity(u8 faction)
{
    switch (faction)
    {
    case 0x00:
        return 62;

    case 0x80:
        return 50;

    case 0x40:
        return 20;

    case 0xC0:
        return 5;

    default:
        return 0;
    }
}

u16 SkillPhaseDisplayFirstDepId(u8 faction)
{
    return (u16)((u16)faction + 1);
}

s8 SkillPhaseDisplayInit(struct SkillPhaseDisplayQueue * queue, u8 faction)
{
    s32 i;

    if (queue == NULL)
        return 0;
    if (SkillPhaseDisplayCapacity(faction) <= 0)
        return 0;

    queue->faction = faction;
    queue->cursor = 0;

    for (i = 0; i < SKILL_PHASE_DISPLAY_MAX_UNITS; i++)
        queue->deltas[i] = 0;

    return 1;
}

s8 SkillPhaseDisplayRecord(struct SkillPhaseDisplayQueue * queue, u16 depId, s16 delta)
{
    s32 capacity;
    s32 slot;
    s32 total;

    if (queue == NULL)
        return 0;
    if (delta <= 0)
        return 0;

    capacity = SkillPhaseDisplayCapacity(queue->faction);
    if (capacity <= 0)
        return 0;
    if (depId < SkillPhaseDisplayFirstDepId(queue->faction))
        return 0;

    slot = (s32)depId - (s32)SkillPhaseDisplayFirstDepId(queue->faction);
    if (slot < 0 || slot >= capacity)
        return 0;

    total = (s32)queue->deltas[slot] + (s32)delta;
    if (total > 255)
        return 0;

    queue->deltas[slot] = (u8)total;

    return 1;
}

s32 SkillPhaseDisplayCount(const struct SkillPhaseDisplayQueue * queue)
{
    s32 capacity;
    s32 count;
    s32 i;

    if (queue == NULL)
        return 0;

    capacity = SkillPhaseDisplayCapacity(queue->faction);
    if (capacity <= 0)
        return 0;

    count = 0;

    for (i = 0; i < capacity; i++)
    {
        if (queue->deltas[i] > 0)
            count++;
    }

    return count;
}

static s32 SkillPhaseDisplayNextSlot(const struct SkillPhaseDisplayQueue * queue)
{
    s32 capacity;
    s32 i;

    if (queue == NULL)
        return -1;

    capacity = SkillPhaseDisplayCapacity(queue->faction);
    if (capacity <= 0)
        return -1;
    if (queue->cursor >= capacity)
        return -1;

    for (i = queue->cursor; i < capacity; i++)
    {
        if (queue->deltas[i] > 0)
            return i;
    }

    return -1;
}

s8 SkillPhaseDisplayPeekNext(const struct SkillPhaseDisplayQueue * queue, u16 * outDepId, u8 * outDelta)
{
    s32 slot;

    if (queue == NULL || outDepId == NULL || outDelta == NULL)
        return 0;

    slot = SkillPhaseDisplayNextSlot(queue);
    if (slot < 0)
        return 0;

    *outDepId = (u16)(SkillPhaseDisplayFirstDepId(queue->faction) + (u16)slot);
    *outDelta = queue->deltas[slot];

    return 1;
}

s8 SkillPhaseDisplayConsume(struct SkillPhaseDisplayQueue * queue)
{
    s32 slot;

    if (queue == NULL)
        return 0;

    slot = SkillPhaseDisplayNextSlot(queue);
    if (slot < 0)
        return 0;

    queue->cursor = (u8)(slot + 1);

    return 1;
}

s8 SkillPhaseDisplayReconstructHp(s16 currentHp, u8 delta, s16 * outOriginalHp, s16 * outFinalHp)
{
    if (outOriginalHp == NULL || outFinalHp == NULL)
        return 0;
    if (delta <= 0)
        return 0;
    if (currentHp <= delta)
        return 0;

    *outFinalHp = currentHp;
    *outOriginalHp = (s16)((s32)currentHp - (s32)delta);

    return 1;
}

s8 SkillPhaseDisplayDepIdIsValidForFaction(u16 depId, u8 faction)
{
    s32 capacity;

    capacity = SkillPhaseDisplayCapacity(faction);
    if (capacity <= 0)
        return 0;
    if (depId < SkillPhaseDisplayFirstDepId(faction))
        return 0;
    if ((s32)depId >= (s32)SkillPhaseDisplayFirstDepId(faction) + capacity)
        return 0;

    return 1;
}

s8 SkillPhaseDisplayValidateRecipient(u8 hasCharacterData, u8 hasClassData, u8 factionMatches, s32 state, s32 rejectStateMask, s32 xPos, s32 yPos, s32 mapWidth, s32 mapHeight, s32 curHp, s32 maxHp, u8 delta, u8 spriteHidden)
{
    if (!hasCharacterData || !hasClassData || !factionMatches)
        return 0;
    if ((state & rejectStateMask) != 0)
        return 0;
    if (mapWidth <= 0 || mapHeight <= 0)
        return 0;
    if (xPos < 0 || yPos < 0 || xPos >= mapWidth || yPos >= mapHeight)
        return 0;
    if (delta <= 0 || curHp <= 0 || maxHp <= 0)
        return 0;
    if (curHp > maxHp)
        return 0;
    if (curHp <= delta)
        return 0;
    if (spriteHidden)
        return 0;

    return 1;
}

s8 SkillPhaseDisplayIsFogHidden(s32 chapterVisionRange, s32 hasFogMap, s32 fogValue)
{
    if (chapterVisionRange == 0)
        return 0;
    if (!hasFogMap)
        return 1;
    return fogValue == 0;
}

s8 SkillPhaseDisplayHealAnimIsValid(s32 originalHp, s32 healAmount, s32 maxHp)
{
    if (originalHp <= 0 || healAmount <= 0 || maxHp <= 0)
        return 0;
    if (originalHp + healAmount > maxHp)
        return 0;

    return 1;
}

u8 SkillPhaseDisplayClearRecoverStatus(u8 statusIndex, u8 recoverStatus, u8 noneStatus)
{
    if (statusIndex == recoverStatus)
        return noneStatus;

    return statusIndex;
}

s8 SkillPhaseDisplayShouldRestoreSprite(s8 displayActive, u8 spriteHiddenFlag)
{
    if (!displayActive)
        return 0;
    return spriteHiddenFlag != 0;
}

s8 SkillPhaseDisplayShouldReleaseMovingSprite(u16 depId, s8 battleActorIndex, const struct SkillPhaseDisplayMovingSprite * candidate)
{
    if (candidate == NULL)
        return 0;
    if (depId == 0)
        return 0;
    if ((u8)battleActorIndex != (u8)depId)
        return 0;
    if (candidate->lookupIndex < 0 || candidate->lookupIndex >= SKILL_PHASE_DISPLAY_MU_MAX_COUNT)
        return 0;
    if (candidate->mu == NULL || candidate->registeredMu == NULL || candidate->mu != candidate->registeredMu)
        return 0;
    if (candidate->muUnit == NULL || candidate->battleActorUnit == NULL || candidate->liveUnit == NULL || candidate->muUnit != candidate->battleActorUnit || candidate->muUnit == candidate->liveUnit)
        return 0;
    if (candidate->actorUnit == NULL || candidate->actorUnit != candidate->battleActorUnit)
        return 0;
    if (candidate->actorBu == NULL || candidate->battleActor == NULL || candidate->actorBu != candidate->battleActor)
        return 0;
    if (candidate->config == NULL || candidate->configMu == NULL || candidate->configMu != candidate->mu)
        return 0;
    if (candidate->state == SKILL_PHASE_DISPLAY_MU_STATE_NONE)
        return 0;
    if ((s32)candidate->muSlot != candidate->lookupIndex)
        return 0;
    if ((s32)candidate->configSlot != candidate->lookupIndex + 1)
        return 0;
    return 1;
}

s8 SkillPhaseDisplayPrepareHealAnim(s16 originalHp, u8 healAmount, s32 maxHp, u8 statusIndex, u8 recoverStatus, u8 noneStatus, u8 * outStatusIndex)
{
    if (outStatusIndex == NULL)
        return 0;
    if (!SkillPhaseDisplayHealAnimIsValid((s32)originalHp, (s32)healAmount, maxHp))
        return 0;
    *outStatusIndex = SkillPhaseDisplayClearRecoverStatus(statusIndex, recoverStatus, noneStatus);
    return 1;
}

s8 SkillPhaseDisplayCleanupInit(struct SkillPhaseDisplayCleanup * cleanup, u16 depId)
{
    if (cleanup == NULL || depId == 0)
        return 0;
    cleanup->active = 1;
    cleanup->depId = depId;
    return 1;
}

s8 SkillPhaseDisplayCleanupIsPending(const struct SkillPhaseDisplayCleanup * cleanup)
{
    if (cleanup == NULL)
        return 0;
    return cleanup->active != 0 && cleanup->depId != 0;
}

s8 SkillPhaseDisplayShouldSpawnCleanupOnEnd(s8 displayActive, u16 hiddenDepId)
{
    if (!displayActive)
        return 0;
    return hiddenDepId != 0;
}

s8 SkillPhaseDisplayShouldWaitForAnim(s8 displayActive, s32 gameLock)
{
    if (!displayActive)
        return 0;
    return gameLock > 0;
}

static s8 SkillPhaseDisplayClaim(u8 * displayActive, u16 * hiddenDepId, u16 * outDepId)
{
    u16 depId;
    if (displayActive == NULL || hiddenDepId == NULL || outDepId == NULL)
        return 0;
    if (!*displayActive)
        return 0;
    depId = *hiddenDepId;
    *displayActive = 0;
    *hiddenDepId = 0;
    if (depId == 0)
        return 0;
    *outDepId = depId;
    return 1;
}

static s8 SkillPhaseDisplayResolveNext(struct SkillPhaseDisplayQueue * queue, const struct SkillPhaseDisplayEngine * engine, struct SkillPhaseDisplayRecipient * outRecipient, u16 * outDepId, u8 * outDelta, s16 * outOriginalHp, s16 * outFinalHp, s8 needHp)
{
    u16 depId;
    u8 delta;
    if (queue == NULL || engine == NULL || engine->getRecipient == NULL)
        return SKILL_PHASE_DISPLAY_STEP_END;
    if (outRecipient == NULL || outDepId == NULL || outDelta == NULL)
        return SKILL_PHASE_DISPLAY_STEP_END;
    if (needHp && (outOriginalHp == NULL || outFinalHp == NULL))
        return SKILL_PHASE_DISPLAY_STEP_END;
    if (!SkillPhaseDisplayPeekNext(queue, &depId, &delta))
        return SKILL_PHASE_DISPLAY_STEP_END;
    if (!SkillPhaseDisplayDepIdIsValidForFaction(depId, queue->faction))
    {
        SkillPhaseDisplayConsume(queue);
        return SKILL_PHASE_DISPLAY_STEP_SKIP;
    }
    if (!engine->getRecipient(depId, queue->faction, outRecipient))
    {
        SkillPhaseDisplayConsume(queue);
        return SKILL_PHASE_DISPLAY_STEP_SKIP;
    }
    if (!SkillPhaseDisplayValidateRecipient(outRecipient->hasCharacterData != 0, outRecipient->hasClassData != 0, outRecipient->factionMatches != 0, outRecipient->state, outRecipient->rejectStateMask, outRecipient->xPos, outRecipient->yPos, outRecipient->mapWidth, outRecipient->mapHeight, outRecipient->curHp, outRecipient->maxHp, delta, outRecipient->spriteHidden != 0))
    {
        SkillPhaseDisplayConsume(queue);
        return SKILL_PHASE_DISPLAY_STEP_SKIP;
    }
    if (SkillPhaseDisplayIsFogHidden(outRecipient->chapterVisionRange, outRecipient->hasFogMap, outRecipient->fogValue))
    {
        SkillPhaseDisplayConsume(queue);
        return SKILL_PHASE_DISPLAY_STEP_SKIP;
    }
    if (needHp && !SkillPhaseDisplayReconstructHp((s16)outRecipient->curHp, delta, outOriginalHp, outFinalHp))
    {
        SkillPhaseDisplayConsume(queue);
        return SKILL_PHASE_DISPLAY_STEP_SKIP;
    }
    *outDepId = depId;
    *outDelta = delta;
    return SKILL_PHASE_DISPLAY_STEP_DONE;
}

s8 SkillPhaseDisplayStepCheck(struct SkillPhaseDisplayQueue * queue, const struct SkillPhaseDisplayEngine * engine)
{
    struct SkillPhaseDisplayRecipient recipient;
    u16 depId;
    u8 delta;
    return SkillPhaseDisplayResolveNext(queue, engine, &recipient, &depId, &delta, NULL, NULL, 0);
}

s8 SkillPhaseDisplayStepWatch(struct SkillPhaseDisplayQueue * queue, const struct SkillPhaseDisplayEngine * engine, void * cameraContext)
{
    struct SkillPhaseDisplayRecipient recipient;
    u16 depId;
    u8 delta;
    s8 result;
    result = SkillPhaseDisplayResolveNext(queue, engine, &recipient, &depId, &delta, NULL, NULL, 0);
    if (result != SKILL_PHASE_DISPLAY_STEP_DONE)
        return result;
    if (engine->moveCamera != NULL)
        engine->moveCamera(cameraContext, recipient.xPos, recipient.yPos);
    return SKILL_PHASE_DISPLAY_STEP_DONE;
}

s8 SkillPhaseDisplayStepDisplay(struct SkillPhaseDisplayQueue * queue, u8 * displayActive, u16 * hiddenDepId, const struct SkillPhaseDisplayEngine * engine, u16 * outDepId)
{
    struct SkillPhaseDisplayRecipient recipient;
    u16 depId;
    u8 delta;
    s16 originalHp;
    s16 finalHp;
    s8 result;
    if (displayActive == NULL || hiddenDepId == NULL)
        return SKILL_PHASE_DISPLAY_STEP_END;
    result = SkillPhaseDisplayResolveNext(queue, engine, &recipient, &depId, &delta, &originalHp, &finalHp, 1);
    if (result != SKILL_PHASE_DISPLAY_STEP_DONE)
        return result;
    if (engine->hideSprite != NULL)
        engine->hideSprite(depId);
    *displayActive = 1;
    *hiddenDepId = depId;
    if (engine->startHealAnim != NULL)
        engine->startHealAnim(depId, originalHp, delta);
    if (outDepId != NULL)
        *outDepId = depId;
    return SKILL_PHASE_DISPLAY_STEP_DONE;
}

s8 SkillPhaseDisplayStepFinish(u8 * displayActive, u16 * hiddenDepId, const struct SkillPhaseDisplayEngine * engine)
{
    u16 depId;
    if (!SkillPhaseDisplayClaim(displayActive, hiddenDepId, &depId))
        return 0;
    if (engine != NULL && engine->showSprite != NULL)
        engine->showSprite(depId);
    if (engine != NULL && engine->releaseMovingSprite != NULL)
        engine->releaseMovingSprite(depId);
    return 1;
}

s8 SkillPhaseDisplayStepCleanup(struct SkillPhaseDisplayCleanup * cleanup, const struct SkillPhaseDisplayEngine * engine)
{
    u16 depId;
    if (cleanup == NULL || engine == NULL || engine->gameLock == NULL)
        return 0;
    if (!SkillPhaseDisplayCleanupIsPending(cleanup))
        return 0;
    if ((s32)engine->gameLock() > 0)
        return 0;
    depId = cleanup->depId;
    cleanup->active = 0;
    cleanup->depId = 0;
    if (engine->showSprite != NULL)
        engine->showSprite(depId);
    if (engine->releaseMovingSprite != NULL)
        engine->releaseMovingSprite(depId);
    return 1;
}
