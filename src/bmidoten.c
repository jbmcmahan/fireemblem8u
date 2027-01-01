#include "global.h"

#include "constants/terrains.h"

#include "bmitem.h"
#include "bmitemuse.h"
#include "bmskills.h"
#include "bmmap.h"
#include "bmphase.h"
#include "bmunit.h"
#include "mu.h"
#include "proc.h"
#include "rng.h"
#include "bmarch.h"
#include "bmmind.h"

#include "engine_mechanics/skill_heal_range.h"
#include "engine_mechanics/skill_staff_range.h"

#include "bmidoten.h"

static void RevertMovementScript(u8* begin, u8* end);

inline void SetWorkingBmMap(u8** map)
{
    gWorkingBmMap = map;
}

void GenerateUnitMovementMap(struct Unit* unit)
{
    SetWorkingMoveCosts(GetUnitMovementCost(unit));
    SetWorkingBmMap(gBmMapMovement);

    GenerateMovementMap(unit->xPos, unit->yPos, UNIT_MOV(unit), unit->index);
}

void GenerateUnitMovementMapExt(struct Unit* unit, s8 movement)
{
    SetWorkingMoveCosts(GetUnitMovementCost(unit));
    SetWorkingBmMap(gBmMapMovement);

    GenerateMovementMap(unit->xPos, unit->yPos, movement, unit->index);
}

void GenerateUnitExtendedMovementMap(struct Unit* unit)
{
    SetWorkingMoveCosts(GetUnitMovementCost(unit));
    SetWorkingBmMap(gBmMapMovement);

    GenerateMovementMap(unit->xPos, unit->yPos, MAP_MOVEMENT_EXTENDED, 0);
    ExtendMovementMapForUnit(unit);
}

void GenerateExtendedMovementMapOnRange(int x, int y, const s8 mct[TERRAIN_COUNT])
{
    SetWorkingMoveCosts(mct);
    SetWorkingBmMap(gBmMapRange);

    GenerateMovementMap(x, y, MAP_MOVEMENT_EXTENDED, 0);
}

void GenerateExtendedMovementMap(int x, int y, const s8 mct[TERRAIN_COUNT])
{
    SetWorkingMoveCosts(mct);
    SetWorkingBmMap(gBmMapMovement);

    GenerateMovementMap(x, y, MAP_MOVEMENT_EXTENDED, 0);
}

void GenerateMovementMapOnWorkingMap(struct Unit* unit, int x, int y, int movement)
{
    SetWorkingMoveCosts(GetUnitMovementCost(unit));

    GenerateMovementMap(x, y, movement, unit->index);
}

void SetWorkingMoveCosts(const s8 mct[TERRAIN_COUNT])
{
    int i;

    for (i = 0; i < TERRAIN_COUNT; ++i)
        gWorkingTerrainMoveCosts[i] = mct[i];
}

// The ARM flood reads the source cost from the working map. Reseeding
// a cheaper tile lets the same code propagate ordinary steps beyond it.
static void FloodFromTile(int x, int y, int cost)
{
    gWorkingBmMap[y][x] = cost;
    gMovMapFillStPool1[0].xPos = x;
    gMovMapFillStPool1[0].yPos = y;
    gMovMapFillStPool1[0].connexion = 5;
    gMovMapFillStPool1[0].leastMoveCost = cost;
    gMovMapFillStPool1[1].connexion = 4;
    CallARM_FillMovementMap();
}

static s8 RelaxClearTheWayTile(int x, int y, int distance)
{
    int terrain, base, cost, best;

    if (x < 0 || x >= gBmMapSize.x || y < 0 || y >= gBmMapSize.y || !gWorkingBmMap[y][x])
        return FALSE;

    terrain = gBmMapTerrain[y][x];
    if (terrain <= TERRAIN_NONE || terrain >= TERRAIN_COUNT)
        return FALSE;

    base = gWorkingTerrainMoveCosts[terrain];
    cost = SkillClearTheWayTerrainCost(distance, base);
    if (cost == base)
        return FALSE;

    // Match MapFloodCoreStep, including the AI's occupancy-free maps.
    if (gMovMapFillState.hasUnit && gBmMapUnit[y][x]
        && ((gBmMapUnit[y][x] ^ gMovMapFillState.unitId) & FACTION_RED))
        return FALSE;

    best = gWorkingBmMap[y][x];
    if (x > 0 && best > gWorkingBmMap[y][x - 1] + cost)
        best = gWorkingBmMap[y][x - 1] + cost;
    if (x + 1 < gBmMapSize.x && best > gWorkingBmMap[y][x + 1] + cost)
        best = gWorkingBmMap[y][x + 1] + cost;
    if (y > 0 && best > gWorkingBmMap[y - 1][x] + cost)
        best = gWorkingBmMap[y - 1][x] + cost;
    if (y + 1 < gBmMapSize.y && best > gWorkingBmMap[y + 1][x] + cost)
        best = gWorkingBmMap[y + 1][x] + cost;

    if (best >= gWorkingBmMap[y][x] || best > gMovMapFillState.movement)
        return FALSE;

    FloodFromTile(x, y, best);
    return TRUE;
}

void ExtendMovementMapForUnit(const struct Unit * unit)
{
    u8 ids[SKILL_ROSTER_MAX_SLOTS];
    int count = SkillCollectClearTheWayHolders(unit, ids, SKILL_ROSTER_MAX_SLOTS);
    int i;
    s8 changed;

    // A later discount can open a route to an earlier one. All updates
    // strictly reduce the cost and never change the movement origin.
    do
    {
        changed = FALSE;
        for (i = 0; i < count; i++)
        {
            const struct Unit * holder = GetUnit(ids[i]);
            int x = holder->xPos;
            int y = holder->yPos;

            changed |= RelaxClearTheWayTile(x, y, 0);
            changed |= RelaxClearTheWayTile(x - 1, y, 1);
            changed |= RelaxClearTheWayTile(x + 1, y, 1);
            changed |= RelaxClearTheWayTile(x, y - 1, 1);
            changed |= RelaxClearTheWayTile(x, y + 1, 1);
        }
    } while (changed);
}

void GenerateMovementMap(int x, int y, int movement, int unitId)
{
    gMovMapFillState.movement = movement;

    if (unitId == 0)
    {
        gMovMapFillState.hasUnit = FALSE;
    }
    else
    {
        // The ARM flood only uses this switch for hostile occupancy.
        // Leave the map intact for destination checks, traps and AI.
        gMovMapFillState.hasUnit = !SkillUnitHasPass(GetUnit((u8)unitId));
        gMovMapFillState.unitId = unitId;
    }

    gMovMapFillState.maxMovementValue = MAP_MOVEMENT_MAX;

    BmMapFill(gWorkingBmMap, -1);

    FloodFromTile(x, y, 0);
    if (unitId)
        ExtendMovementMapForUnit(GetUnit((u8)unitId));
}

void sub_801A570(int connexion, int x, int y)
{
    // This is a C implementation of the ARM (asm) function MapFloodCoreStep
    // Probably used during testing before switching to the a more "optimal" version.

    short tileMovementCost;

    x += gMovMapFillState.src->xPos;
    y += gMovMapFillState.src->yPos;

    tileMovementCost = gWorkingTerrainMoveCosts[gBmMapTerrain[y][x]]
        + (s8) gWorkingBmMap[(u8) gMovMapFillState.src->yPos][(u8) gMovMapFillState.src->xPos];

    if (tileMovementCost >= gWorkingBmMap[y][x])
        return;

    if (gMovMapFillState.hasUnit && gBmMapUnit[y][x])
        if ((gBmMapUnit[y][x] ^ gMovMapFillState.unitId) & 0x80)
            return;

    if (tileMovementCost > gMovMapFillState.movement)
        return;

    gMovMapFillState.dst->xPos = x;
    gMovMapFillState.dst->yPos = y;
    gMovMapFillState.dst->connexion = connexion;
    gMovMapFillState.dst->leastMoveCost = tileMovementCost;

    gMovMapFillState.dst++;

    gWorkingBmMap[y][x] = tileMovementCost;
}

void GenerateBestMovementScript(int x, int y, u8 output[])
{
    u8* outputStart = output;

    short bestCost;
    short bestDirectionCount;

    u8 neighbourCosts[4];
    u8 bestDirections[4];

    short nextDirection = 0;

    int i;

    // The basic algorithm here is:
    // 1. start from the end point
    // 2. get on the point that's closest to the origin (lowest cost)
    // 3. write direction to output
    // 4. repeat 2-4 until we reached origin (cost = 0)
    // 5. reverse and terminate output

    // As we build the list *in reverse*, the directions are also "reversed" as we traverse the path.

    while (((s8**) gWorkingBmMap)[y][x] != 0)
    {
        // Build neighbor cost list

        if (x == (gBmMapSize.x - 1))
            neighbourCosts[MOVE_CMD_MOVE_LEFT] |= 0xFF;
        else
            neighbourCosts[MOVE_CMD_MOVE_LEFT] = gWorkingBmMap[y][x+1];

        if (x == 0)
            neighbourCosts[MOVE_CMD_MOVE_RIGHT] |= 0xFF;
        else
            neighbourCosts[MOVE_CMD_MOVE_RIGHT] = gWorkingBmMap[y][x-1];

        if (y == (gBmMapSize.y - 1))
            neighbourCosts[MOVE_CMD_MOVE_UP] |= 0xFF;
        else
            neighbourCosts[MOVE_CMD_MOVE_UP] = gWorkingBmMap[y+1][x];

        if (y == 0)
            neighbourCosts[MOVE_CMD_MOVE_DOWN] |= 0xFF;
        else
            neighbourCosts[MOVE_CMD_MOVE_DOWN] = gWorkingBmMap[y-1][x];

        // find best cost

        bestCost = 0x100;
        bestDirectionCount = 0;

        for (i = 0; i < 4; ++i)
            if (bestCost > neighbourCosts[i])
                bestCost = neighbourCosts[i];

        // list all directions that have best cost

        for (i = 0; i < 4; ++i)
            if (bestCost == neighbourCosts[i])
                bestDirections[bestDirectionCount++] = i;

        // get next direction (choose randomly if necessary)

        switch (bestDirectionCount)
        {

        case 1:
            nextDirection = bestDirections[0];
            break;

        case 2:
            nextDirection = bestDirections[NextRN_N(2)];
            break;

        case 3:
            nextDirection = bestDirections[NextRN_N(3)];
            break;

        case 4:
            nextDirection = bestDirections[NextRN_N(4)];
            break;

        } // switch (bestDirectionCount)

        // write next direction

        *output++ = nextDirection;

        // update position given direction
        // reminder: directions are reversed

        switch (nextDirection)
        {

        case MOVE_CMD_MOVE_LEFT:
            x++;
            break;

        case MOVE_CMD_MOVE_RIGHT:
            x--;
            break;

        case MOVE_CMD_MOVE_UP:
            y++;
            break;

        case MOVE_CMD_MOVE_DOWN:
            y--;
            break;

        } // switch (nextDirection)
    }

    // reverse and terminate output
    RevertMovementScript(outputStart, output);
}

void RevertMovementScript(u8* begin, u8* end)
{
    u8 buffer[MOVE_CMD_MAX_COUNT];

    u8* it = buffer;

    while (end > begin)
        *it++ = *--end;

    *it = MOVE_CMD_HALT;

    for (it = buffer; *it != MOVE_CMD_HALT;)
        *begin++ = *it++;

    *begin = MOVE_CMD_HALT;
}

void UnitApplyWorkingMovementScript(struct Unit* unit, int x, int y)
{
    u8* it = gWorkingMovementScript;
    s8 pass = SkillUnitHasPass(unit);
    u8 * safe = it;
    int safeX = x, safeY = y;

    for (;;) {
        gActionData.xMove = x;
        gActionData.yMove = y;

        switch (*it)
        {

        case MOVE_CMD_MOVE_UP: // up
            y--;
            break;

        case MOVE_CMD_MOVE_DOWN: // down
            y++;
            break;

        case MOVE_CMD_MOVE_LEFT: // left
            x--;
            break;

        case MOVE_CMD_MOVE_RIGHT: // right
            x++;
            break;

        } // switch (*it)

        if (pass && (gBmMapUnit[y][x] || (gBmMapHidden[y][x] & HIDDEN_BIT_UNIT)))
        {
            // A hidden occupant may be crossed but never landed on. If
            // interrupted, back up past any consecutive occupied tiles.
            if (*it != MOVE_CMD_HALT && it[1] != MOVE_CMD_HALT
                && (!(gBmMapHidden[y][x] & HIDDEN_BIT_TRAP)
                    || (UNIT_CATTRIBUTES(unit) & (CA_THIEF | CA_FLYER | CA_ASSASSIN))))
            {
                it++;
                continue;
            }
            safe[0] = MOVE_CMD_BUMP;
            safe[1] = MOVE_CMD_HALT;
            gActionData.xMove = safeX;
            gActionData.yMove = safeY;
            gActionData.unitActionType = UNIT_ACTION_TRAPPED;
            return;
        }
        safe = it + 1;
        safeX = x;
        safeY = y;

        if (!(UNIT_CATTRIBUTES(unit) & (CA_THIEF | CA_FLYER | CA_ASSASSIN)))
        {
            if (gBmMapHidden[y][x] & HIDDEN_BIT_TRAP)
            {
                *++it = MOVE_CMD_HALT;

                gActionData.unitActionType = UNIT_ACTION_TRAPPED;
                gActionData.xMove = x;
                gActionData.yMove = y;

                return;
            }
        }

        if (gBmMapHidden[y][x] & HIDDEN_BIT_UNIT)
        {
            *it++ = MOVE_CMD_BUMP;
            *it++ = MOVE_CMD_HALT;

            gActionData.unitActionType = UNIT_ACTION_TRAPPED;

            return;
        }

        if (*it == MOVE_CMD_HALT)
            break;

        it++;
    }
}

void MarkMovementMapEdges(void) {
    int ix, iy;

    for (iy = gBmMapSize.y - 1; iy >= 0; --iy)
    {
        for (ix = gBmMapSize.x - 1; ix >= 0; --ix)
        {
            if (gBmMapMovement[iy][ix] > MAP_MOVEMENT_MAX)
                continue;

            if (gMapMovementSigned[iy][ix] == gMovMapFillState.maxMovementValue)
                continue;

            if (gMapMovementSigned[iy][ix - 1] < 0 && (ix != 0))
                gBmMapMovement[iy][ix - 1] = gMovMapFillState.maxMovementValue;

            if (gMapMovementSigned[iy][ix + 1] < 0 && (ix != (gBmMapSize.x - 1)))
                gBmMapMovement[iy][ix + 1] = gMovMapFillState.maxMovementValue;

            if (gMapMovementSigned[iy - 1][ix] < 0 && (iy != 0))
                gBmMapMovement[iy - 1][ix] = gMovMapFillState.maxMovementValue;

            if (gMapMovementSigned[iy + 1][ix] < 0 && (iy != (gBmMapSize.y - 1)))
                gBmMapMovement[iy + 1][ix] = gMovMapFillState.maxMovementValue;
        }
    }

    gMovMapFillState.maxMovementValue++;
}

void MarkWorkingMapEdges(void)
{
    int ix, iy;

    for (iy = gBmMapSize.y - 1; iy >= 0; --iy)
    {
        for (ix = gBmMapSize.x - 1; ix >= 0; --ix)
        {
            if (gWorkingBmMap[iy][ix] > MAP_MOVEMENT_MAX)
                continue;

            if ((s8) gWorkingBmMap[iy][ix] == gMovMapFillState.maxMovementValue)
                continue;

            if ((s8) gWorkingBmMap[iy][ix - 1] < 0 && (ix != 0))
                gWorkingBmMap[iy][ix - 1] = gMovMapFillState.maxMovementValue;

            if ((s8) gWorkingBmMap[iy][ix + 1] < 0 && (ix != (gBmMapSize.x - 1)))
                gWorkingBmMap[iy][ix + 1] = gMovMapFillState.maxMovementValue;

            if ((s8) gWorkingBmMap[iy - 1][ix] < 0 && (iy != 0))
                gWorkingBmMap[iy - 1][ix] = gMovMapFillState.maxMovementValue;

            if ((s8) gWorkingBmMap[iy + 1][ix] < 0 && (iy != (gBmMapSize.y - 1)))
                gWorkingBmMap[iy + 1][ix] = gMovMapFillState.maxMovementValue;
        }
    }

    gMovMapFillState.maxMovementValue++;
}

void MapAddInRange(int x, int y, int range, int value)
{
    int ix, iy, iRange;

    // Handles rows [y, y+range]
    // For each row, decrement range
    for (iRange = range, iy = y; (iy <= y + range) && (iy < gBmMapSize.y); --iRange, ++iy)
    {
        int xMin, xMax, xRange;

        xMin = x - iRange;
        xRange = 2 * iRange + 1;

        if (xMin < 0)
        {
            xRange += xMin;
            xMin = 0;
        }

        xMax = xMin + xRange;

        if (xMax > gBmMapSize.x)
        {
            xMax -= (xMax - gBmMapSize.x);
            xMax = gBmMapSize.x;
        }

        for (ix = xMin; ix < xMax; ++ix)
        {
            gWorkingBmMap[iy][ix] += value;
        }
    }

    // Handle rows [y-range, y-1], starting from the bottom most row
    // For each row, decrement range
    for (iRange = (range - 1), iy = (y - 1); (iy >= y - range) && (iy >= 0); --iRange, --iy)
    {
        int xMin, xMax, xRange;

        xMin = x - iRange;
        xRange = 2 * iRange + 1;

        if (xMin < 0)
        {
            xRange += xMin;
            xMin = 0;
        }

        xMax = xMin + xRange;

        if (xMax > gBmMapSize.x)
        {
            xMax -= (xMax - gBmMapSize.x);
            xMax = gBmMapSize.x;
        }

        for (ix = xMin; ix < xMax; ++ix)
        {
            gWorkingBmMap[iy][ix] += value;
        }
    }
}

void MapSetInRange(int x, int y, int range, int value)
{
    int ix, iy, iRange;

    // Handles rows [y, y+range]
    // For each row, decrement range
    for (iRange = range, iy = y; (iy <= y + range) && (iy < gBmMapSize.y); --iRange, ++iy)
    {
        int xMin, xMax, xRange;

        xMin = x - iRange;
        xRange = 2 * iRange + 1;

        if (xMin < 0)
        {
            xRange += xMin;
            xMin = 0;
        }

        xMax = xMin + xRange;

        if (xMax > gBmMapSize.x)
        {
            xMax -= (xMax - gBmMapSize.x);
            xMax = gBmMapSize.x;
        }

        for (ix = xMin; ix < xMax; ++ix)
        {
            gWorkingBmMap[iy][ix] = value;
        }
    }

    // Handle rows [y-range, y-1], starting from the bottom most row
    // For each row, decrement range
    for (iRange = (range - 1), iy = (y - 1); (iy >= y - range) && (iy >= 0); --iRange, --iy)
    {
        int xMin, xMax, xRange;

        xMin = x - iRange;
        xRange = 2 * iRange + 1;

        if (xMin < 0)
        {
            xRange += xMin;
            xMin = 0;
        }

        xMax = xMin + xRange;

        if (xMax > gBmMapSize.x)
        {
            xMax -= (xMax - gBmMapSize.x);
            xMax = gBmMapSize.x;
        }

        for (ix = xMin; ix < xMax; ++ix)
        {
            gWorkingBmMap[iy][ix] = value;
        }
    }
}

inline void MapAddInBoundedRange(short x, short y, short minRange, short maxRange)
{
    MapAddInRange(x, y, maxRange,     +1);
    MapAddInRange(x, y, minRange - 1, -1);
}

void GenerateUnitCompleteAttackRange(struct Unit* unit)
{
    int ix, iy;

    #define FOR_EACH_IN_MOVEMENT_RANGE(block) \
        for (iy = gBmMapSize.y - 1; iy >= 0; --iy) \
        { \
            for (ix = gBmMapSize.x - 1; ix >= 0; --ix) \
            { \
                if (gBmMapMovement[iy][ix] > MAP_MOVEMENT_MAX) \
                    continue; \
                if (gBmMapUnit[iy][ix]) \
                    continue; \
                if (gBmMapOther[iy][ix]) \
                    continue; \
                block \
            } \
        }

    switch (GetUnitWeaponReachBits(unit, -1))
    {

    case REACH_RANGE1:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 1);
        })

        break;

    case REACH_RANGE1 | REACH_RANGE2:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 2);
        })

        break;

    case REACH_RANGE1 | REACH_RANGE2 | REACH_RANGE3:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 3);
        })

        break;

    case REACH_RANGE2:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 2, 2);
        })

        break;

    case REACH_RANGE2 | REACH_RANGE3:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 2, 3);
        })

        break;

    case REACH_RANGE3:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 3, 3);
        })

        break;

    case REACH_RANGE3 | REACH_TO10:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 3, 10);
        })

        break;

    case REACH_RANGE1 | REACH_RANGE3:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 1);
            MapAddInBoundedRange(ix, iy, 3, 3);
        })

        break;

    case REACH_RANGE1 | REACH_RANGE3 | REACH_TO10:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 1);
            MapAddInBoundedRange(ix, iy, 3, 10);
        })

        break;

    case REACH_RANGE1 | REACH_RANGE2 | REACH_RANGE3 | REACH_TO10:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 10);
        })

        break;

    case REACH_RANGE1 | REACH_TO10:
        FOR_EACH_IN_MOVEMENT_RANGE({
            MapAddInBoundedRange(ix, iy, 1, 4);
        })

        break;

    } // switch (GetUnitWeaponReachBits(unit, -1))

    if (UNIT_CATTRIBUTES(unit) & CA_BALLISTAE)
    {
        FOR_EACH_IN_MOVEMENT_RANGE({
            int item = GetBallistaItemAt(ix, iy);

            if (item)
            {
                MapAddInBoundedRange(ix, iy,
                    GetItemMinRange(item), GetItemMaxRange(item));
            }
        })
    }

    #undef FOR_EACH_IN_MOVEMENT_RANGE

    SetWorkingBmMap(gBmMapMovement);
}

void GenerateUnitStandingReachRange(struct Unit* unit, int reach)
{
    int x = unit->xPos;
    int y = unit->yPos;

    switch (reach)
    {

    case REACH_RANGE1:
        MapAddInBoundedRange(x, y, 1, 1);
        break;

    case REACH_RANGE1 | REACH_RANGE2:
        MapAddInBoundedRange(x, y, 1, 2);
        break;

    case REACH_RANGE1 | REACH_RANGE2 | REACH_RANGE3:
        MapAddInBoundedRange(x, y, 1, 3);
        break;

    case REACH_RANGE2:
        MapAddInBoundedRange(x, y, 2, 2);
        break;

    case REACH_RANGE2 | REACH_RANGE3:
        MapAddInBoundedRange(x, y, 2, 3);
        break;

    case REACH_RANGE3:
        MapAddInBoundedRange(x, y, 3, 3);
        break;

    case REACH_RANGE3 | REACH_TO10:
        MapAddInBoundedRange(x, y, 3, 10);
        break;

    case REACH_RANGE1 | REACH_RANGE3:
        MapAddInBoundedRange(x, y, 1, 1);
        MapAddInBoundedRange(x, y, 3, 3);
        break;

    case REACH_RANGE1 | REACH_RANGE3 | REACH_TO10:
        MapAddInBoundedRange(x, y, 1, 1);
        MapAddInBoundedRange(x, y, 3, 10);
        break;

    case REACH_RANGE1 | REACH_RANGE2 | REACH_RANGE3 | REACH_TO10:
        MapAddInBoundedRange(x, y, 1, 10);
        break;

    case REACH_RANGE1 | REACH_TO10:
        MapAddInBoundedRange(x, y, 1, 4);
        break;

    case REACH_MAGBY2:
        MapAddInBoundedRange(x, y, 1, GetUnitMagBy2Range(unit));
        break;

    } // switch (reach)
}

// Big Personality: mark the reach of every staff the unit can use from
// (x, y), one staff at a time, because the REACH_MAGBY2 summary bit loses
// the item identity needed to tell Heal from Physic. itemSlot < 0 scans the
// whole inventory; requireUsableTarget additionally runs the CanUnitUseItem
// target-list checks (alliance, HP, rescue, rank, silence) before a staff
// counts. Items outside the Big Personality set keep their vanilla range.
static s32 CollectStaffRangeIntervals(struct Unit* unit, int itemSlot, s8 requireUsableTarget, struct SkillStaffRangeInterval * intervals, s32 capacity)
{
    s32 intervalCount = 0;
    int i;

    for (i = 0; i < UNIT_ITEM_COUNT; i++)
    {
        int item;
        s32 minRange;
        s32 maxRange;
        s8 special;
        s32 bonus;

        if (itemSlot >= 0 && i != itemSlot)
            continue;

        item = unit->items[i];

        if (item == 0)
            break;

        if (GetItemType(item) != ITYPE_STAFF)
            continue;

        if (requireUsableTarget)
        {
            if (!CanUnitUseItem(unit, item))
                continue;
        }
        else if (!CanUnitUseStaff(unit, item))
        {
            continue;
        }

        special = SkillComputeStaffRangeInterval(
            (u8)GetItemEncodedRange(item), 0, GetUnitMagBy2Range(unit),
            &minRange, &maxRange);

        if (special)
            continue;

        bonus = SkillStaffRangeBonus(unit, (u16)item);

        SkillComputeStaffRangeInterval(
            (u8)GetItemEncodedRange(item), bonus, GetUnitMagBy2Range(unit),
            &minRange, &maxRange);

        if (SkillCanSelfHeal(unit, item))
            minRange = 0;

        intervalCount = SkillStaffRangeAddInterval(
            intervals, intervalCount, capacity, minRange, maxRange);
    }

    return intervalCount;
}

void GenerateUnitStaffReachRange(struct Unit* unit, int x, int y, int itemSlot, s8 requireUsableTarget)
{
    struct SkillStaffRangeInterval intervals[UNIT_ITEM_COUNT];
    s32 intervalCount;
    int i;

    intervalCount = CollectStaffRangeIntervals(unit, itemSlot, requireUsableTarget, intervals, UNIT_ITEM_COUNT);

    if (requireUsableTarget)
        BmMapFill(gBmMapRange, 0);

    for (i = 0; i < intervalCount; i++)
    {
        MapAddInBoundedRange(x, y, intervals[i].minRange, intervals[i].maxRange);
    }
}

void GenerateUnitCompleteStaffRange(struct Unit* unit)
{
    int ix, iy;
    int intervalIndex;

    int reach = GetUnitStaffReachBits(unit);
    int magBy2Range = GetUnitMagBy2Range(unit);
    struct SkillStaffRangeInterval intervals[UNIT_ITEM_COUNT];
    s32 intervalCount = 0;

    if (SkillUnitHasBigPersonality(unit) || SkillUnitClassBonus(unit, SKILL_EFFECT_SELF_HEALING))
        intervalCount = CollectStaffRangeIntervals(unit, -1, 0, intervals, UNIT_ITEM_COUNT);

    #define FOR_EACH_IN_MOVEMENT_RANGE(block) \
        for (iy = gBmMapSize.y - 1; iy >= 0; --iy) \
        { \
            for (ix = gBmMapSize.x - 1; ix >= 0; --ix) \
            { \
                if (gBmMapMovement[iy][ix] > MAP_MOVEMENT_MAX) \
                    continue; \
                if (gBmMapUnit[iy][ix]) \
                    continue; \
                if (gBmMapOther[iy][ix]) \
                    continue; \
                block \
            } \
        }

    if (intervalCount > 0)
    {
        FOR_EACH_IN_MOVEMENT_RANGE({
            for (intervalIndex = 0; intervalIndex < intervalCount; intervalIndex++)
            {
                if (intervals[intervalIndex].minRange == 1)
                {
                    u8 center = gWorkingBmMap[iy][ix];

                    MapSetInRange(ix, iy, intervals[intervalIndex].maxRange, 1);
                    gWorkingBmMap[iy][ix] = center;
                }
                else
                {
                    MapAddInBoundedRange(ix, iy, intervals[intervalIndex].minRange, intervals[intervalIndex].maxRange);
                }
            }
        })
    }
    else
    {
        switch (reach)
        {

        case REACH_RANGE1:
            FOR_EACH_IN_MOVEMENT_RANGE({
                MapAddInBoundedRange(ix, iy, 1, 1);
            })

            break;

        case REACH_RANGE1 | REACH_RANGE2:
            FOR_EACH_IN_MOVEMENT_RANGE({
                MapAddInBoundedRange(ix, iy, 1, 2);
            })

            break;

        case REACH_MAGBY2:
            FOR_EACH_IN_MOVEMENT_RANGE({
                MapAddInBoundedRange(ix, iy, 1, magBy2Range);
            })

            break;

        default:
            break;

        } // switch (reach)
    }

    #undef FOR_EACH_IN_MOVEMENT_RANGE
}

void GenerateDangerZoneRange(s8 boolDisplayStaffRange)
{
    int i, enemyFaction;
    int hasMagicRank, prevHasMagicRank;
    u8 savedUnitId;

    prevHasMagicRank = -1;

    BmMapFill(gBmMapRange, 0);

    enemyFaction = GetNonActiveFaction();

    for (i = enemyFaction + 1; i < enemyFaction + 0x80; ++i)
    {
        struct Unit* unit = GetUnit(i);

        if (!UNIT_IS_VALID(unit))
            continue; // not a unit

        if (boolDisplayStaffRange && !UnitHasMagicRank(unit))
            continue; // no magic in magic range mode

        if (gPlaySt.chapterVisionRange && (gBmMapFog[unit->yPos][unit->xPos] == 0))
            continue; // in the fog

        if (unit->state & US_UNDER_A_ROOF)
            continue; // under a roof

        // Fill movement map for unit
        GenerateUnitMovementMapExt(unit, UNIT_MOV(unit));

        savedUnitId = gBmMapUnit[unit->yPos][unit->xPos];
        gBmMapUnit[unit->yPos][unit->xPos] = 0;

        hasMagicRank = UnitHasMagicRank(unit);

        if (prevHasMagicRank != hasMagicRank)
        {
            BmMapFill(gBmMapOther, 0);

            if (hasMagicRank)
                GenerateMagicSealMap(1);

            prevHasMagicRank = hasMagicRank;
        }

        SetWorkingBmMap(gBmMapRange);

        // Apply unit's range to range map

        if (boolDisplayStaffRange)
            GenerateUnitCompleteStaffRange(unit);
        else
            GenerateUnitCompleteAttackRange(unit);

        gBmMapUnit[unit->yPos][unit->xPos] = savedUnitId;
    }
}

void GenerateMagicSealMap(int value)
{
    int i;

    for (i = FACTION_RED + 1; i < FACTION_RED + 0x40; ++i)
    {
        struct Unit* unit = GetUnit(i);

        if (!UNIT_IS_VALID(unit))
            continue;

        if (UNIT_CATTRIBUTES(unit) & CA_MAGICSEAL)
            MapSetInRange(unit->xPos, unit->yPos, 10, value);
    }
}

inline s8* GetWorkingMoveCosts(void)
{
    return gWorkingTerrainMoveCosts;
}
