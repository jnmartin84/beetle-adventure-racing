// param.c: a table of integer parameters, ids 1-22, set by (id, value) pairs ending with 0.
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

s32 gParams[22];

void uvParamSet(s32 id, ...) {
    va_list args;

    va_start(args, id);
    while (id != 0) {
        if (id >= 23) {
            break;
        }
        gParams[id - 1] = va_arg(args, s32);
        id = va_arg(args, s32);
    }
    va_end(args);
}

s32 uvParamGet(s32 id) {
    return gParams[id - 1];
}
