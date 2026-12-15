/* reflex_runtime.c -- FrameGen-independent GPU EOP queue limiter.
 *
 * Hooks only sceAgcDriverSubmitDcb. It extracts the terminal RELEASE_MEM fence,
 * submits the current DCB, then waits briefly for the preceding DCB's EOP.
 * No generated frames, swapchain changes, compute shader, or extra GPU memory. */
#include "reflex_runtime.h"
#include "fg_runtime.h"

typedef int64_t (*fn_submit_dcb_t)(uint64_t, uint64_t, uint64_t,
                                   uint64_t, uint64_t, uint64_t);
typedef int32_t (*fn_usleep_t)(uint32_t);

struct reflex_rt_ctrl {
    uint32_t fg_paused;
    uint32_t atw_disabled;
    uint32_t fg_mode;
    uint32_t pp_flags;
};

__asm__(
    ".section .text.entry,\"ax\",@progbits\n"
    ".p2align 3\n"
    "reflex_entry_table:\n"
    "  jmp reflex_hook_submit_dcb\n"
    ".previous\n"
);

static __attribute__((noinline)) uintptr_t reflex_base(void) {
    uintptr_t base;
    __asm__("movabsq $" FG_RT_BASE_MAGIC_ASM ", %0" : "=r"(base));
    return base;
}

static __attribute__((noinline)) int valid_va(uint64_t va) {
    return (va >> 20) != 0ull && (va >> 47) == 0ull && (va & 3ull) == 0ull;
}

/* GTA VI's AGC submission packet may end directly in RELEASE_MEM or after
 * up to two INDIRECT_BUFFER packets. Capture only the supported EOP packet form. */
static __attribute__((noinline)) int extract_eop(uint64_t submit_info,
                                                 uint64_t *out_va,
                                                 uint32_t *out_val) {
    const volatile uint64_t *qw;
    uint64_t cur_va;
    uint32_t cur_dw;
    uint32_t hop;

    if (!valid_va(submit_info) || !out_va || !out_val)
        return 0;
    qw = (const volatile uint64_t *)(uintptr_t)submit_info;
    cur_va = qw[0];
    cur_dw = (uint32_t)(qw[1] & 0xffffffffull);
    if (!valid_va(cur_va) || cur_dw < 4u || cur_dw > 0x100000u)
        return 0;

#pragma clang loop unroll(disable)
    for (hop = 0u; hop < 2u && cur_dw >= 4u; hop++) {
        const volatile uint32_t *tail =
            (const volatile uint32_t *)(uintptr_t)(cur_va + (uint64_t)(cur_dw - 4u) * 4ull);
        if (tail[0] != 0xc0023f00u)
            break;
        {
            uint64_t ib_va = (uint64_t)tail[1] | ((uint64_t)tail[2] << 32);
            uint32_t ib_dw = tail[3] & 0xfffffu;
            if (!valid_va(ib_va) || ib_dw < 6u || ib_dw > 0x100000u)
                return 0;
            cur_va = ib_va;
            cur_dw = ib_dw;
        }
    }

    if (cur_dw < 6u)
        return 0;
    {
        const volatile uint32_t *dw = (const volatile uint32_t *)(uintptr_t)cur_va;
        uint32_t data_sel = (dw[2] >> 29) & 7u;
        uint64_t eop_va;
        uint32_t eop_val;
        if (dw[0] != 0xc0064900u || (data_sel != 1u && data_sel != 2u))
            return 0;
        eop_va = (uint64_t)dw[3] | ((uint64_t)dw[4] << 32);
        eop_val = dw[5];
        if (!valid_va(eop_va) || eop_val == 0u)
            return 0;
        *out_va = eop_va;
        *out_val = eop_val;
    }
    return 1;
}

static __attribute__((noinline)) int wait_previous_eop(struct reflex_rt_ctx *ctx,
                                                        uint64_t eop_va,
                                                        uint32_t eop_val) {
    volatile uint32_t *fence;
    fn_usleep_t do_usleep;
    uint32_t spins = 0u;
    if (!ctx || !valid_va(eop_va) || eop_val == 0u)
        return 0;
    do_usleep = (fn_usleep_t)(uintptr_t)ctx->fn_usleep;
    if (!do_usleep)
        return 0;
    fence = (volatile uint32_t *)(uintptr_t)eop_va;
    while ((int32_t)(*fence - eop_val) < 0 && spins < 120u) {
        do_usleep(100u);
        spins++;
    }
    return (int32_t)(*fence - eop_val) >= 0;
}

__attribute__((used, visibility("hidden")))
int64_t reflex_hook_submit_dcb(uint64_t a0, uint64_t a1, uint64_t a2,
                               uint64_t a3, uint64_t a4, uint64_t a5) {
    uintptr_t base = reflex_base();
    struct reflex_rt_ctx *ctx = (struct reflex_rt_ctx *)(base + (uint64_t)REFLEX_RT_CTX_RVA);
    const volatile struct reflex_rt_ctrl *ctrl =
        (const volatile struct reflex_rt_ctrl *)(base + (uint64_t)FG_RT_CTRL_RVA);
    fn_submit_dcb_t original;
    uint64_t new_eop_va = 0ull, wait_eop_va = 0ull;
    uint32_t new_eop_val = 0u, wait_eop_val = 0u;
    int locked = 0, have_new_eop = 0;
    int64_t rc;

    if (ctx->magic != REFLEX_CTX_MAGIC || !ctx->fn_submit_dcb)
        return -1;
    original = (fn_submit_dcb_t)(uintptr_t)ctx->fn_submit_dcb;

    /* bit 24 is updated by the Web UI; OFF is a direct pass-through hook. */
    if ((__atomic_load_n(&ctrl->pp_flags, __ATOMIC_RELAXED) & (1u << 24)) != 0u) {
        if (!__atomic_exchange_n(&ctx->busy, 1u, __ATOMIC_ACQUIRE)) {
            locked = 1;
            have_new_eop = extract_eop(a0, &new_eop_va, &new_eop_val);
        }
    }

    rc = original(a0, a1, a2, a3, a4, a5);

    if (locked) {
        if (rc == 0 && have_new_eop && new_eop_val != ctx->last_eop_val) {
            /* Preserve the previous VA as well as its value: labels need not share one address. */
            wait_eop_va = ctx->last_eop_va;
            wait_eop_val = ctx->last_eop_val;
            ctx->last_eop_va = new_eop_va;
            ctx->last_eop_val = new_eop_val;
            __atomic_fetch_add(&ctx->submits, 1u, __ATOMIC_RELAXED);
            if (wait_eop_va && wait_eop_val) {
                if (wait_previous_eop(ctx, wait_eop_va, wait_eop_val))
                    __atomic_fetch_add(&ctx->waits, 1u, __ATOMIC_RELAXED);
                else
                    __atomic_fetch_add(&ctx->timeouts, 1u, __ATOMIC_RELAXED);
            }
        }
        __atomic_store_n(&ctx->busy, 0u, __ATOMIC_RELEASE);
    }
    return rc;
}
