/* reflex_runtime.h -- standalone PS5 GPU EOP queue limiter ABI. */
#pragma once
#include <stdint.h>
#include "offsets.h"

#define REFLEX_ENTRY_SUBMIT_DCB 0x00u
#define REFLEX_CTX_MAGIC        0x52454658u /* 'REFX' */

struct reflex_rt_ctx {
    uint32_t magic;
    uint32_t busy;
    uint64_t cave_va;
    uint64_t fn_submit_dcb;
    uint64_t fn_usleep;
    uint64_t last_eop_va;
    uint32_t last_eop_val;
    uint32_t submits;
    uint32_t waits;
    uint32_t timeouts;
};
_Static_assert(sizeof(struct reflex_rt_ctx) == 56u, "reflex_rt_ctx ABI size");
_Static_assert(REFLEX_RT_CTX_RVA >= FG_RT_CTX_RVA + 0x40u,
               "Reflex state must not overlap the Pause/120 exec counter");
_Static_assert(REFLEX_RT_CTX_RVA + sizeof(struct reflex_rt_ctx) <= FG_RT_CTX_RVA + 0x100u,
               "Reflex state must stay inside the unused FG context tail");
