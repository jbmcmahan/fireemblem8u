#ifndef SKILL_GRANTS_CATALOG_DUPLICATE_H
#define SKILL_GRANTS_CATALOG_DUPLICATE_H

// Host-test-only fixture: the same Blood Fury skill granted to a character
// AND to a class, to prove dedup applies one delta. Definitions stay isolated
// in host tests; these names never collide with shipped catalogs.

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"

#define SKILL_FIXTURE_BLOOD_FURY 1

#define SKILL_FIXTURE_DUP_DEFS_COUNT   1
#define SKILL_FIXTURE_DUP_CRIT_COUNT   1
#define SKILL_FIXTURE_DUP_GRANTS_COUNT 2

static CONST_DATA struct SkillDef sFixtureDupDefs[] =
{
    { SKILL_FIXTURE_BLOOD_FURY, SKILL_EFFECT_RAW_CRIT },
};

static CONST_DATA struct SkillCritEffect sFixtureDupCritEffects[] =
{
    { SKILL_FIXTURE_BLOOD_FURY, 10, SKILL_COND_WOUNDED },
};

static CONST_DATA struct SkillGrant sFixtureDupGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_FIXTURE_BLOOD_FURY },
    { SKILL_GRANT_CLASS, CLASS_PALADIN, SKILL_FIXTURE_BLOOD_FURY },
};

#endif // SKILL_GRANTS_CATALOG_DUPLICATE_H
