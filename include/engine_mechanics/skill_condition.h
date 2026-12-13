#ifndef ENGINE_MECHANICS_SKILL_CONDITION_H
#define ENGINE_MECHANICS_SKILL_CONDITION_H

#include "gba/types.h"

enum
{
    SKILL_GRANT_CHARACTER,
    SKILL_GRANT_CLASS,
};

enum
{
    SKILL_COND_ALWAYS,
    SKILL_COND_WOUNDED,
};

struct SkillGrant
{
    u8 source;  // SKILL_GRANT_*
    u16 ownerId;
    u16 skillId;
};

struct SkillDef
{
    u16 skillId;
    s8 rawCritBonus;
    u8 conditionKind; // SKILL_COND_*
};

struct SkillCritContext
{
    u16 charId;
    u16 classId;
    s8 currentHp;
    s8 effectiveMaxHp;
};

#define SKILL_MAX_UNIQUE_IDS 8

#define SKILL_TRACE_CAPACITY 16

enum
{
    SKILL_TRACE_GRANT_MATCH,
    SKILL_TRACE_CONDITION,
    SKILL_TRACE_DUPLICATE,
    SKILL_TRACE_INVALID_REF,
    SKILL_TRACE_RAW_DELTA,
};

struct SkillTraceEvent
{
    u8 kind;  // SKILL_TRACE_*
    u16 skillId;
    s32 value; // running raw delta at the moment of the event
};

struct SkillTraceBuffer
{
    u8 count;
    u8 overflow;
    struct SkillTraceEvent events[SKILL_TRACE_CAPACITY];
};

enum SkillCatalogError
{
    SKILL_CATALOG_OK,
    SKILL_CATALOG_BAD_REF,
    SKILL_CATALOG_DUP_DEF,
};

s32 SkillEvalRawCritBonus(
    const struct SkillGrant * grants, u8 grantCount,
    const struct SkillDef * defs, u8 defCount,
    const struct SkillCritContext * ctx,
    struct SkillTraceBuffer * trace);

s32 SkillEffectiveMaxHp(s32 battleMaxHp, s32 equippedWeaponBonus, s32 combatWeaponBonus);

enum SkillCatalogError SkillValidateCatalog(
    const struct SkillGrant * grants, u8 grantCount,
    const struct SkillDef * defs, s32 defCount);

#endif