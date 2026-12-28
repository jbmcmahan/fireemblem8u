#include "global.h"
#include "bmbattle.h"
#include "bmskills.h"
#include "bmunit.h"
#include "bmitem.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_roster.h"
#include "engine_mechanics/skill_phase_start.h"
#include "engine_mechanics/skill_phase_display.h"
#include "bmusailment.h"
#include "variables.h"
#include "constants/classes.h"

#if defined(CURIOUS_DANCE_TEST_HACK)
#include "skill_grants_catalog_curious_dance.h"
#elif defined(BLOOD_FURY_TEST_HACK)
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
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        &ctx, NULL);

    bu->battleCritRate += delta;
}

static s8 SkillRosterFactionSlots(int faction, int * firstId, s32 * slotCount)
{
    switch (faction)
    {
    case FACTION_BLUE:
        *firstId = FACTION_BLUE + 1;
        *slotCount = 62;
        return 1;

    case FACTION_RED:
        *firstId = FACTION_RED + 1;
        *slotCount = 50;
        return 1;

    case FACTION_GREEN:
        *firstId = FACTION_GREEN + 1;
        *slotCount = 20;
        return 1;

    case FACTION_PURPLE:
        *firstId = FACTION_PURPLE + 1;
        *slotCount = 5;
        return 1;

    default:
        return 0;
    }
}

struct SkillRosterFillContext
{
    int firstId;
    u8 faction;
};

static void SkillRosterFillFromLiveUnits(s32 index, struct SkillRosterUnit * snap, void * context)
{
    struct Unit * unit = GetUnit(((struct SkillRosterFillContext *)context)->firstId + index);

    snap->depId = (u16)(((struct SkillRosterFillContext *)context)->firstId + index);
    snap->isValid = UNIT_IS_VALID(unit);

    if (!snap->isValid)
    {
        snap->charId = 0;
        snap->classId = 0;
        snap->x = 0;
        snap->y = 0;
        snap->currentHp = 0;
        snap->effectiveMaxHp = 0;
        snap->faction = ((struct SkillRosterFillContext *)context)->faction;
        snap->state = SKILL_ROSTER_STATE_UNAVAILABLE;
        return;
    }

    snap->charId = UNIT_CHAR_ID(unit);
    snap->classId = (unit->pClassData != NULL) ? UNIT_CLASS_ID(unit) : CLASS_NONE;
    snap->x = unit->xPos;
    snap->y = unit->yPos;
    snap->currentHp = unit->curHP;
    snap->effectiveMaxHp = (s16)GetUnitMaxHp(unit);
    snap->faction = (u8)UNIT_FACTION(unit);

    snap->state = SKILL_ROSTER_STATE_NONE;
    if (unit->state & US_DEAD)
        snap->state |= SKILL_ROSTER_STATE_DEAD;
    if (unit->state & US_NOT_DEPLOYED)
        snap->state |= SKILL_ROSTER_STATE_NOT_DEPLOYED;
    if (unit->state & US_RESCUED)
        snap->state |= SKILL_ROSTER_STATE_RESCUED;
    if (unit->state & US_BIT16)
        snap->state |= SKILL_ROSTER_STATE_UNAVAILABLE;
}

enum SkillRosterResult SkillRosterBuildForFaction(int faction, u16 skillId, struct SkillTargetCandidate * outRoster, s32 rosterCapacity, s32 * outRosterCount, u16 * outOwners, s32 ownerCapacity, s32 * outOwnerCount)
{
    struct SkillRosterFillContext context;
    s32 slotCount;

    if (outRosterCount != NULL)
        *outRosterCount = 0;
    if (outOwnerCount != NULL)
        *outOwnerCount = 0;

    if (!SkillRosterFactionSlots(faction, &context.firstId, &slotCount))
        return SKILL_ROSTER_INVALID_ARG;

    context.faction = (u8)faction;

    return SkillBuildRosterFromSource(
        SkillRosterFillFromLiveUnits, &context, slotCount,
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        skillId, (u8)faction,
        outRoster, rosterCapacity, outRosterCount,
        outOwners, ownerCapacity, outOwnerCount);
}

static enum SkillRosterResult SkillPhaseStartRosterBuildLive(void * context, u16 skillId, u8 activeFaction, struct SkillTargetCandidate * roster, s32 rosterCapacity, s32 * outRosterCount, u16 * owners, s32 ownerCapacity, s32 * outOwnerCount)
{
    (void)context;
    return SkillRosterBuildForFaction((int)activeFaction, skillId, roster, rosterCapacity, outRosterCount, owners, ownerCapacity, outOwnerCount);
}

static struct Unit * SkillPhaseStartLiveUnit(u16 depId)
{
    if (!SkillDeployIdIsLive(depId))
        return NULL;

    return GetUnit((int)depId);
}

static void SkillPhaseStartProbeLive(u16 depId, struct SkillPhaseStartUnit * out, void * context)
{
    struct Unit * unit;
    (void)context;

    out->isValid = 0;
    out->faction = 0;
    out->state = SKILL_ROSTER_STATE_UNAVAILABLE;
    out->currentHp = 0;
    out->effectiveMaxHp = 0;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit))
        return;

    out->isValid = 1;
    out->faction = (u8)UNIT_FACTION(unit);
    out->currentHp = unit->curHP;
    out->effectiveMaxHp = (s16)GetUnitMaxHp(unit);
    out->state = SKILL_ROSTER_STATE_NONE;
    if (unit->state & US_DEAD)
        out->state |= SKILL_ROSTER_STATE_DEAD;
    if (unit->state & US_NOT_DEPLOYED)
        out->state |= SKILL_ROSTER_STATE_NOT_DEPLOYED;
    if (unit->state & US_RESCUED)
        out->state |= SKILL_ROSTER_STATE_RESCUED;
    if (unit->state & US_BIT16)
        out->state |= SKILL_ROSTER_STATE_UNAVAILABLE;
}

static s8 SkillPhaseStartApplyCheckLive(u16 depId, s16 delta, void * context)
{
    struct Unit * unit;
    u8 activeFaction = *(u8 *)context;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit))
        return 0;

    return SkillPhaseStartHealAllowed(
        delta,
        UNIT_IS_VALID(unit),
        (u8)UNIT_FACTION(unit),
        (s8)((unit->state & (US_DEAD | US_NOT_DEPLOYED | US_RESCUED | US_BIT16)) != 0),
        unit->curHP,
        (s16)GetUnitMaxHp(unit),
        activeFaction);
}

struct SkillPhaseStartCommitContext
{
    struct SkillPhaseDisplayQueue * queue;
};

static void SkillPhaseStartCommitHpLive(u16 depId, s16 delta, void * context)
{
    struct Unit * unit;
    struct SkillPhaseStartCommitContext * commitContext = (struct SkillPhaseStartCommitContext *)context;

    unit = SkillPhaseStartLiveUnit(depId);
    if (unit == NULL || !UNIT_IS_VALID(unit) || delta <= 0)
        return;

    AddUnitHp(unit, (int)delta);

    if (commitContext != NULL && commitContext->queue != NULL && delta <= 255)
        (void)SkillPhaseDisplayRecord(commitContext->queue, depId, delta);
}

s8 StartPhaseSkillHealDisplay(ProcPtr proc)
{
    struct SkillTargetCandidate * roster;
    u16 * owners;
    struct SkillPhaseOffer * scratch;
    struct SkillPhaseChange * changes;
    struct SkillPhaseChange * plan;
    struct SkillPhaseDisplayQueue displayQueue;
    struct SkillPhaseStartCommitContext commitContext;
    ProcPtr displayProc;
    enum SkillPhaseStartResult result;
    u8 activeFaction;

    if (SKILL_CATALOG_PHASE_COUNT <= 0)
        return TRUE;

    roster = (struct SkillTargetCandidate *)gGenericBuffer;
    owners = (u16 *)(roster + 62);
    scratch = (struct SkillPhaseOffer *)(owners + 62);
    changes = (struct SkillPhaseChange *)(scratch + 62);
    plan = (struct SkillPhaseChange *)(changes + 62);
    activeFaction = (u8)gPlaySt.faction;

    if (!SkillPhaseDisplayInit(&displayQueue, activeFaction))
        return TRUE;

    commitContext.queue = &displayQueue;

    result = SkillRunPhaseHealing(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        activeFaction,
        SkillPhaseStartRosterBuildLive, NULL,
        SkillPhaseStartProbeLive, NULL,
        SkillPhaseStartApplyCheckLive, &activeFaction,
        SkillPhaseStartCommitHpLive, &commitContext,
        roster, 62, owners, 62, scratch, 62, changes, 62, plan, 62);

    if (result != SKILL_PHASE_START_OK)
        return TRUE;
    if (SkillPhaseDisplayCount(&displayQueue) <= 0)
        return TRUE;

    displayProc = Proc_StartBlocking(gProcScr_SkillPhaseHealDisplay, proc);
    if (displayProc == NULL)
        return TRUE;

    SkillPhaseHealDisplay_Fill(displayProc, &displayQueue);

    return FALSE;
}
