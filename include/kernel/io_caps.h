#ifndef KERNEL_IO_CAPS_H
#define KERNEL_IO_CAPS_H

#define ECOMOS_IO_CAP_KEYBOARD (1u << 0)
#define ECOMOS_IO_CAP_VGA (1u << 1)
#define ECOMOS_IO_CAP_ATA (1u << 2)
#define ECOMOS_IO_CAP_MASK                                                     \
	(ECOMOS_IO_CAP_KEYBOARD | ECOMOS_IO_CAP_VGA | ECOMOS_IO_CAP_ATA)

#endif
