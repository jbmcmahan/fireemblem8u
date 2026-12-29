#ifndef FE8U_HOST_STUB_GLOBAL_H
#define FE8U_HOST_STUB_GLOBAL_H

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "gba/types.h"
#include "prelude.h"

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#endif
