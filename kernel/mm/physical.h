/* SPDX-License-Identifier: AGPL-3.0-only */
#ifndef TSX_PHYSICAL_H
#define TSX_PHYSICAL_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#define TSX_PHYS_LIMIT (UINT64_C(1)<<32)
#define TSX_FRAME_SIZE 4096u
#define TSX_BOOTINFO_LIMIT (1024u*1024u)
/* The buffer must be readable for supplied bytes. Its physical location
 * is explicit for host testing. The kernel image starts at 1 MiB. */
bool tsx_phys_init(const void *info, size_t supplied, uint64_t info_phys,
                   uint64_t kernel_end);
uint64_t tsx_phys_alloc(void);
uint32_t tsx_phys_free_count(void);
#endif
