#ifndef SKILL_GRANTS_CATALOG_H
#define SKILL_GRANTS_CATALOG_H

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_adjacency.h"
#include "engine_mechanics/skill_isolation.h"
#include "constants/skill_ids.h"

#define SKILL_CATALOG_DEFS_COUNT       0
#define SKILL_CATALOG_CRIT_COUNT       0
#define SKILL_CATALOG_PHASE_COUNT      0
#define SKILL_CATALOG_ADJACENCY_COUNT  0
#define SKILL_CATALOG_ISOLATION_COUNT  0
#define SKILL_CATALOG_INITIATOR_COUNT  0
#define SKILL_CATALOG_GRANTS_COUNT     0

static CONST_DATA struct SkillDef sSkillDefs[] = { {0} };
static CONST_DATA struct SkillCritEffect sSkillCritEffects[] = { {0} };
static CONST_DATA struct SkillPhaseEffect sSkillPhaseEffects[] = { {0} };
static CONST_DATA struct SkillAdjacencyEffect sSkillAdjacencyEffects[] = { {0} };
static CONST_DATA struct SkillIsolationEffect sSkillIsolationEffects[] = { {0} };
static CONST_DATA struct SkillInitiatorEffect sSkillInitiatorEffects[] = { {0} };

static CONST_DATA struct SkillGrant sSkillGrants[] = { {0} };

#endif