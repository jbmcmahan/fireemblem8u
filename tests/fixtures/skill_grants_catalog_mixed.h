#ifndef SKILL_GRANTS_CATALOG_MIXED_H
#define SKILL_GRANTS_CATALOG_MIXED_H

// Host-test-only fixture: one logical catalog mixing a combat skill
// (Blood Fury, with crit effect) and a non-combat ally-healing skill
// (registry-only). Used to prove that validation, ownership, roster
// construction and crit evaluation all consume the same tables without
// requiring a crit definition for the ally-healing skill.

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"

#define SKILL_MIXED_BLOOD_FURY 1
#define SKILL_MIXED_ALLY_HEAL 2

#define SKILL_MIXED_DEFS_COUNT    2
#define SKILL_MIXED_CRIT_COUNT    1
#define SKILL_MIXED_GRANTS_COUNT  3

static CONST_DATA struct SkillDef sMixedDefs[] =
{
    { SKILL_MIXED_BLOOD_FURY, SKILL_EFFECT_RAW_CRIT },
    { SKILL_MIXED_ALLY_HEAL, SKILL_EFFECT_PHASE_HEAL },
};

static CONST_DATA struct SkillCritEffect sMixedCritEffects[] =
{
    { SKILL_MIXED_BLOOD_FURY, 10, SKILL_COND_WOUNDED },
};

static CONST_DATA struct SkillGrant sMixedGrants[] =
{
    { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_MIXED_BLOOD_FURY },
    { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MIXED_ALLY_HEAL },
    { SKILL_GRANT_CLASS, CLASS_CLERIC, SKILL_MIXED_ALLY_HEAL },
};

#endif // SKILL_GRANTS_CATALOG_MIXED_H
