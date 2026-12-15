/* exec_cave.h -- private executable .prx tail allocator for Anti-Lag. */
#pragma once
#include <stddef.h>
#include <stdint.h>
int patch_antilag_blob_base(uint8_t *blob, size_t len, uint64_t eboot_base,
                            size_t *out_magic_off);
int find_private_exec_cave(uint32_t pid, uint64_t eboot_base,
                           const uint8_t *patched_blob, size_t blob_sz,
                           size_t magic_off, uint64_t *out_va);
