#ifndef FE8U_HOST_STUB_PROC_H
#define FE8U_HOST_STUB_PROC_H

#include "global.h"

typedef void * ProcPtr;

struct ProcCmd
{
    s32 cmd;
};

ProcPtr Proc_StartBlocking(const struct ProcCmd * script, ProcPtr parent);

#endif
