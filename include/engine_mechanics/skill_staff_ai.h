#ifndef ENGINE_MECHANICS_SKILL_STAFF_AI_H
#define ENGINE_MECHANICS_SKILL_STAFF_AI_H

#include "gba/types.h"

typedef s32 (*SkillStaffAiScoreFn)(s32 x, s32 y, void * context);

s8 SkillStaffAiFindBestOrigin(
    s32 targetX, s32 targetY, s32 maxRange,
    const u8 * const * movement, const u8 * const * unitMap,
    u8 activeUnitId, s32 mapWidth, s32 mapHeight, u32 legalLimit,
    SkillStaffAiScoreFn scoreFn, void * scoreContext,
    s32 * outX, s32 * outY);

#endif
