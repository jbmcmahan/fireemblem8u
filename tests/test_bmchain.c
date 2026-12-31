#include "unity.h"
#include <string.h>

#include "global.h"
#include "bmbattle.h"
#include "bmchain.h"
#include "bmitem.h"
#include "bmunit.h"
#include "bmmap.h"
#include "bmphase.h"
#include "engine_mechanics/skill_phase_display.h"
#include "variables.h"
#include "constants/characters.h"
#include "constants/classes.h"
#include "constants/items.h"

/* Reuse the artificial world, but replace its default item/range policy. */
#define GetUnitEquippedWeapon FixtureEquipped
#define GetItemMaxRange FixtureMaxRange
#define GetItemEncodedRange FixtureRange
#define GetItemWeaponEffect FixtureEffect
#include "fixtures/skill_adapter.h"
#undef GetUnitEquippedWeapon
#undef GetItemMaxRange
#undef GetItemEncodedRange
#undef GetItemWeaponEffect

#define ITEM(i) (0x1800 | (i))
#define REAL (BATTLE_CONFIG_MAPCOMBAT | BATTLE_CONFIG_REAL)
#define SIM (BATTLE_CONFIG_MAPCOMBAT | BATTLE_CONFIG_SIMULATE)

static struct BattleUnit a, t;
static int rollCalls;
static int rollThreshold;

int GetItemType(int item)
{
    switch (GetItemIndex(item))
    {
    case ITEM_BOW_IRON:
        return ITYPE_BOW;
    case ITEM_LANCE_JAVELIN:
        return ITYPE_LANCE;
    case ITEM_ANIMA_FIRE:
        return ITYPE_ANIMA;
    case ITEM_STAFF_HEAL:
        return ITYPE_STAFF;
    default:
        return ITYPE_SWORD;
    }
}

int GetItemWeaponEffect(int item)
{
    if (GetItemIndex(item) == ITEM_DARK_ECLIPSE)
        return WPN_EFFECT_HPHALVE;
    if (GetItemIndex(item) == ITEM_MONSTER_STONE)
        return WPN_EFFECT_PETRIFY;
    return WPN_EFFECT_NONE;
}

int GetItemAttributes(int item)
{
    switch (GetItemIndex(item))
    {
    case ITEM_STAFF_HEAL:
        return IA_STAFF;
    case ITEM_ANIMA_FIRE:
    case ITEM_MONSTER_STONE:
        return IA_WEAPON | IA_MAGIC;
    case ITEM_DARK_ECLIPSE:
        return IA_WEAPON | IA_MAGIC | IA_UNCOUNTERABLE;
    case ITEM_SWORD_BRAVE:
        return IA_WEAPON | IA_BRAVE;
    case ITEM_NONE:
        return 0;
    default:
        return IA_WEAPON;
    }
}

int GetItemUses(int item)
{
    return item >> 8;
}

int GetItemEncodedRange(int item)
{
    switch (GetItemIndex(item))
    {
    case ITEM_BOW_IRON:
        return 0x22;
    case ITEM_LANCE_JAVELIN:
    case ITEM_ANIMA_FIRE:
        return 0x12;
    case ITEM_DARK_ECLIPSE:
        return 0x3A;
    case ITEM_MONSTER_STONE:
        return 0x13;
    default:
        return 0x11;
    }
}

int GetItemMinRange(int item)
{
    return GetItemEncodedRange(item) >> 4;
}

int GetItemMaxRange(int item)
{
    return GetItemEncodedRange(item) & 15;
}

s8 IsItemCoveringRange(int item, int distance)
{
    return GetItemMinRange(item) <= distance && distance <= GetItemMaxRange(item);
}

s8 CanUnitUseWeapon(struct Unit * unit, int item)
{
    if (unit == NULL || !(GetItemAttributes(item) & IA_WEAPON) || !GetItemUses(item))
        return FALSE;
    if (unit->statusIndex == UNIT_STATUS_SILENCED && (GetItemAttributes(item) & IA_MAGIC))
        return FALSE;
    return unit->ranks[GetItemType(item)] > 0;
}

s8 CanUnitUseWeaponNow(struct Unit * unit, int item)
{
    return CanUnitUseWeapon(unit, item);
}

int GetUnitEquippedWeaponSlot(struct Unit * unit)
{
    int i;

    for (i = 0; i < UNIT_ITEM_COUNT; i++)
        if (CanUnitUseWeaponNow(unit, unit->items[i]))
            return i;
    return -1;
}

static void equip(struct BattleUnit * bu, int weapon)
{
    bu->weapon = weapon;
    bu->weaponBefore = weapon;
    bu->canCounter = weapon != 0;
    bu->weaponAttributes = GetItemAttributes(weapon);
    bu->weaponType = GetItemType(weapon);
}

static void place(int slot, int character, int klass, int x, int y, int weapon)
{
    SetupUnit(slot, character, klass, x, y, 30, 39, 0);
    sUnits[slot].items[0] = weapon;
    memset(sUnits[slot].ranks, 181, sizeof(sUnits[slot].ranks));
}

static void setup(int red)
{
    int actor = red ? 130 : 2;
    int target = red ? 2 : 130;

    ResetWorld();
    memset(&a, 0, sizeof(a));
    memset(&t, 0, sizeof(t));
    gPlaySt.faction = red ? FACTION_RED : FACTION_BLUE;
    place(actor, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, ITEM(ITEM_SWORD_IRON));
    place(target, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, ITEM(ITEM_SWORD_IRON));
    place(red ? 131 : 1, CHARACTER_SETH, CLASS_PALADIN, 6, 5, ITEM(ITEM_SWORD_IRON));
    a.unit = sUnits[actor];
    t.unit = sUnits[target];
    equip(&a, a.unit.items[0]);
    equip(&t, t.unit.items[0]);
    a.hpInitial = t.hpInitial = 30;
    a.battleAttack = 12;
    a.battleSpeed = t.battleSpeed = 7;
    t.battleDefense = 7;
    gActiveUnit = &sUnits[actor];
    gActiveUnitId = actor;
}

static void crowd(void)
{
    place(6, CHARACTER_GILLIAM, CLASS_PALADIN, 6, 4, ITEM(ITEM_LANCE_JAVELIN));
    place(5, CHARACTER_FRANZ, CLASS_PALADIN, 7, 5, ITEM(ITEM_BOW_IRON));
    place(4, CHARACTER_VANESSA, CLASS_PALADIN, 5, 6, ITEM(ITEM_SWORD_IRON));
    place(3, CHARACTER_MOULDER, CLASS_PALADIN, 5, 4, ITEM(ITEM_SWORD_IRON));
}

static s8 roll80(int threshold)
{
    rollCalls++;
    rollThreshold = threshold;
    return rollCalls != 2;
}

static void assertEmptyPlan(const struct ChainAttackPlan * plan)
{
    struct ChainAttackPlan empty = {0};
    TEST_ASSERT_EQUAL_MEMORY(&empty, plan, sizeof(empty));
}

static void test_plan_is_ordered_bounded_and_read_only(void)
{
    struct ChainAttackPlan plan;
    struct BattleUnit actorBefore;
    struct BattleUnit targetBefore;
    struct Unit unitsBefore[ADAPTER_MAX_ID];
    u8 mapBefore[MAP_H][MAP_W];

    setup(0);
    crowd();
    memcpy(&actorBefore, &a, sizeof(a));
    memcpy(&targetBefore, &t, sizeof(t));
    memcpy(unitsBefore, sUnits, sizeof(sUnits));
    memcpy(mapBefore, sMapRows, sizeof(sMapRows));
    memset(&plan, 0xAB, sizeof(plan));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.count);
    TEST_ASSERT_EQUAL_UINT8(3, plan.damage);
    TEST_ASSERT_EQUAL_UINT8(1, plan.helpers[0]);
    TEST_ASSERT_EQUAL_UINT8(3, plan.helpers[1]);
    TEST_ASSERT_EQUAL_UINT8(4, plan.helpers[2]);
    TEST_ASSERT_EQUAL_UINT8(5, plan.helpers[3]);
    TEST_ASSERT_EQUAL_UINT8(0, plan.helpers[4]);
    TEST_ASSERT_EQUAL_MEMORY(&actorBefore, &a, sizeof(a));
    TEST_ASSERT_EQUAL_MEMORY(&targetBefore, &t, sizeof(t));
    TEST_ASSERT_EQUAL_MEMORY(unitsBefore, sUnits, sizeof(sUnits));
    TEST_ASSERT_EQUAL_MEMORY(mapBefore, sMapRows, sizeof(sMapRows));

    t.unit.maxHP = 40;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.damage);
    t.unit.maxHP = 9;
    t.unit.curHP = t.hpInitial = sUnits[130].curHP = 9;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.damage);
}

static void test_plan_rejects_invalid_modes_and_stale_combatants(void)
{
    static const u16 modes[] = {
        BATTLE_CONFIG_MAPCOMBAT, BATTLE_CONFIG_REAL, BATTLE_CONFIG_SIMULATE,
        REAL | SIM, REAL | BATTLE_CONFIG_BIT2, REAL | BATTLE_CONFIG_ARENA,
        REAL | BATTLE_CONFIG_BALLISTA,
    };
    struct ChainAttackPlan plan;
    unsigned i;

    setup(0);
    for (i = 0; i < ARRAY_COUNT(modes); i++)
    {
        memset(&plan, 0xAB, sizeof(plan));
        BuildChainAttackPlan(&plan, &a, &t, modes[i], 0);
        assertEmptyPlan(&plan);
    }
    BuildChainAttackPlan(&plan, &a, &t, REAL, 1);
    assertEmptyPlan(&plan);
    BuildChainAttackPlan(NULL, &a, &t, REAL, 0);
    memset(&plan, 0xAB, sizeof(plan));
    BuildChainAttackPlan(&plan, NULL, &t, REAL, 0);
    assertEmptyPlan(&plan);

    sUnits[2].index = 3;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    sUnitAllocated[130] = 0;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    a.unit.pClassData = &sClassData[1];
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    a.canCounter = 0;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    equip(&a, ITEM(ITEM_STAFF_HEAL));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
}

static void test_rejects_invalid_copies_and_contradictory_selection(void)
{
    struct ChainAttackPlan plan;

    setup(0);
    a.unit.state |= US_RESCUED;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    assertEmptyPlan(&plan);

    setup(0);
    t.unit.state |= US_IN_BALLISTA;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);

    setup(0);
    t.unit.state |= US_DEAD;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    assertEmptyPlan(&plan);

    setup(0);
    sUnits[2].xPos = -1;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    assertEmptyPlan(&plan);

    setup(0);
    sUnits[2].state |= US_HIDDEN;
    gActiveUnitId = 1;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    gActiveUnitId = 2;
    gActiveUnit = &sUnits[1];
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    assertEmptyPlan(&plan);
}

static void test_armed_counter_reserves_slots_even_at_attack_sentinel(void)
{
    struct ChainAttackPlan plan;

    setup(0);
    crowd();
    t.battleAttack = 0xFF;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.count);

    equip(&t, ITEM(ITEM_SWORD_BRAVE));
    t.battleSpeed += BATTLE_FOLLOWUP_SPEED_THRESHOLD;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.count);
}

static void test_selected_projected_actor_and_faction_slots(void)
{
    struct ChainAttackPlan plan;

    setup(0);
    sUnits[2].xPos = 3;
    sUnits[2].state |= US_HIDDEN;
    gBmMapUnit[5][4] = 0;
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.count);
    TEST_ASSERT_EQUAL_UINT8(1, plan.helpers[0]);

    setup(0);
    gActiveUnit = NULL;
    gActiveUnitId = 0;
    sUnits[2].state |= US_HIDDEN;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);

    setup(1);
    BuildChainAttackPlan(&plan, &a, &t, SIM, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.count);
    TEST_ASSERT_EQUAL_UINT8(131, plan.helpers[0]);

    setup(0);
    place(65, CHARACTER_MOULDER, CLASS_PALADIN, 7, 5, ITEM(ITEM_LANCE_JAVELIN));
    place(63, CHARACTER_VANESSA, CLASS_PALADIN, 5, 6, ITEM(ITEM_SWORD_IRON));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(2, plan.count);
    TEST_ASSERT_EQUAL_UINT8(1, plan.helpers[0]);
    TEST_ASSERT_EQUAL_UINT8(65, plan.helpers[1]);
}

static void test_helper_range_equipped_weapon_and_status_guards(void)
{
    struct ChainAttackPlan plan;
    struct Unit * helper = &sUnits[1];

    setup(0);
    helper->items[0] = ITEM(ITEM_BOW_IRON);
    helper->items[1] = ITEM(ITEM_SWORD_IRON);
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);

    setup(0);
    gBmMapUnit[5][6] = 0;
    place(1, CHARACTER_SETH, CLASS_PALADIN, 6, 6, ITEM(ITEM_BOW_IRON));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.count);

    setup(0);
    helper = &sUnits[1];
    helper->statusIndex = UNIT_STATUS_SLEEP;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    helper = &sUnits[1];
    helper->ranks[ITYPE_SWORD] = 0;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    helper = &sUnits[1];
    helper->items[0] = ITEM(ITEM_DARK_ECLIPSE);
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    setup(0);
    sClassData[1].number = CLASS_CAVALIER;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
}

static void test_capacity_reserves_counter_followup_and_brave(void)
{
    struct ChainAttackPlan plan;

    setup(0);
    crowd();
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.count);
    t.canCounter = 0;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(5, plan.count);
    t.canCounter = 1;
    t.weapon = 0;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(5, plan.count);

    setup(0);
    crowd();
    a.battleSpeed += 4;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(3, plan.count);
    equip(&a, ITEM(ITEM_SWORD_BRAVE));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(1, plan.count);
    equip(&t, ITEM(ITEM_SWORD_BRAVE));
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    assertEmptyPlan(&plan);
    t.battleSpeed = a.battleSpeed;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(2, plan.count);

    // A special target weapon still has an ordinary counter, but cannot
    // supply the faster-side follow-up reserved by BattleGetFollowUpOrder.
    setup(0);
    crowd();
    equip(&t, ITEM(ITEM_MONSTER_STONE));
    t.battleSpeed = a.battleSpeed + 4;
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.count);

    // The original follow-up check also looks at weaponBefore for HP-halving.
    setup(0);
    crowd();
    a.battleSpeed += 4;
    a.weaponBefore = ITEM(ITEM_DARK_ECLIPSE);
    BuildChainAttackPlan(&plan, &a, &t, REAL, 0);
    TEST_ASSERT_EQUAL_UINT8(4, plan.count);
}

static void test_resolver_emits_chain_records_and_stops_on_lethal(void)
{
    struct ChainAttackPlan plan = {3, 3, {1, 3, 4}};
    struct BattleHit hits[5];
    struct BattleHit before[5];
    struct BattleUnit actorBefore;
    int i;

    setup(0);
    t.unit.curHP = 5;
    memset(hits, 0xB9, sizeof(hits));
    memcpy(before, hits, sizeof(hits));
    memcpy(&actorBefore, &a, sizeof(a));
    rollCalls = 0;
    TEST_ASSERT_EQUAL_INT(3, ResolveChainAttacks(&plan, &a, &t, &hits[1], 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(3, rollCalls);
    TEST_ASSERT_EQUAL_INT(80, rollThreshold);
    TEST_ASSERT_EQUAL_INT(0, t.unit.curHP);
    TEST_ASSERT_TRUE(a.nonZeroDamage);
    for (i = 0; i < 3; i++)
    {
        TEST_ASSERT_EQUAL_HEX32(BATTLE_HIT_ATTR_CHAIN | (i == 1 ? BATTLE_HIT_ATTR_MISS : 0),
            hits[1 + i].attributes);
        TEST_ASSERT_EQUAL_UINT8(i == 0 ? BATTLE_HIT_INFO_BEGIN : 0,
            hits[1 + i].info & BATTLE_HIT_INFO_BEGIN);
        TEST_ASSERT_EQUAL_INT8(i == 1 ? 0 : (i == 2 ? 2 : 3), hits[1 + i].hpChange);
    }
    TEST_ASSERT_EQUAL_HEX32(BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET,
        hits[3].info & (BATTLE_HIT_INFO_FINISHES | BATTLE_HIT_INFO_KILLS_TARGET));
    TEST_ASSERT_EQUAL_MEMORY(&before[0], &hits[0], sizeof(hits[0]));
    actorBefore.nonZeroDamage = TRUE;
    TEST_ASSERT_EQUAL_MEMORY(&actorBefore, &a, sizeof(a));

    setup(0);
    t.unit.curHP = 30;
    rollCalls = 0;
    TEST_ASSERT_EQUAL_INT(3, ResolveChainAttacks(&plan, &a, &t, hits, 3, 1, NULL));
    TEST_ASSERT_EQUAL_INT(0, rollCalls);
    TEST_ASSERT_EQUAL_INT(21, t.unit.curHP);
}

static void test_resolver_guards_do_not_touch_outputs_or_rolls(void)
{
    struct ChainAttackPlan plan = {3, 3, {1, 3, 4}};
    struct BattleHit hits[4];
    struct BattleHit before[4];
    struct BattleUnit actorBefore;
    struct BattleUnit targetBefore;

    setup(0);
    memset(hits, 0xAC, sizeof(hits));
    memcpy(before, hits, sizeof(hits));
    memcpy(&actorBefore, &a, sizeof(a));
    memcpy(&targetBefore, &t, sizeof(t));
    rollCalls = 0;
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(NULL, &a, &t, hits, 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, NULL, &t, hits, 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, NULL, hits, 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, NULL, 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, hits, 2, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, hits, 3, 0, NULL));
    plan.count = 0;
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, hits, 3, 0, roll80));
    plan.count = 3;
    plan.damage = 0;
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, hits, 3, 0, roll80));
    plan.damage = 3;
    t.unit.curHP = 0;
    TEST_ASSERT_EQUAL_INT(0, ResolveChainAttacks(&plan, &a, &t, hits, 3, 0, roll80));
    TEST_ASSERT_EQUAL_INT(0, rollCalls);
    targetBefore.unit.curHP = 0;
    TEST_ASSERT_EQUAL_MEMORY(before, hits, sizeof(hits));
    TEST_ASSERT_EQUAL_MEMORY(&actorBefore, &a, sizeof(a));
    TEST_ASSERT_EQUAL_MEMORY(&targetBefore, &t, sizeof(t));
}

void setUp(void) {}
void tearDown(void) {}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_plan_is_ordered_bounded_and_read_only);
    RUN_TEST(test_plan_rejects_invalid_modes_and_stale_combatants);
    RUN_TEST(test_rejects_invalid_copies_and_contradictory_selection);
    RUN_TEST(test_armed_counter_reserves_slots_even_at_attack_sentinel);
    RUN_TEST(test_selected_projected_actor_and_faction_slots);
    RUN_TEST(test_helper_range_equipped_weapon_and_status_guards);
    RUN_TEST(test_capacity_reserves_counter_followup_and_brave);
    RUN_TEST(test_resolver_emits_chain_records_and_stops_on_lethal);
    RUN_TEST(test_resolver_guards_do_not_touch_outputs_or_rolls);
    return UNITY_END();
}
