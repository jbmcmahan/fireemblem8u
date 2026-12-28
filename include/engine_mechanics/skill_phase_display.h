#ifndef ENGINE_MECHANICS_SKILL_PHASE_DISPLAY_H
#define ENGINE_MECHANICS_SKILL_PHASE_DISPLAY_H

#include "gba/types.h"

#define SKILL_PHASE_DISPLAY_MAX_UNITS 62

struct SkillPhaseDisplayQueue
{
    u8 faction;
    u8 cursor;
    u8 deltas[SKILL_PHASE_DISPLAY_MAX_UNITS];
};

s32 SkillPhaseDisplayCapacity(u8 faction);
u16 SkillPhaseDisplayFirstDepId(u8 faction);
s8 SkillPhaseDisplayInit(struct SkillPhaseDisplayQueue * queue, u8 faction);
s8 SkillPhaseDisplayRecord(struct SkillPhaseDisplayQueue * queue, u16 depId, s16 delta);
s32 SkillPhaseDisplayCount(const struct SkillPhaseDisplayQueue * queue);
s8 SkillPhaseDisplayPeekNext(const struct SkillPhaseDisplayQueue * queue, u16 * outDepId, u8 * outDelta);
s8 SkillPhaseDisplayConsume(struct SkillPhaseDisplayQueue * queue);
s8 SkillPhaseDisplayReconstructHp(s16 currentHp, u8 delta, s16 * outOriginalHp, s16 * outFinalHp);
s8 SkillPhaseDisplayDepIdIsValidForFaction(u16 depId, u8 faction);
s8 SkillPhaseDisplayValidateRecipient(u8 hasCharacterData, u8 hasClassData, u8 factionMatches, s32 state, s32 rejectStateMask, s32 xPos, s32 yPos, s32 mapWidth, s32 mapHeight, s32 curHp, s32 maxHp, u8 delta, u8 spriteHidden);
s8 SkillPhaseDisplayIsFogHidden(s32 chapterVisionRange, s32 hasFogMap, s32 fogValue);
s8 SkillPhaseDisplayHealAnimIsValid(s32 originalHp, s32 healAmount, s32 maxHp);
u8 SkillPhaseDisplayClearRecoverStatus(u8 statusIndex, u8 recoverStatus, u8 noneStatus);
s8 SkillPhaseDisplayShouldRestoreSprite(s8 displayActive, u8 spriteHiddenFlag);

#define SKILL_PHASE_DISPLAY_STEP_END -1
#define SKILL_PHASE_DISPLAY_STEP_SKIP 0
#define SKILL_PHASE_DISPLAY_STEP_DONE 1

struct SkillPhaseDisplayRecipient
{
    s32 hasCharacterData;
    s32 hasClassData;
    s32 factionMatches;
    s32 state;
    s32 rejectStateMask;
    s32 xPos;
    s32 yPos;
    s32 mapWidth;
    s32 mapHeight;
    s32 curHp;
    s32 maxHp;
    s32 spriteHidden;
    s32 chapterVisionRange;
    s32 hasFogMap;
    s32 fogValue;
};

struct SkillPhaseDisplayEngine
{
    s8 (*getRecipient)(u16 depId, u8 faction, struct SkillPhaseDisplayRecipient * outRecipient);
    void (*moveCamera)(void * context, s32 xPos, s32 yPos);
    void (*hideSprite)(u16 depId);
    void (*showSprite)(u16 depId);
    void (*startHealAnim)(u16 depId, s16 originalHp, u8 delta);
    void (*releaseMovingSprite)(u16 depId);
    s32 (*gameLock)(void);
};

struct SkillPhaseDisplayCleanup
{
    u8 active;
    u16 depId;
};

#define SKILL_PHASE_DISPLAY_MU_MAX_COUNT 4
#define SKILL_PHASE_DISPLAY_MU_STATE_NONE 0

struct SkillPhaseDisplayMovingSprite
{
    s32 lookupIndex;
    const void * mu;
    const void * registeredMu;
    const void * muUnit;
    const void * battleActorUnit;
    const void * liveUnit;
    const void * actorUnit;
    const void * actorBu;
    const void * battleActor;
    const void * config;
    const void * configMu;
    u8 muSlot;
    u8 configSlot;
    s32 state;
};

s8 SkillPhaseDisplayShouldReleaseMovingSprite(u16 depId, s8 battleActorIndex, const struct SkillPhaseDisplayMovingSprite * candidate);
s8 SkillPhaseDisplayPrepareHealAnim(s16 originalHp, u8 healAmount, s32 maxHp, u8 statusIndex, u8 recoverStatus, u8 noneStatus, u8 * outStatusIndex);
s8 SkillPhaseDisplayCleanupInit(struct SkillPhaseDisplayCleanup * cleanup, u16 depId);
s8 SkillPhaseDisplayCleanupIsPending(const struct SkillPhaseDisplayCleanup * cleanup);
s8 SkillPhaseDisplayShouldSpawnCleanupOnEnd(s8 displayActive, u16 hiddenDepId);
s8 SkillPhaseDisplayShouldWaitForAnim(s8 displayActive, s32 gameLock);
s8 SkillPhaseDisplayStepCheck(struct SkillPhaseDisplayQueue * queue, const struct SkillPhaseDisplayEngine * engine);
s8 SkillPhaseDisplayStepWatch(struct SkillPhaseDisplayQueue * queue, const struct SkillPhaseDisplayEngine * engine, void * cameraContext);
s8 SkillPhaseDisplayStepDisplay(struct SkillPhaseDisplayQueue * queue, u8 * displayActive, u16 * hiddenDepId, const struct SkillPhaseDisplayEngine * engine, u16 * outDepId);
s8 SkillPhaseDisplayStepFinish(u8 * displayActive, u16 * hiddenDepId, const struct SkillPhaseDisplayEngine * engine);
s8 SkillPhaseDisplayStepCleanup(struct SkillPhaseDisplayCleanup * cleanup, const struct SkillPhaseDisplayEngine * engine);

#endif
