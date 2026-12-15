/* reflex_runtime.h -- standalone PS5 GPU EOP queue limiter ABI. */
#pragma once
#include <stdint.h>
#include "../offsets.h"
#define REFLEX_ENTRY_SUBMIT_DCB 0x00u
#define REFLEX_CTX_MAGIC 0x414c4147u /* 'ALAG' minimal context. */
#define REFLEX_LEGACY_CTX_MAGIC 0x52454658u /* Previous ViceTuner 'REFX' context. */
#define REFLEX_RT_BASE_MAGIC 0x4756464742415345ULL /* 'GVFGBASE' */
#define REFLEX_RT_BASE_MAGIC_ASM "0x4756464742415345"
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
_Static_assert(REFLEX_RT_CTX_RVA >= LFC_RT_CTX_RVA + 0x100u,
               "Anti-Lag state must stay outside the first LFC status area");
_Static_assert(REFLEX_RT_CTX_RVA + sizeof(struct reflex_rt_ctx) <= LFC_RT_CTX_END_RVA,
               "Anti-Lag state must stay inside the reserved status page");
int reflex_runtime_install(uint32_t pid, uint64_t base);
