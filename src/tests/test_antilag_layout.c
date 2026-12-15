#include <stddef.h>
#include <stdio.h>
#include "antilag/reflex_runtime.h"
int main(void) {
    if (sizeof(struct reflex_rt_ctx) != 56u)
        return 1;
    if (offsetof(struct reflex_rt_ctx, last_eop_va) != 32u)
        return 2;
    if (REFLEX_RT_CTX_RVA != 0x0dc86f00u)
        return 3;
    if (REFLEX_RT_CTX_RVA + sizeof(struct reflex_rt_ctx) > LFC_RT_CTX_END_RVA)
        return 4;
    if (REFLEX_CTX_MAGIC == REFLEX_LEGACY_CTX_MAGIC)
        return 5;
    puts("Anti-Lag context layout OK");
    return 0;
}
