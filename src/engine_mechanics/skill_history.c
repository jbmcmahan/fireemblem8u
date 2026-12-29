#include "engine_mechanics/skill_history.h"

#define SKILL_HISTORY_TAG 0x31524843u

static u8 sLastOpponent[0x100];

static s8 IsPairValid(u8 a, u8 b)
{
    return a != 0 && a != 0xFF && b != 0 && b != 0xFF && a != b;
}

s8 SkillHistoryMatches(u8 unitId, u8 opponentId)
{
    return IsPairValid(unitId, opponentId) && sLastOpponent[unitId] == opponentId;
}

void SkillHistoryRecord(u8 a, u8 b)
{
    if (!IsPairValid(a, b))
        return;

    sLastOpponent[a] = b;
    sLastOpponent[b] = a;
}

void SkillHistoryReset(void)
{
    unsigned i;

    for (i = 0; i < sizeof(sLastOpponent); i++)
        sLastOpponent[i] = 0;
}

void SkillHistoryForget(u8 unitId)
{
    unsigned i;

    if (unitId == 0 || unitId == 0xFF)
        return;

    sLastOpponent[unitId] = 0;
    for (i = 1; i < sizeof(sLastOpponent); i++)
    {
        if (sLastOpponent[i] == unitId)
            sLastOpponent[i] = 0;
    }
}

void SkillHistoryMove(u8 oldId, u8 newId)
{
    unsigned i;

    if (!IsPairValid(oldId, newId))
        return;

    SkillHistoryForget(newId);
    sLastOpponent[newId] = sLastOpponent[oldId];
    sLastOpponent[oldId] = 0;
    for (i = 1; i < sizeof(sLastOpponent); i++)
    {
        if (sLastOpponent[i] == oldId)
            sLastOpponent[i] = newId;
    }
}

static int PackEntry(struct SkillHistorySuspend * save, int count, u8 holder, SkillHistoryFilter filter)
{
    u8 opponent = sLastOpponent[holder];

    if (!IsPairValid(holder, opponent) || !filter(holder, opponent))
        return count;

    save->holders[count] = holder;
    save->opponents[count] = opponent;
    return count + 1;
}

void SkillHistoryPack(struct SkillHistorySuspend * save, u32 time, u8 actor, u8 target, SkillHistoryFilter filter)
{
    int i;
    int count;

    save->tag = 0;
    save->time = 0;
    for (i = 0; i < SKILL_HISTORY_SUSPEND_COUNT; i++)
    {
        save->holders[i] = 0;
        save->opponents[i] = 0;
    }

    count = PackEntry(save, 0, actor, filter);
    if (target != actor)
        count = PackEntry(save, count, target, filter);

    for (i = 1; i < 0xFF && count < SKILL_HISTORY_SUSPEND_COUNT; i++)
    {
        if (i != actor && i != target)
            count = PackEntry(save, count, i, filter);
    }

    if (count != 0)
    {
        save->tag = SKILL_HISTORY_TAG;
        save->time = time;
    }
}

void SkillHistoryUnpack(const struct SkillHistorySuspend * save, u32 time, SkillHistoryFilter filter)
{
    int i;

    SkillHistoryReset();
    if (save->tag != SKILL_HISTORY_TAG || save->time != time)
        return;

    for (i = 0; i < SKILL_HISTORY_SUSPEND_COUNT; i++)
    {
        u8 holder = save->holders[i];
        u8 opponent = save->opponents[i];

        if (IsPairValid(holder, opponent) && filter(holder, opponent))
            sLastOpponent[holder] = opponent;
    }
}
