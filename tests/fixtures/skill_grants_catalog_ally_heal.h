#ifndef SKILL_GRANTS_CATALOG_ALLY_HEAL_H
#define SKILL_GRANTS_CATALOG_ALLY_HEAL_H

// Host-test-only fixture: a non-combat ally-healing skill granted by
// character and by class, registered as SKILL_EFFECT_PHASE_HEAL with
// deliberately NO SkillCritEffect. SkillUnitHasSkill must still report
// ownership, and SkillEvalRawCritBonus must skip it silently. This
// fixture is never shipped: the default catalog stays empty and no
// playable character gains the fixture skill in this increment.

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"

#define SKILL_ALLY_HEAL 2

#define SKILL_FIXTURE_ALLY_HEAL_DEFS_COUNT   1
#define SKILL_FIXTURE_ALLY_HEAL_CRIT_COUNT   0
#define SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT 2

static CONST_DATA struct SkillDef sFixtureAllyHealDefs[] =
{
    { SKILL_ALLY_HEAL, SKILL_EFFECT_PHASE_HEAL },
};

static CONST_DATA struct SkillCritEffect sFixtureAllyHealCritEffects[] = { {0} };

static CONST_DATA struct SkillGrant sFixtureAllyHealGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ALLY_HEAL },
    { SKILL_GRANT_CLASS, CLASS_CLERIC, SKILL_ALLY_HEAL },
};

#endif // SKILL_GRANTS_CATALOG_ALLY_HEAL_H