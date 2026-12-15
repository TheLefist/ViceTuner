/* exec_cave.c -- find an unused executable tail in a game-private app0 PRX.
 * The scan ignores shared system libraries and does not fall back to eboot.bin. */
#include "exec_cave.h"
#include "proc_io.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/types.h>
#include <ps5/kernel.h>

int patch_antilag_blob_base(uint8_t *blob, size_t len, uint64_t eboot_base,
                            size_t *out_magic_off) {
    uint64_t magic = 0x4756464742415345ULL; /* 'GVFGBASE' */
    uint8_t pat[8], rep[8];
    size_t i;
    int patched = 0;
    if (!blob)
        return 0;
    if (out_magic_off)
        *out_magic_off = (size_t)-1;
    memcpy(pat, &magic, sizeof(pat));
    memcpy(rep, &eboot_base, sizeof(rep));
    for (i = 0; i + sizeof(pat) <= len; i++) {
        if (!memcmp(blob + i, pat, sizeof(pat))) {
            if (out_magic_off && *out_magic_off == (size_t)-1)
                *out_magic_off = i;
            memcpy(blob + i, rep, sizeof(rep));
            patched++;
            i += sizeof(pat) - 1u;
        }
    }
    return patched;
}
static int is_clean_padding(const uint8_t *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        uint8_t b = buf[i];
        if (b != 0x00 && b != 0x90 && b != 0xcc)
            return 0;
    }
    return 1;
}
static int matches_our_blob(const uint8_t *cur, const uint8_t *patched_blob,
                            size_t len, size_t magic_off) {
    size_t i;
    for (i = 0; i < len; i++) {
        if (magic_off != (size_t)-1 && i >= magic_off && i < magic_off + 8u)
            continue;
        if (cur[i] != patched_blob[i])
            return 0;
    }
    return 1;
}
static int ends_with_prx_only(const char *path) {
    size_t n = strlen(path);
    if (n < 5u || memcmp(path + n - 4u, ".prx", 4u) != 0)
        return 0;
    return path[n - 5u] != 's';
}
int find_private_exec_cave(uint32_t pid, uint64_t base,
                           const uint8_t *patched_blob, size_t blob_sz,
                           size_t magic_off, uint64_t *out_va) {
    static const char *const PRIVATE_PRXS[] = {
        "libc.prx", "libSceFios2.prx", "libSceAgc.prx",
        "libSceAgcCore.prx", "libSceAgcDriver.prx", "libSceAudio3d.prx",
        "libSceNpToolkit2.prx", "libSceJobManager.prx", "libSceFiber.prx",
        "libSceUlt.prx", "libSceRazorCpu.prx", "libScePosixForWebkit.prx",
    };
    enum { N_PRXS = sizeof(PRIVATE_PRXS) / sizeof(PRIVATE_PRXS[0]) };
    uint64_t prx_bases[N_PRXS];
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, (int)pid };
    size_t vm_sz = 0, i;
    uint8_t *vm_buf = NULL, *ptr;
    uint8_t scan_buf[0x4000];
    uint64_t best_va = 0;
    size_t best_tail = 0;
    int best_clean = 0;
    char best_label[64];

    if (!out_va || blob_sz == 0u || blob_sz > sizeof(scan_buf))
        return 0;
    memset(prx_bases, 0, sizeof(prx_bases));
    memset(best_label, 0, sizeof(best_label));
    for (i = 0; i < N_PRXS; i++) {
        uint32_t h = 0;
        if (kernel_dynlib_handle((pid_t)pid, PRIVATE_PRXS[i], &h) == 0 && h != 0u) {
            intptr_t mb = kernel_dynlib_mapbase_addr((pid_t)pid, h);
            if (mb > 0)
                prx_bases[i] = (uint64_t)mb;
        }
    }
    if (sysctl(mib, 4, NULL, &vm_sz, NULL, 0) != 0 || vm_sz == 0u)
        return 0;
    vm_sz += vm_sz / 4u + 4096u;
    vm_buf = (uint8_t *)malloc(vm_sz);
    if (!vm_buf)
        return 0;
    if (sysctl(mib, 4, vm_buf, &vm_sz, NULL, 0) != 0) {
        free(vm_buf);
        return 0;
    }
    for (ptr = vm_buf;
         ptr + offsetof(struct kinfo_vmentry, kve_path) <= vm_buf + vm_sz;) {
        struct kinfo_vmentry *kv = (struct kinfo_vmentry *)ptr;
        char pbuf[256];
        const char *label = NULL;
        size_t path_off = offsetof(struct kinfo_vmentry, kve_path);
        uint64_t start, end, seg_sz;
        size_t scan_sz, clean_tail, k;
        if (kv->kve_structsize <= 0 ||
            ptr + (size_t)kv->kve_structsize > vm_buf + vm_sz)
            break;
        ptr += (size_t)kv->kve_structsize;
        if (!(kv->kve_protection & KVME_PROT_EXEC) ||
            kv->kve_end <= kv->kve_start)
            continue;
        start = kv->kve_start;
        end = kv->kve_end;
        seg_sz = end - start;
        if (base >= start && base < end)
            continue;
        pbuf[0] = '\0';
        if ((size_t)kv->kve_structsize > path_off) {
            size_t avail = (size_t)kv->kve_structsize - path_off;
            if (avail >= sizeof(pbuf))
                avail = sizeof(pbuf) - 1u;
            memcpy(pbuf, kv->kve_path, avail);
            pbuf[avail] = '\0';
        }
        /* Never touch shared system libraries. */
        if (strstr(pbuf, "/system/") || strstr(pbuf, "/system_ex/") ||
            strstr(pbuf, "/system_tmp/") || strstr(pbuf, ".sprx"))
            continue;
        for (i = 0; i < N_PRXS; i++) {
            if (prx_bases[i] && start == prx_bases[i]) {
                label = PRIVATE_PRXS[i];
                break;
            }
        }
        if (!label && strstr(pbuf, "/app0/") && ends_with_prx_only(pbuf)) {
            const char *slash = strrchr(pbuf, '/');
            label = slash ? (slash + 1) : pbuf;
        }
        if (!label)
            continue;
        scan_sz = (seg_sz > sizeof(scan_buf)) ? sizeof(scan_buf) : (size_t)seg_sz;
        if (proc_read(pid, end - scan_sz, scan_buf, (uint32_t)scan_sz))
            continue;
        k = scan_sz;
        while (k > 0u) {
            uint8_t b = scan_buf[k - 1u];
            if (b != 0x00 && b != 0x90 && b != 0xcc)
                break;
            k--;
        }
        clean_tail = scan_sz - k;
        logmsg("INFO", "exec_cave: %s executable tail=%u B",
               label, (unsigned)clean_tail);
        if (blob_sz > scan_sz)
            continue;
        {
            size_t cand_off = (scan_sz - blob_sz) & ~(size_t)0x0fu;
            uint64_t cand_va = (end - scan_sz) + cand_off;
            if (cand_off >= scan_sz - clean_tail) {
                if (!best_clean || clean_tail > best_tail) {
                    best_va = cand_va;
                    best_tail = clean_tail;
                    best_clean = 1;
                    snprintf(best_label, sizeof(best_label), "%s", label);
                }
            } else if (!best_clean && patched_blob &&
                       is_clean_padding(scan_buf + cand_off + blob_sz,
                                        scan_sz - (cand_off + blob_sz)) &&
                       matches_our_blob(scan_buf + cand_off, patched_blob,
                                        blob_sz, magic_off)) {
                best_va = cand_va;
                best_tail = blob_sz;
                snprintf(best_label, sizeof(best_label), "%s (reused)", label);
            }
        }
    }
    free(vm_buf);
    if (best_va) {
        logmsg("OK", "exec_cave: selected private PRX %s @ 0x%llx (%u B)",
               best_label, (unsigned long long)best_va, (unsigned)blob_sz);
        *out_va = best_va;
        return 1;
    }
    return 0;
}
