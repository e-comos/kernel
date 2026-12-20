#ifndef KERNEL_BOOT_INFO_H
#define KERNEL_BOOT_INFO_H

#include <stddef.h>
#include <stdint.h>

typedef struct __attribute__((packed)) {
	uint64_t ebts_src;
	uint64_t ebts_size;
	uint64_t vga_src;
	uint64_t vga_size;
	uint64_t kbd_src;
	uint64_t kbd_size;
	uint64_t ata_src;
	uint64_t ata_size;
	uint64_t fs_src;
	uint64_t fs_size;
	uint64_t syscontrol_src;
	uint64_t syscontrol_size;
	uint32_t flags;
	uint32_t reserved;
} ecomos_boot_info_t;

#define ECOMOS_BOOT_INFO_ADDR 0x600000ULL
#define ECOMOS_INIT_STACK_BASE 0x610000ULL
#define ECOMOS_INIT_STACK_TOP 0x618000ULL
#define ECOMOS_EBTS_STACK_BASE 0x620000ULL
#define ECOMOS_EBTS_STACK_TOP 0x628000ULL

_Static_assert(sizeof(ecomos_boot_info_t) == 104,
	           "boot info ABI size must remain stable");
_Static_assert(offsetof(ecomos_boot_info_t, flags) == 96,
	           "boot info ABI field offsets must remain stable");

#endif
