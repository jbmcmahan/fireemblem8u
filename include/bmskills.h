#ifndef BMSKILLS_H
#define BMSKILLS_H

#include "engine_mechanics/skill_roster.h"

struct BattleUnit;

static inline int SkillDeployIdIsLive(u16 depId)
{
    return depId != 0 && depId <= 0xFF;
}

void ApplySkillRawCritBonus(struct BattleUnit *bu);
void ApplySkillRawCritBonusWithOther(struct BattleUnit *bu, const struct BattleUnit *other);
s8 StartPhaseSkillHealDisplay(void * proc);

enum SkillRosterResult SkillRosterBuildForFaction(int faction, u16 skillId, struct SkillTargetCandidate * outRoster, s32 rosterCapacity, s32 * outRosterCount, u16 * outOwners, s32 ownerCapacity, s32 * outOwnerCount);

#endif