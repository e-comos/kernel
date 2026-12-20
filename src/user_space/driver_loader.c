/*
	* E-comOS Kernel - Driver Loader (Multiboot2 Module Parser)
	* Copyright (C) 2025,2026	Saladin5101
	*
	* This program is free software: you can redistribute it and/or modify
	* it under the terms of the GNU Affero General Public License as published
	* by the Free Software Foundation, either version 3 of the License, or
	* (at your option) any later version.
	*
	* This program is distributed in the hope that it will be useful,
	* but WITHOUT ANY WARRANTY; without even the implied warranty of
	* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the
	* GNU Affero General Public License for more details.
	*
	* You should have received a copy of the GNU Affero General Public License
	* along with this program.	 If not, see <https://www.gnu.org/licenses/>.
	*/

#include <kernel/debug.h>
#include <kernel/mm.h>
#include <kernel/printkit/print.h>
#include <stdint.h>
#include <user_space/driver_loader.h>

/* Physical address of the Multiboot2 info structure (set by boot assembly) */
extern uint32_t multiboot2_info_phys;

/* Global variables holding the driver module's physical address and size */
uint64_t driver_phys_addr = 0;
uint64_t driver_size = 0;

/* Second module: the PS/2 keyboard driver.  It is a separate binary so the
	* keyboard can be built and replaced independently of the display driver. */
uint64_t kbd_phys_addr = 0;
uint64_t kbd_size = 0;
uint64_t ata_phys_addr = 0;
uint64_t ata_size = 0;
uint64_t fs_phys_addr = 0;
uint64_t fs_size = 0;
uint64_t syscontrol_phys_addr = 0;
uint64_t syscontrol_size = 0;

/* Does the module's command line name this role?  GRUB passes the word after
	* the path verbatim, e.g. "module2 /boot/kbd.bin kbd" -> "kbd". */
static int mod_is(const struct multiboot_tag_module* mod, const char* name) {
	const char* p = mod->cmdline;
	uint32_t remaining = mod->size - sizeof(*mod);

	while (remaining && (*p == ' ' || *p == '\t')) {
		p++;
		remaining--;
	}

	while (*name && remaining && *p == *name) {
		p++;
		name++;
		remaining--;
	}
	return *name == '\0' && remaining &&
	       (*p == '\0' || *p == ' ' || *p == '\t');
}

/*
	* load_driver_from_multiboot - Scan Multiboot2 tags for a driver module.
	*
	* Searches for a module tag (type 3). If found, it stores the physical
	* address and size in the global variables driver_phys_addr and driver_size.
	* This allows the user-mode initialization code to later write it to
	* the shared boot_info structure.
	*
	* Returns: 0 on success, -1 on error or if no driver module is found.
	*/
int load_driver_from_multiboot(void* mb_info_addr) {
	/* Fallback to the fixed physical address if none given */
	if (!mb_info_addr || (uintptr_t)mb_info_addr == 0) {
		mb_info_addr = (void*)(uintptr_t)multiboot2_info_phys;
	}

	if (!mb_info_addr || (uintptr_t)mb_info_addr == 0) {
		print_str("Error: Multiboot info address is NULL\n", 0x0F);
		return -1;
	}

	uint32_t addr = (uint32_t)(uintptr_t)mb_info_addr;
	uint32_t total_size = *(uint32_t*)(uintptr_t)addr;

	/* Basic sanity check on the info structure */
	if (total_size < 16 || total_size > 4096) {
		print_str("Error: Invalid Multiboot2 total size\n", 0x0F);
		return -1;
	}

	/* Tags start at offset 8 */
	struct multiboot_tag* tag = (struct multiboot_tag*)(uintptr_t)(addr + 8);
	struct multiboot_tag* end =
	    (struct multiboot_tag*)(uintptr_t)(addr + total_size);

	print_str("Scanning Multiboot2 modules for driver...\n", 0x0F);

	while ((uint8_t*)tag + sizeof(*tag) <= (uint8_t*)end && tag->type != 0) {
		if (tag->size < sizeof(*tag) ||
		    (uint8_t*)tag + tag->size > (uint8_t*)end) {
			print_str("Error: Encountered Multiboot tag with zero size\n",
			          0x0F);
			return -1;
		}

		/* Tag type 3 = Module */
		if (tag->type == 3 &&
		    tag->size >= sizeof(struct multiboot_tag_module) + 1) {
			struct multiboot_tag_module* mod =
			    (struct multiboot_tag_module*)tag;
			uint32_t pstart = mod->mod_start;
			uint32_t pend = mod->mod_end;
			uint32_t size = pend >= pstart ? pend - pstart : 0;
			int named = 0;

			if (size != 0 && size <= 0x100000) {
				if (mod_is(mod, "kbd")) {
					kbd_phys_addr = (uint64_t)pstart;
					kbd_size = (uint64_t)size;
					named = 1;
				} else if (mod_is(mod, "vga")) {
					driver_phys_addr = (uint64_t)pstart;
					driver_size = (uint64_t)size;
					named = 1;
				} else if (mod_is(mod, "ata")) {
					ata_phys_addr = (uint64_t)pstart;
					ata_size = (uint64_t)size;
					named = 1;
				} else if (mod_is(mod, "fs")) {
					fs_phys_addr = (uint64_t)pstart;
					fs_size = (uint64_t)size;
					named = 1;
				} else if (mod_is(mod, "syscontrol")) {
					syscontrol_phys_addr = (uint64_t)pstart;
					syscontrol_size = (uint64_t)size;
					named = 1;
				}

				if (!named) {
					if (driver_phys_addr == 0) {
						driver_phys_addr = pstart;
						driver_size = size;
					} else if (kbd_phys_addr == 0) {
						kbd_phys_addr = pstart;
						kbd_size = size;
					} else if (ata_phys_addr == 0) {
						ata_phys_addr = pstart;
						ata_size = size;
					} else if (fs_phys_addr == 0) {
						fs_phys_addr = pstart;
						fs_size = size;
					} else if (syscontrol_phys_addr == 0) {
						syscontrol_phys_addr = pstart;
						syscontrol_size = size;
					}
				}
			}
		}

		/* Advance to the next tag (8‑byte aligned) */
		tag = (struct multiboot_tag*)((uint8_t*)tag + ((tag->size + 7) & ~7));
	}

	print_str("Modules: vga=", 0x0F);
	print_hex((uint32_t)driver_size, 0x0F);
	print_str(" bytes, kbd=", 0x0F);
	print_hex((uint32_t)kbd_size, 0x0F);
	print_str(" bytes, ata=", 0x0F);
	print_hex((uint32_t)ata_size, 0x0F);
	print_str(" bytes, fs=", 0x0F);
	print_hex((uint32_t)fs_size, 0x0F);
	print_str(" bytes, syscontrol=", 0x0F);
	print_hex((uint32_t)syscontrol_size, 0x0F);
	print_str(" bytes\n", 0x0F);

	if (driver_phys_addr == 0) {
		print_str("Warning: No display driver module found\n", 0x0F);
		return -1;
	}
	return 0;
}