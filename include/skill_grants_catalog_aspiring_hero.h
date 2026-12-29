#ifndef SKILL_GRANTS_CATALOG_ASPIRING_HERO_H
#define SKILL_GRANTS_CATALOG_ASPIRING_HERO_H

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_adjacency.h"
#include "engine_mechanics/skill_isolation.h"
#include "engine_mechanics/skill_phase.h"
#include "constants/characters.h"
#include "constants/skill_ids.h"


#define SKILL_CATALOG_DEFS_COUNT        1
#define SKILL_CATALOG_CRIT_COUNT        0
#define SKILL_CATALOG_PHASE_COUNT       0
#define SKILL_CATALOG_ADJACENCY_COUNT   0
#define SKILL_CATALOG_ISOLATION_COUNT   1
#define SKILL_CATALOG_INITIATOR_COUNT   0
#define SKILL_CATALOG_GRANTS_COUNT      1

static CONST_DATA struct SkillDef sSkillDefs[] =
{
    { SKILL_ASPIRING_HERO, SKILL_EFFECT_ISOLATION, 0 },
};

static CONST_DATA struct SkillCritEffect sSkillCritEffects[] = { {0} };

static CONST_DATA struct SkillPhaseEffect sSkillPhaseEffects[] = { {0} };

static CONST_DATA struct SkillAdjacencyEffect sSkillAdjacencyEffects[] = { {0} };

static CONST_DATA struct SkillIsolationEffect sSkillIsolationEffects[] =
{
    { SKILL_ASPIRING_HERO, 20, -10 },
};

static CONST_DATA struct SkillInitiatorEffect sSkillInitiatorEffects[] = { {0} };

static CONST_DATA struct SkillGrant sSkillGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ASPIRING_HERO },
};

#endif
