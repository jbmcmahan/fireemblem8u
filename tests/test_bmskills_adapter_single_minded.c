#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit sHolder;
static struct BattleUnit sFirst;
static struct BattleUnit sSecond;
static struct SkillGrant sSavedGrant;

static void makeFighter(struct BattleUnit * bu, int id)
{
    memset(bu, 0, sizeof(*bu));
    bu->unit = sUnits[id];
    bu->hpInitial = bu->unit.curHP;
    bu->weapon = bu->weaponBefore = ITEM_SWORD_IRON | (25 << 8);
    bu->weaponAttributes = IA_WEAPON;
    bu->canCounter = TRUE;
    bu->battleHitRate = 97;
    bu->battleAvoidRate = 16;
    bu->battleCritRate = 13;
    bu->battleEffectiveHitRate = 81;
}

void setUp(void)
{
    ResetWorld();
    SkillHistoryReset();
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(130, CHARACTER_ONEILL, CLASS_BRIGAND, 5, 5, 20, 20, 0);
    SetupUnit(131, CHARACTER_ONEILL, CLASS_BRIGAND, 4, 6, 20, 20, 0);
    makeFighter(&sHolder, 2);
    makeFighter(&sFirst, 130);
    makeFighter(&sSecond, 131);
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillGrants[0] = sSavedGrant;
}

static void checkFight(const struct BattleUnit * a, const struct BattleUnit * b,
    s8 real, int actorHit, int targetHit)
{
    struct BattleUnit actor;
    struct BattleUnit target;
    struct Unit roster[ADAPTER_MAX_ID];

    memcpy(&actor, a, sizeof(actor));
    memcpy(&target, b, sizeof(target));
    memcpy(roster, sUnits, sizeof(roster));
    ApplySkillOpponentEffects(&actor, &target, real);
    TEST_ASSERT_EQUAL_INT(actorHit, actor.battleHitRate);
    TEST_ASSERT_EQUAL_INT(targetHit, target.battleHitRate);
    actor.battleHitRate = a->battleHitRate;
    target.battleHitRate = b->battleHitRate;
    TEST_ASSERT_EQUAL_MEMORY(a, &actor, sizeof(actor));
    TEST_ASSERT_EQUAL_MEMORY(b, &target, sizeof(target));
    TEST_ASSERT_EQUAL_MEMORY(roster, sUnits, sizeof(roster));
}

static void test_single_minded_catalog(void)
{
    TEST_ASSERT_EQUAL_INT(31, SKILL_SINGLE_MINDED);
    TEST_ASSERT_TRUE(SkillPairCatalogValid());
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_SINGLE_MINDED, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_RECENT_OPPONENT_HIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(20, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_TRUE(SkillUnitUsesOpponentHistory(&sHolder.unit));
    TEST_ASSERT_FALSE(SkillUnitUsesOpponentHistory(&sFirst.unit));
}

static void test_real_combat_records_after_both_predictions(void)
{
    checkFight(&sFirst, &sHolder, FALSE, 97, 97);
    checkFight(&sHolder, &sFirst, FALSE, 97, 97);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 130));
    checkFight(&sFirst, &sHolder, TRUE, 97, 97);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 130));
    TEST_ASSERT_TRUE(SkillHistoryMatches(130, 2));
    checkFight(&sHolder, &sFirst, FALSE, 117, 97);
    checkFight(&sFirst, &sHolder, FALSE, 97, 117);
    checkFight(&sHolder, &sFirst, TRUE, 117, 97);
}

static void test_identical_character_in_another_slot_is_a_different_foe(void)
{
    checkFight(&sHolder, &sFirst, TRUE, 97, 97);
    checkFight(&sHolder, &sSecond, FALSE, 97, 97);
    checkFight(&sHolder, &sFirst, FALSE, 117, 97);
    checkFight(&sHolder, &sSecond, TRUE, 97, 97);
    checkFight(&sFirst, &sHolder, FALSE, 97, 97);
    checkFight(&sSecond, &sHolder, TRUE, 97, 117);
}

static void test_holders_each_read_their_own_history(void)
{
    sCharacterData[130].number = CHARACTER_EIRIKA;
    SkillHistoryRecord(2, 130);
    SkillHistoryRecord(130, 1);
    checkFight(&sHolder, &sFirst, TRUE, 117, 97);
    checkFight(&sFirst, &sHolder, FALSE, 117, 117);
    SkillHistoryForget(130);
    checkFight(&sFirst, &sHolder, FALSE, 97, 97);
}

static s8 filter(u8 holder, u8 opponent)
{
    return opponent == 130 && SkillUnitUsesOpponentHistory(GetUnit(holder));
}

static void test_history_uses_existing_suspend_format(void)
{
    struct SkillHistorySuspend save;

    checkFight(&sFirst, &sHolder, TRUE, 97, 97);
    SkillHistoryPack(&save, 42, 130, 2, filter);
    SkillHistoryReset();
    checkFight(&sHolder, &sFirst, FALSE, 97, 97);
    SkillHistoryUnpack(&save, 42, filter);
    checkFight(&sHolder, &sFirst, FALSE, 117, 97);
    SkillHistoryUnpack(&save, 43, filter);
    checkFight(&sHolder, &sFirst, FALSE, 97, 97);
}

static void test_selected_and_projected_attackers(void)
{
    SkillHistoryRecord(2, 130);
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sHolder.unit.xPos = 5;
    sHolder.unit.yPos = 4;
    checkFight(&sHolder, &sFirst, FALSE, 117, 97);
    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    makeFighter(&sHolder, 2);
    checkFight(&sHolder, &sFirst, TRUE, 117, 97);
}

static void test_bad_context_never_applies_or_replaces_history(void)
{
    SkillHistoryRecord(2, 130);
    ApplySkillOpponentEffects(NULL, &sFirst, TRUE);
    ApplySkillOpponentEffects(&sHolder, NULL, TRUE);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    checkFight(&sHolder, &sFirst, TRUE, 97, 97);
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    checkFight(&sHolder, &sSecond, TRUE, 97, 97);
    gBmSt.gameStateBits = 0;
    sMapRows[6][4] = 0;
    checkFight(&sHolder, &sSecond, TRUE, 97, 97);
    sMapRows[6][4] = 131;
    sHolder.unit.state = US_RESCUED;
    checkFight(&sHolder, &sSecond, TRUE, 97, 97);
    sHolder.unit.state = 0;
    sSkillGrants[0].ownerId = 0;
    checkFight(&sHolder, &sSecond, TRUE, 97, 97);
    TEST_ASSERT_TRUE(SkillHistoryMatches(2, 130));
    TEST_ASSERT_FALSE(SkillHistoryMatches(131, 2));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_single_minded_catalog);
    RUN_TEST(test_real_combat_records_after_both_predictions);
    RUN_TEST(test_identical_character_in_another_slot_is_a_different_foe);
    RUN_TEST(test_holders_each_read_their_own_history);
    RUN_TEST(test_history_uses_existing_suspend_format);
    RUN_TEST(test_selected_and_projected_attackers);
    RUN_TEST(test_bad_context_never_applies_or_replaces_history);
    return UNITY_END();
}
