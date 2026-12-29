#include "engine_mechanics/skill_staff_ai.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static s8 SkillStaffAiConsider(
    s32 x, s32 y,
    const u8 * const * movement, const u8 * const * unitMap,
    u8 activeUnitId, s32 mapWidth, s32 mapHeight, u32 legalLimit,
    SkillStaffAiScoreFn scoreFn, void * scoreContext,
    s32 * outX, s32 * outY, u32 * bestScore, s32 * haveBest)
{
    s32 raw;
    u32 biased;

    if (x < 0 || y < 0 || x >= mapWidth || y >= mapHeight)
        return 0;

    if ((s32)movement[y][x] >= (s32)legalLimit)
        return 0;

    if (unitMap[y][x] != 0 && unitMap[y][x] != activeUnitId)
        return 0;

    raw = scoreFn(x, y, scoreContext);
    biased = (u32)raw + 0x80000000u;

    if (!*haveBest || biased > *bestScore)
    {
        *bestScore = biased;
        *outX = x;
        *outY = y;
        *haveBest = 1;
        return 1;
    }

    return 0;
}

s8 SkillStaffAiFindBestOrigin(
    s32 targetX, s32 targetY, s32 maxRange,
    const u8 * const * movement, const u8 * const * unitMap,
    u8 activeUnitId, s32 mapWidth, s32 mapHeight, u32 legalLimit,
    SkillStaffAiScoreFn scoreFn, void * scoreContext,
    s32 * outX, s32 * outY)
{
    s32 distance;
    s32 dy;
    s32 dx;
    s32 haveBest;
    u32 bestScore;

    if (movement == NULL || unitMap == NULL || scoreFn == NULL || outX == NULL || outY == NULL)
        return 0;

    if (targetX < 0 || targetY < 0 || targetX >= mapWidth || targetY >= mapHeight)
        return 0;

    if (maxRange < 1)
        return 0;

    haveBest = 0;
    bestScore = 0;

    for (distance = 1; distance <= maxRange; distance++)
    {
        if (distance == 1)
        {
            SkillStaffAiConsider(targetX + 1, targetY, movement, unitMap, activeUnitId, mapWidth, mapHeight, legalLimit, scoreFn, scoreContext, outX, outY, &bestScore, &haveBest);
            SkillStaffAiConsider(targetX - 1, targetY, movement, unitMap, activeUnitId, mapWidth, mapHeight, legalLimit, scoreFn, scoreContext, outX, outY, &bestScore, &haveBest);
            SkillStaffAiConsider(targetX, targetY + 1, movement, unitMap, activeUnitId, mapWidth, mapHeight, legalLimit, scoreFn, scoreContext, outX, outY, &bestScore, &haveBest);
            SkillStaffAiConsider(targetX, targetY - 1, movement, unitMap, activeUnitId, mapWidth, mapHeight, legalLimit, scoreFn, scoreContext, outX, outY, &bestScore, &haveBest);
        }
        else
        {
            for (dy = -distance; dy <= distance; dy++)
            {
                for (dx = -distance; dx <= distance; dx++)
                {
                    s32 adx = dx < 0 ? -dx : dx;
                    s32 ady = dy < 0 ? -dy : dy;

                    if (adx + ady != distance)
                        continue;

                    SkillStaffAiConsider(targetX + dx, targetY + dy, movement, unitMap, activeUnitId, mapWidth, mapHeight, legalLimit, scoreFn, scoreContext, outX, outY, &bestScore, &haveBest);
                }
            }
        }
    }

    return haveBest;
}
