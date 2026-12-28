#ifndef ENGINE_MECHANICS_SKILL_ROSTER_H
#define ENGINE_MECHANICS_SKILL_ROSTER_H

#include "gba/types.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_target.h"

enum
{
    SKILL_ROSTER_STATE_NONE = 0,
    SKILL_ROSTER_STATE_DEAD = (1 << 0),
    SKILL_ROSTER_STATE_NOT_DEPLOYED = (1 << 1),
    SKILL_ROSTER_STATE_RESCUED = (1 << 2),
    SKILL_ROSTER_STATE_UNAVAILABLE = (1 << 3),
};

#define SKILL_ROSTER_STATE_EXCLUDED \
    (SKILL_ROSTER_STATE_DEAD | SKILL_ROSTER_STATE_NOT_DEPLOYED \
     | SKILL_ROSTER_STATE_RESCUED | SKILL_ROSTER_STATE_UNAVAILABLE)

struct SkillRosterUnit
{
    u16 depId;
    u16 charId;
    u16 classId;
    s16 x;
    s16 y;
    s16 currentHp;
    s16 effectiveMaxHp;
    u8 faction;
    u8 state;
    u8 isValid;
};

enum SkillRosterResult
{
    SKILL_ROSTER_OK = 0,
    SKILL_ROSTER_INVALID_ARG,
    SKILL_ROSTER_NO_CAPACITY,
    SKILL_ROSTER_ROSTER_CONFLICT,
};

typedef void (*SkillRosterUnitFill)(s32 index, struct SkillRosterUnit * out, void * context);

enum SkillRosterResult SkillBuildRoster(const struct SkillRosterUnit * units, s32 unitCount, const struct SkillGrant * grants, s32 grantCount, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount);

enum SkillRosterResult SkillBuildRosterFromSource( SkillRosterUnitFill fill, void * fillContext, s32 unitCount, const struct SkillGrant * grants, s32 grantCount, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount);

#endif
