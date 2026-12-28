#ifndef SKILL_GRANTS_CATALOG_INVALID_H
#define SKILL_GRANTS_CATALOG_INVALID_H

// Host-test-only fixture: a grant referencing a skill id with no registry
// entry, alongside one valid grant. The invalid reference must be ignored at
// eval time (flagged INVALID_REF) and rejected by SkillValidateCatalog with
// SKILL_CATALOG_BAD_REF.

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"

#define SKILL_FIXTURE_VALID_SKILL 2
#define SKILL_FIXTURE_MISSING_SKILL 0x7F

#define SKILL_FIXTURE_INVALID_DEFS_COUNT   1
#define SKILL_FIXTURE_INVALID_CRIT_COUNT   1
#define SKILL_FIXTURE_INVALID_GRANTS_COUNT 2

static CONST_DATA struct SkillDef sFixtureInvalidDefs[] =
{
    { SKILL_FIXTURE_VALID_SKILL, SKILL_EFFECT_RAW_CRIT },
};

static CONST_DATA struct SkillCritEffect sFixtureInvalidCritEffects[] =
{
    { SKILL_FIXTURE_VALID_SKILL, 10, SKILL_COND_ALWAYS },
};

static CONST_DATA struct SkillGrant sFixtureInvalidGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_FIXTURE_MISSING_SKILL },
    { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_FIXTURE_VALID_SKILL },
};

#endif // SKILL_GRANTS_CATALOG_INVALID_H
