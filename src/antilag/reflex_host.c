/* reflex_host.c -- install the minimal standalone Anti-Lag GPU EOP hook. */
#include "reflex_runtime.h"
#include "exec_cave.h"
#include "proc_io.h"
#ifndef HOST_TEST
#include "reflex_runtime_blob.h"
#include <ps5/kernel.h>
#include <sys/types.h>
#include <string.h>

int reflex_runtime_install(uint32_t pid, uint64_t base) {
    struct reflex_rt_ctx ctx, existing;
    uint8_t blob[sizeof(REFLEX_RUNTIME_BLOB)];
    uint8_t verify_blob[sizeof(REFLEX_RUNTIME_BLOB)];
    uint64_t original_dcb = 0ull, current_dcb = 0ull, hook_va = 0ull, readback = 0ull;
    uint64_t fn_usleep = 0ull, expected_dcb = 0ull, cave_va = 0ull;
    uint32_t kern_h = 0u, agc_driver_h = 0u;
    uint32_t legacy_flags = 0u, legacy_flags_rb = 0u;
    size_t magic_off = (size_t)-1;
    int have_existing = 0;

    if (proc_read(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                  (uint8_t *)&current_dcb, 8u) || current_dcb == 0ull) {
        logmsg("WARN", "antilag: SubmitDcb GOT is not ready");
        return 0;
    }

    memset(&existing, 0, sizeof(existing));
    have_existing = !proc_read(pid, base + REFLEX_RT_CTX_RVA,
                               (uint8_t *)&existing, (uint32_t)sizeof(existing)) &&
                    existing.cave_va != 0ull &&
                    current_dcb == existing.cave_va + REFLEX_ENTRY_SUBMIT_DCB;

    if (have_existing && existing.magic == REFLEX_CTX_MAGIC) {
        logmsg("OK", "antilag: minimal hook already active at 0x%llx",
               (unsigned long long)existing.cave_va);
        return 1;
    }

    /* Upgrade the older ViceTuner hook in place. The legacy runtime gates
     * itself on pp_flags bit 24, so enable only that bit and preserve all
     * other shared control flags; do not rewrite executable code live. */
    if (have_existing && existing.magic == REFLEX_LEGACY_CTX_MAGIC) {
        if (proc_read(pid, base + ANTILAG_LEGACY_CTRL_PP_FLAGS_RVA,
                      (uint8_t *)&legacy_flags, sizeof(legacy_flags))) {
            logmsg("WARN", "antilag: legacy hook found but its enable flag is unreadable");
            return 0;
        }
        legacy_flags |= (1u << 24);
        if (proc_write(pid, base + ANTILAG_LEGACY_CTRL_PP_FLAGS_RVA,
                       (const uint8_t *)&legacy_flags, sizeof(legacy_flags)) ||
            proc_read(pid, base + ANTILAG_LEGACY_CTRL_PP_FLAGS_RVA,
                      (uint8_t *)&legacy_flags_rb, sizeof(legacy_flags_rb)) ||
            legacy_flags_rb != legacy_flags) {
            logmsg("WARN", "antilag: could not enable the pre-existing legacy hook");
            return 0;
        }
        logmsg("OK", "antilag: enabled pre-existing ViceTuner hook at 0x%llx",
               (unsigned long long)existing.cave_va);
        return 1;
    }

    if (have_existing) {
        logmsg("WARN", "antilag: SubmitDcb GOT points to an unknown existing hook");
        return 0;
    }
    original_dcb = current_dcb;
    if (original_dcb < 0x100000ull || (original_dcb >> 47) != 0ull ||
        (original_dcb & 3ull) != 0ull) {
        logmsg("WARN", "antilag: SubmitDcb GOT value is not a valid user function pointer");
        return 0;
    }

    if (kernel_dynlib_handle((pid_t)pid, "libSceAgcDriver.sprx", &agc_driver_h) == 0 &&
        agc_driver_h != 0u) {
        expected_dcb = (uint64_t)kernel_dynlib_dlsym((pid_t)pid, agc_driver_h,
                                                     "sceAgcDriverSubmitDcb");
        if (expected_dcb && expected_dcb != original_dcb) {
            logmsg("WARN", "antilag: SubmitDcb GOT does not match the AgcDriver export");
            return 0;
        }
    }

    if (kernel_dynlib_handle((pid_t)pid, "libkernel.sprx", &kern_h) != 0 ||
        kern_h == 0u) {
        logmsg("WARN", "antilag: libkernel.sprx is not ready");
        return 0;
    }
    fn_usleep = (uint64_t)kernel_dynlib_dlsym((pid_t)pid, kern_h, "sceKernelUsleep");
    if (!fn_usleep || fn_usleep < 0x100000ull ||
        (fn_usleep >> 47) != 0ull || (fn_usleep & 3ull) != 0ull) {
        logmsg("WARN", "antilag: sceKernelUsleep was not resolved");
        return 0;
    }

    memcpy(blob, REFLEX_RUNTIME_BLOB, sizeof(blob));
    if (patch_antilag_blob_base(blob, sizeof(blob), base, &magic_off) <= 0 ||
        !find_private_exec_cave(pid, base, blob, sizeof(blob), magic_off, &cave_va)) {
        logmsg("WARN", "antilag: no clean game-private executable PRX tail for %u B runtime",
               (unsigned)sizeof(blob));
        return 0;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.magic = REFLEX_CTX_MAGIC;
    ctx.cave_va = cave_va;
    ctx.fn_submit_dcb = original_dcb;
    ctx.fn_usleep = fn_usleep;

    if (proc_write(pid, base + REFLEX_RT_CTX_RVA,
                   (const uint8_t *)&ctx, (uint32_t)sizeof(ctx)) ||
        proc_write(pid, cave_va, blob, (uint32_t)sizeof(blob)) ||
        proc_read(pid, cave_va, verify_blob, (uint32_t)sizeof(verify_blob)) ||
        memcmp(verify_blob, blob, sizeof(blob))) {
        logmsg("WARN", "antilag: runtime/context write verification failed");
        return 0;
    }

    if (proc_read(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                  (uint8_t *)&current_dcb, 8u) || current_dcb != original_dcb) {
        logmsg("WARN", "antilag: SubmitDcb GOT changed during install; leaving it untouched");
        return 0;
    }

    hook_va = cave_va + REFLEX_ENTRY_SUBMIT_DCB;
    if (proc_write(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                   (const uint8_t *)&hook_va, 8u) ||
        proc_read(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                  (uint8_t *)&readback, 8u) || readback != hook_va) {
        proc_write(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                   (const uint8_t *)&original_dcb, 8u);
        logmsg("WARN", "antilag: SubmitDcb GOT hook failed verification");
        return 0;
    }

    logmsg("OK", "antilag: GPU EOP queue limiter installed at 0x%llx",
           (unsigned long long)cave_va);
    return 1;
}
#else
int reflex_runtime_install(uint32_t pid, uint64_t base) {
    (void)pid;
    (void)base;
    return 0;
}
#endif
