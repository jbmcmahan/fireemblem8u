#include "global.h"
#include "bmbattle.h"
#include "bmskills.h"
#include "bmunit.h"
#include "bmitem.h"
#include "engine_mechanics/skill_condition.h"
#include "constants/classes.h"

#ifdef BLOOD_FURY_TEST_HACK
#include "skill_grants_catalog_seth.h"
#else
#include "skill_grants_catalog.h"
#endif

void ApplySkillRawCritBonus(struct BattleUnit *bu)
{
    struct SkillCritContext ctx;
    s32 delta;

    if (bu->unit.pCharacterData == NULL)
        return;

    ctx.charId = UNIT_CHAR_ID(&bu->unit);
    ctx.classId = (bu->unit.pClassData != NULL) ? UNIT_CLASS_ID(&bu->unit) : CLASS_NONE;
    ctx.currentHp = bu->hpInitial;
    ctx.effectiveMaxHp = (s8)SkillEffectiveMaxHp(
        bu->unit.maxHP,
        GetItemHpBonus(GetUnitEquippedWeapon(&bu->unit)),
        GetItemHpBonus(bu->weapon));

    delta = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        &ctx, NULL);

    bu->battleCritRate += delta;
}