#ifndef ENGINE_MECHANICS_SKILL_HISTORY_H
#define ENGINE_MECHANICS_SKILL_HISTORY_H

#include "gba/types.h"

enum { SKILL_HISTORY_SUSPEND_COUNT = 10 };

struct SkillHistorySuspend
{
    u32 tag;
    u32 time;
    u8 holders[SKILL_HISTORY_SUSPEND_COUNT];
    u8 opponents[SKILL_HISTORY_SUSPEND_COUNT];
};

typedef s8 (*SkillHistoryFilter)(u8 holder, u8 opponent);

s8 SkillHistoryMatches(u8 unitId, u8 opponentId);
void SkillHistoryRecord(u8 a, u8 b);
void SkillHistoryReset(void);
void SkillHistoryForget(u8 unitId);
void SkillHistoryMove(u8 oldId, u8 newId);
void SkillHistoryPack(struct SkillHistorySuspend * save, u32 time, u8 actor, u8 target, SkillHistoryFilter filter);
void SkillHistoryUnpack(const struct SkillHistorySuspend * save, u32 time, SkillHistoryFilter filter);

#endif
