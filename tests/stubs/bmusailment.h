#ifndef FE8U_HOST_STUB_BMUSAILMENT_H
#define FE8U_HOST_STUB_BMUSAILMENT_H

#include "global.h"
#include "proc.h"

struct SkillPhaseDisplayQueue;

void SkillPhaseHealDisplay_Fill(ProcPtr proc, const struct SkillPhaseDisplayQueue * queue);

extern struct ProcCmd gProcScr_SkillPhaseHealDisplay[];

#endif
