#include "global.h"

#include "bmchain.h"
#include "bmskills.h"
#include "bmbattle.h"
#include "bmunit.h"
#include "bmitem.h"
#include "bmmap.h"
#include "variables.h"
#include "constants/classes.h"
#include "constants/items.h"

#define CHAIN_MAX_STRIKES 5
#define CHAIN_ORDINARY_SLOTS (BATTLE_HIT_MAX - 1)

#if defined(CHAIN_ATTACK_TEST_HACK) || defined(MOVED_TO_TEARS_TEST_HACK) \
    || defined(BRAVE_ASSIST_TEST_HACK) || defined(MIXED_FULL_TEST_HACK)
static CONST_DATA u8 sChainBackupClasses[] = { CLASS_PALADIN };
#define CHAIN_BACKUP_CLASS_COUNT 1
#else
static CONST_DATA u8 sChainBackupClasses[] = { 0 };
#define CHAIN_BACKUP_CLASS_COUNT 0
#endif

static s8 ChainDeploymentValid(u8 id)
{
    int faction = id & 0xC0;

    if (id == 0 || faction == FACTION_PURPLE)
        return FALSE;

    switch (faction)
    {
    case FACTION_BLUE:
        return id >= 1 && id <= 62;

    case FACTION_GREEN:
        return id >= 0x41 && id <= 0x54;

    case FACTION_RED:
        return id >= 0x81 && id <= 0xB2;

    default:
        return FALSE;
    }
}

static s8 ChainPositionValid(const struct Unit * unit)
{
    return unit != NULL && gBmMapSize.x > 0 && gBmMapSize.y > 0
        && unit->xPos >= 0 && unit->xPos < gBmMapSize.x
        && unit->yPos >= 0 && unit->yPos < gBmMapSize.y;
}

static s8 ChainUnitIdentityValid(const struct Unit * unit)
{
    if (unit == NULL || !UNIT_IS_VALID(unit) || unit->pClassData == NULL
        || UNIT_CHAR_ID(unit) == 0 || UNIT_CLASS_ID(unit) == CLASS_NONE)
        return FALSE;

    return TRUE;
}

static s8 ChainUnitValid(const struct Unit * unit, u8 id)
{
    if (!ChainUnitIdentityValid(unit) || (u8)unit->index != id
        || !ChainDeploymentValid(id) || unit->curHP <= 0
        || (unit->state & (US_UNAVAILABLE | US_RESCUED | US_IN_BALLISTA)))
        return FALSE;

    return TRUE;
}

static s8 ChainActorSelected(const struct Unit * live, u8 id)
{
    if (gActiveUnit != NULL && gActiveUnit != live)
        return FALSE;
    if (gActiveUnitId != 0 && gActiveUnitId != id)
        return FALSE;

    return gActiveUnit == live || gActiveUnitId == id;
}

static struct Unit * ChainCombatantLive(const struct BattleUnit * bu, s8 initiator)
{
    struct Unit * live;
    u8 id;
    u8 mapId;

    if (bu == NULL)
        return NULL;

    id = (u8)bu->unit.index;
    if (!ChainUnitValid(&bu->unit, id) || !ChainPositionValid(&bu->unit))
        return NULL;

    live = GetUnit((int)id);
    if (!ChainUnitValid(live, id) || !ChainPositionValid(live)
        || live->pCharacterData != bu->unit.pCharacterData
        || live->pClassData != bu->unit.pClassData
        || live->curHP != bu->unit.curHP)
        return NULL;

    if (!initiator)
    {
        if (((live->state | bu->unit.state) & US_HIDDEN) || live->xPos != bu->unit.xPos
            || live->yPos != bu->unit.yPos
            || gBmMapUnit == NULL || gBmMapUnit[live->yPos] == NULL
            || gBmMapUnit[live->yPos][live->xPos] != id)
            return NULL;
        return live;
    }

    if (((live->state | bu->unit.state) & US_HIDDEN) && !ChainActorSelected(live, id))
        return NULL;
    if (gBmMapUnit == NULL || gBmMapUnit[bu->unit.yPos] == NULL)
        return NULL;

    // A selected unit can be between tiles, and AI can simulate a destination.
    // The prepared tile must still be usable by this combatant.
    mapId = gBmMapUnit[bu->unit.yPos][bu->unit.xPos];
    if (mapId != 0 && mapId != id)
        return NULL;

    return live;
}

static s8 ChainCombatantsValid(const struct BattleUnit * actor, const struct BattleUnit * target)
{
    u8 actorId;
    u8 targetId;

    if (actor == NULL || target == NULL || gBmMapUnit == NULL
        || (gBmSt.gameStateBits & (BM_FLAG_LINKARENA | BM_FLAG_PREPSCREEN)))
        return FALSE;

    if (ChainCombatantLive(actor, TRUE) == NULL
        || ChainCombatantLive(target, FALSE) == NULL)
        return FALSE;

    actorId = (u8)actor->unit.index;
    targetId = (u8)target->unit.index;
    if (actorId == targetId
        || (actorId & FACTION_RED) == (targetId & FACTION_RED)
        || (actor->unit.xPos == target->unit.xPos
            && actor->unit.yPos == target->unit.yPos))
        return FALSE;

    return TRUE;
}

static s8 ChainCounterEligible(const struct BattleUnit * bu)
{
    // An armed counter still consumes hit slots when its displayed Atk is 0xFF.
    return bu != NULL && bu->canCounter && bu->weapon != 0;
}

static s8 ChainWeaponEligible(const struct BattleUnit * bu)
{
    int item;

    if (!ChainCounterEligible(bu) || bu->battleAttack == 0xFF
        || !(bu->weaponAttributes & IA_WEAPON) || (bu->weaponAttributes & IA_STAFF))
        return FALSE;

    item = bu->weapon;
    if (GetItemIndex(item) == ITEM_MONSTER_STONE
        || GetItemWeaponEffect(item) == WPN_EFFECT_HPHALVE)
        return FALSE;

    return TRUE;
}

static s8 ChainFollowupEligible(const struct BattleUnit * bu)
{
    if (!ChainCounterEligible(bu))
        return FALSE;

    // BattleGetFollowUpOrder checks the previous weapon for HP-halving and
    // the current weapon for Stone. Keep the same conservative reservation.
    if (GetItemWeaponEffect(bu->weaponBefore) == WPN_EFFECT_HPHALVE
        || GetItemIndex(bu->weapon) == ITEM_MONSTER_STONE)
        return FALSE;

    return TRUE;
}

static s32 ChainStrikeCount(const struct BattleUnit * bu)
{
    return (bu->weaponAttributes & IA_BRAVE) ? 2 : 1;
}

static s32 ChainAttackGetCapacity(const struct BattleUnit * actor, const struct BattleUnit * target)
{
    s32 reserved;
    s32 actorHits;
    s32 actorFollowupHits = 0;
    s32 defenderHits = 0;
    s32 defenderFollowupHits = 0;
    s32 speedDifference;

    if (actor == NULL || target == NULL || !ChainWeaponEligible(actor))
        return 0;

    actorHits = ChainStrikeCount(actor);
    if (ChainFollowupEligible(actor))
        actorFollowupHits = actorHits;
    if (ChainCounterEligible(target))
    {
        defenderHits = ChainStrikeCount(target);
        if (ChainFollowupEligible(target))
            defenderFollowupHits = defenderHits;
    }

    reserved = actorHits + defenderHits;

    // Match BattleGetFollowUpOrder's conservative speed boundary without
    // calling GetBattleUnitHitCount, which writes the global hit iterator.
    if (target->battleSpeed <= 250)
    {
        speedDifference = (s32)actor->battleSpeed - (s32)target->battleSpeed;
        if (speedDifference < 0)
            speedDifference = -speedDifference;

        if (actor->weaponAttributes & BATTLE_WEAPON_PINCER)
            reserved += actorFollowupHits;
        else if (speedDifference >= BATTLE_FOLLOWUP_SPEED_THRESHOLD)
        {
            if (actor->battleSpeed > target->battleSpeed && !(actor->weaponAttributes & IA_SMASH))
                reserved += actorFollowupHits;
            else if (actor->battleSpeed < target->battleSpeed)
                reserved += defenderFollowupHits;
        }
    }

    reserved = CHAIN_ORDINARY_SLOTS - reserved;
    if (reserved < 0)
        return 0;
    if (reserved > CHAIN_MAX_STRIKES)
        return CHAIN_MAX_STRIKES;
    return reserved;
}

static s8 ChainBackupClassAllowed(const struct Unit * unit)
{
    s32 i;

    for (i = 0; i < CHAIN_BACKUP_CLASS_COUNT; i++)
        if (unit->pClassData->number == sChainBackupClasses[i])
            return TRUE;

    return FALSE;
}

static s8 ChainHelperWeaponValid(struct Unit * helper, const struct BattleUnit * target)
{
    int slot;
    int item;
    int attributes;
    s32 dx;
    s32 dy;
    s32 distance;

    slot = GetUnitEquippedWeaponSlot(helper);
    if (slot < 0 || slot >= UNIT_ITEM_COUNT)
        return FALSE;

    item = helper->items[slot];
    if (item == 0 || GetItemUses(item) <= 0)
        return FALSE;

    attributes = GetItemAttributes(item);
    if (!(attributes & IA_WEAPON) || (attributes & IA_STAFF)
        || GetItemIndex(item) == ITEM_MONSTER_STONE
        || GetItemWeaponEffect(item) == WPN_EFFECT_HPHALVE
        || !CanUnitUseWeaponNow(helper, item))
        return FALSE;

    dx = (s32)helper->xPos - (s32)target->unit.xPos;
    dy = (s32)helper->yPos - (s32)target->unit.yPos;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    distance = dx + dy;

    return IsItemCoveringRange(item, distance) != 0;
}

static s8 ChainHelperValid(struct Unit * helper, u8 id,
    const struct BattleUnit * actor, const struct BattleUnit * target)
{
    if (helper == NULL || !ChainUnitValid(helper, id)
        || !ChainBackupClassAllowed(helper)
        || (helper->state & (US_HIDDEN | US_UNAVAILABLE | US_RESCUED | US_IN_BALLISTA))
        || helper->statusIndex == UNIT_STATUS_SLEEP
        || helper->statusIndex == UNIT_STATUS_BERSERK
        || helper->statusIndex == UNIT_STATUS_PETRIFY
        || helper->statusIndex == UNIT_STATUS_13
        || !ChainPositionValid(helper) || gBmMapUnit == NULL
        || gBmMapUnit[helper->yPos] == NULL
        || gBmMapUnit[helper->yPos][helper->xPos] != id)
        return FALSE;

    if ((helper->xPos == actor->unit.xPos && helper->yPos == actor->unit.yPos)
        || (helper->xPos == target->unit.xPos && helper->yPos == target->unit.yPos))
        return FALSE;

    return ChainHelperWeaponValid(helper, target);
}

static s8 ChainAdjacent(const struct BattleUnit * actor, const struct BattleUnit * target)
{
    s32 dx = (s32)actor->unit.xPos - (s32)target->unit.xPos;
    s32 dy = (s32)actor->unit.yPos - (s32)target->unit.yPos;

    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    return dx + dy == 1;
}

void BuildChainAttackPlan(struct ChainAttackPlan * plan,
    const struct BattleUnit * actor, const struct BattleUnit * target,
    u16 config, s8 scripted)
{
    s32 capacity;
    s32 id;
    s32 i;
    u8 actorId;

    if (plan == NULL)
        return;

    plan->count = 0;
    plan->damage = 0;
    for (i = 0; i < CHAIN_MAX_STRIKES; i++)
        plan->helpers[i] = 0;

    if (CHAIN_BACKUP_CLASS_COUNT == 0 || scripted
        || (config & ~(BATTLE_CONFIG_MAPCOMBAT | BATTLE_CONFIG_REAL | BATTLE_CONFIG_SIMULATE)) != 0
        || (config & (BATTLE_CONFIG_REAL | BATTLE_CONFIG_SIMULATE)) == 0
        || (config & (BATTLE_CONFIG_REAL | BATTLE_CONFIG_SIMULATE))
            == (BATTLE_CONFIG_REAL | BATTLE_CONFIG_SIMULATE)
        || (config & BATTLE_CONFIG_MAPCOMBAT) == 0
        || !ChainCombatantsValid(actor, target)
        || !ChainWeaponEligible(actor))
        return;

    // A triangle attack keeps its vanilla partner resolution instead of also
    // scheduling a separate chain prefix.
    if ((UNIT_CATTRIBUTES(&actor->unit) & CA_TRIANGLEATTACK_ANY)
        && ChainAdjacent(actor, target))
        return;

    capacity = ChainAttackGetCapacity(actor, target);
    if (capacity <= 0)
        return;

    actorId = (u8)actor->unit.index;
    for (id = 1; id <= 0xFF && plan->count < capacity; id++)
    {
        struct Unit * helper;
        u8 helperId = (u8)id;

        if (!ChainDeploymentValid(helperId)
            || (helperId & FACTION_RED) != (actorId & FACTION_RED)
            || helperId == actorId || helperId == (u8)target->unit.index)
            continue;

        helper = GetUnit(id);
        if (!ChainHelperValid(helper, helperId, actor, target))
            continue;

        // Check against already admitted positions as well as the map's
        // unique occupancy, so a malformed map cannot duplicate a helper.
        for (i = 0; i < plan->count; i++)
        {
            struct Unit * previous = GetUnit(plan->helpers[i]);
            if (previous != NULL && previous->xPos == helper->xPos
                && previous->yPos == helper->yPos)
                break;
        }
        if (i < plan->count)
            continue;

        if (plan->count == 0)
        {
            s32 damage = (s32)target->unit.maxHP / 10;
            if (damage < 1)
                damage = 1;
            plan->damage = (u8)damage;
        }
        plan->helpers[plan->count] = helperId;
        plan->count++;

        // Reserve the normal assist first. Its repeat needs a separate hit
        // record and roll, and must never displace an ordinary round or END.
        if (plan->count < capacity && SkillUnitBraveAssistBonus(helper))
        {
            plan->helpers[plan->count] = helperId;
            plan->count++;
        }
    }
}

s32 ResolveChainAttacks(const struct ChainAttackPlan * plan,
    struct BattleUnit * actor, struct BattleUnit * target,
    struct BattleHit * hits, s32 capacity, s8 simulate, s8 (*roll)(int))
{
    s32 emitted = 0;
    s32 i;

    if (plan == NULL || actor == NULL || target == NULL || hits == NULL
        || plan->count < 1 || plan->count > CHAIN_MAX_STRIKES
        || capacity < plan->count || plan->damage == 0
        || target->unit.curHP <= 0 || (!simulate && roll == NULL)
        || plan->damage > BATTLE_MAX_DAMAGE)
        return 0;

    for (i = 0; i < plan->count; i++)
    {
        struct BattleHit * hit;
        s32 damage;
        s8 miss = FALSE;

        if (target->unit.curHP <= 0)
            break;

        if (!simulate && !roll(80))
            miss = TRUE;

        damage = miss ? 0 : plan->damage;
        if (damage > target->unit.curHP)
            damage = target->unit.curHP;

        hit = hits + emitted;
        hit->attributes = BATTLE_HIT_ATTR_CHAIN | (miss ? BATTLE_HIT_ATTR_MISS : 0);
        hit->info = emitted == 0 ? BATTLE_HIT_INFO_BEGIN : 0;
        hit->hpChange = (s8)damage;

        if (!miss)
        {
            target->unit.curHP -= (s8)damage;
            if (target->unit.curHP < 0)
                target->unit.curHP = 0;
        }

        emitted++;
        if (target->unit.curHP == 0)
        {
            hit->info |= BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET;
            actor->nonZeroDamage = TRUE;
            break;
        }
    }

    return emitted;
}
