#ifndef SKILL_GRANTS_CATALOG_BIG_PERSONALITY_H
#define SKILL_GRANTS_CATALOG_BIG_PERSONALITY_H

// Opt-in Big Personality catalog: SKILL_BIG_PERSONALITY widens the holder's
// healing staff reach by one tile for Heal, Mend, Recover, Physic, and
// Fortify. Grants are keyed by character, so the skill works for any faction
// that carries it. Moulder is the FE8 playtest stand-in; swaps for other
// owners happen here and in the hack's roster data, never in the engine rule.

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
#define SKILL_CATALOG_ISOLATION_COUNT   0
#define SKILL_CATALOG_INITIATOR_COUNT   0
#define SKILL_CATALOG_GRANTS_COUNT      1

static CONST_DATA struct SkillDef sSkillDefs[] =
{
    { SKILL_BIG_PERSONALITY, SKILL_EFFECT_HEAL_RANGE, 1 },
};

static CONST_DATA struct SkillCritEffect sSkillCritEffects[] = { {0} };

static CONST_DATA struct SkillPhaseEffect sSkillPhaseEffects[] = { {0} };

static CONST_DATA struct SkillAdjacencyEffect sSkillAdjacencyEffects[] = { {0} };

static CONST_DATA struct SkillIsolationEffect sSkillIsolationEffects[] = { {0} };

static CONST_DATA struct SkillInitiatorEffect sSkillInitiatorEffects[] = { {0} };

static CONST_DATA struct SkillGrant sSkillGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_MOULDER, SKILL_BIG_PERSONALITY },
};

#endif