/* main.c -- minimal Anti-Lag-only PS5 payload for GTA VI PPSA38500. */
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "offsets.h"
#include "proc_io.h"
#include "ps5_sys.h"
#include "reflex_runtime.h"

#define TOOL_VERSION "1.0.0"
#define PROC_NAME "ViceTuner.elf"
#define LOCK_PORT 47961u
#define LOG_DIR "/data/vicetuner"
#define LOG_PATH LOG_DIR "/antilag-minimal.log"
#define POLL_USEC 500000u
#define RETRY_USEC 3000000u
#define TARGET_ID "PPSA38500"

static int pid_is_alive(uint32_t pid) {
    if (kill((pid_t)pid, 0) == 0)
        return 1;
    return errno == EPERM;
}
static int valid_function_pointer(uint64_t value) {
    return value >= 0x100000ull && (value >> 47) == 0ull && (value & 3ull) == 0ull;
}

int main(void) {
    int replaced = 0;
    int lock_rc;
    struct eboot_proc procs[MAX_EBOOTS];
    unsigned count = 0u;
    ps5_sys_init_clock();
    ps5_log_open(LOG_DIR, LOG_PATH);
    logmsg("INFO", "Anti-Lag Minimal %s starting (target %s)", TOOL_VERSION, TARGET_ID);
    lock_rc = lock_instance(PROC_NAME, (uint16_t)LOCK_PORT, &replaced);
    if (lock_rc != 0) {
        notify_raw("Anti-Lag Minimal: another instance is still running");
        ps5_sys_cleanup();
        return 1;
    }
    if (replaced)
        logmsg("INFO", "replaced previous ViceTuner/Anti-Lag payload instance");
    notify_raw("Anti-Lag Minimal loaded; waiting for GTA VI");

    for (;;) {
        unsigned i;
        int target_found = 0;
        if (list_eboot_procs(procs, &count) != 0) {
            logmsg("WARN", "could not enumerate game processes; retrying");
            usleep(POLL_USEC);
            continue;
        }
        for (i = 0u; i < count; i++) {
            uint64_t base = 0ull;
            uint64_t submit_dcb = 0ull;
            uint32_t pid = procs[i].pid;
            if (strcmp(procs[i].titleid, TARGET_ID) != 0 || !pid_is_alive(pid))
                continue;
            target_found = 1;
            if (eboot_base(pid, &base) != 0 || base == 0ull) {
                usleep(POLL_USEC);
                break;
            }
            /* Wait quietly for the game's import slot to become populated. */
            if (proc_read(pid, base + ANTILAG_AGC_SUBMIT_DCB_GOT_RVA,
                          (uint8_t *)&submit_dcb, 8u) != 0 ||
                !valid_function_pointer(submit_dcb)) {
                usleep(POLL_USEC);
                break;
            }
            logmsg("INFO", "GTA VI %s detected (pid %u, eboot 0x%llx)",
                   TARGET_ID, pid, (unsigned long long)base);
            if (reflex_runtime_install(pid, base)) {
                notify_raw("Anti-Lag installed for GTA VI");
                logmsg("OK", "Anti-Lag active; waiting for the game to exit");
                ps5_log_flush();
                while (pid_is_alive(pid))
                    usleep(POLL_USEC);
                logmsg("INFO", "GTA VI process %u exited; returning to wait mode", pid);
                break;
            }
            logmsg("WARN", "Anti-Lag install attempt failed; retrying while GTA VI is running");
            ps5_log_flush();
            usleep(RETRY_USEC);
            break;
        }
        if (!target_found)
            usleep(POLL_USEC);
    }
    return 0; /* Persistent wait loop is intentional. */
}
