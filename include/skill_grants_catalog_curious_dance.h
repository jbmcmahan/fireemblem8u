#ifndef SKILL_GRANTS_CATALOG_CURIOUS_DANCE_PRODUCTION_H
#define SKILL_GRANTS_CATALOG_CURIOUS_DANCE_PRODUCTION_H

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_adjacency.h"
#include "engine_mechanics/skill_isolation.h"
#include "engine_mechanics/skill_phase.h"
#include "constants/characters.h"
#include "constants/classes.h"
#include "constants/skill_ids.h"


#define SKILL_CATALOG_DEFS_COUNT       1
#define SKILL_CATALOG_CRIT_COUNT       0
#define SKILL_CATALOG_PHASE_COUNT      1
#define SKILL_CATALOG_ADJACENCY_COUNT  0
#define SKILL_CATALOG_ISOLATION_COUNT  0
#define SKILL_CATALOG_INITIATOR_COUNT  0
#define SKILL_CATALOG_GRANTS_COUNT     2

static CONST_DATA struct SkillDef sSkillDefs[] =
{
    { SKILL_CURIOUS_DANCE, SKILL_EFFECT_PHASE_HEAL, 0 },
};

static CONST_DATA struct SkillCritEffect sSkillCritEffects[] = { {0} };

static CONST_DATA struct SkillAdjacencyEffect sSkillAdjacencyEffects[] = { {0} };
static CONST_DATA struct SkillIsolationEffect sSkillIsolationEffects[] = { {0} };

static CONST_DATA struct SkillPhaseEffect sSkillPhaseEffects[] =
{
    { SKILL_CURIOUS_DANCE, { 1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION, SKILL_PHASE_COMBINE_HIGHEST, 0, SKILL_PHASE_TARGET_ALL_IN_RANGE, SKILL_PHASE_HEAL_PERCENT_MAX, 10 } },
};

static CONST_DATA struct SkillInitiatorEffect sSkillInitiatorEffects[] = { {0} };

static CONST_DATA struct SkillGrant sSkillGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_CURIOUS_DANCE },
    { SKILL_GRANT_CLASS, CLASS_CLERIC, SKILL_CURIOUS_DANCE },
};

#endif