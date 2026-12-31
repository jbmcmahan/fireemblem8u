#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sActor;
static struct BattleUnit sTarget;
static struct SkillGrant sSavedGrant;

static void makeFighter(struct BattleUnit * bu, int id)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[id];
    bu->hpInitial = bu->unit.curHP;
    bu->weapon = bu->weaponBefore = 0x100 | ITEM_SWORD_IRON;
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = TRUE;
    bu->battleAttack = 12;
    bu->battleHitRate = 117;
    bu->battleAvoidRate = 21;
    bu->battleCritRate = 14;
    bu->battleEffectiveHitRate = 77;
    bu->battleEffectiveCritRate = 9;
}

void setUp(void)
{
    ResetWorld();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    makeFighter(&sActor, 2);
    makeFighter(&sTarget, 130);
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void test_not_quite_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(25, SKILL_NOT_QUITE);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(SKILL_NOT_QUITE, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_INITIATOR_HIT_PENALTY, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(10, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_NOT_QUITE, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
}

static void assertTargetHit(int hit)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit units[ADAPTER_MAX_ID];
    u8 map[MAP_H][MAP_W];

    memcpy(&actor, &sActor, sizeof(actor));
    memcpy(&target, &sTarget, sizeof(target));
    memcpy(units, sUnits, sizeof(units));
    memcpy(map, sMapRows, sizeof(map));
    ApplySkillNotQuite(&actor, &target);

    TEST_ASSERT_EQUAL_INT(hit, target.battleHitRate);
    target.battleHitRate = sTarget.battleHitRate;
    TEST_ASSERT_EQUAL_MEMORY(&sActor, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(&sTarget, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(units, sUnits, sizeof(units));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_only_initiator_reduces_foe_raw_hit(void)
{
    assertTargetHit(107);
    sCharacterData[2].number = CHARACTER_SETH;
    assertTargetHit(117);
    sCharacterData[130].number = CHARACTER_EIRIKA;
    assertTargetHit(117);
}

static void test_target_must_have_a_prepared_counter(void)
{
    sTarget.canCounter = FALSE;
    assertTargetHit(117);
    sTarget.canCounter = TRUE;
    sTarget.weapon = 0;
    assertTargetHit(117);
    sTarget.weapon = 0x100 | ITEM_STAFF_HEAL;
    sTarget.weaponAttributes = IA_STAFF;
    assertTargetHit(117);
}

static void test_selected_and_projected_actor(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sActor.unit.xPos = 5;
    sActor.unit.yPos = 4;
    assertTargetHit(107);

    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sActor, 2);
    assertTargetHit(107);
}

static void test_only_live_opposing_combatants(void)
{
    ApplySkillNotQuite(NULL, &sTarget);
    ApplySkillNotQuite(&sActor, NULL);
    TEST_ASSERT_EQUAL_INT(117, sTarget.battleHitRate);
    sMapRows[5][5] = 0;
    assertTargetHit(117);
    sMapRows[5][5] = 130;
    sUnits[2].curHP = 0;
    assertTargetHit(117);
    sUnits[2].curHP = 16;
    sTarget.unit.state = US_RESCUED;
    assertTargetHit(117);
    makeFighter(&sTarget, 2);
    assertTargetHit(117);
    SetupUnit(65, CHARACTER_SETH, CLASS_PALADIN, 5, 5, 20, 20, 0);
    makeFighter(&sTarget, 65);
    assertTargetHit(117);
}

static void test_invalid_context_and_catalog_do_nothing(void)
{
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    assertTargetHit(117);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    assertTargetHit(117);
    gBmSt.gameStateBits = 0;
    sSkillGrants[0].source = 254;
    assertTargetHit(117);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_not_quite_catalog);
    RUN_TEST(test_only_initiator_reduces_foe_raw_hit);
    RUN_TEST(test_target_must_have_a_prepared_counter);
    RUN_TEST(test_selected_and_projected_actor);
    RUN_TEST(test_only_live_opposing_combatants);
    RUN_TEST(test_invalid_context_and_catalog_do_nothing);
    return UNITY_END();
}
