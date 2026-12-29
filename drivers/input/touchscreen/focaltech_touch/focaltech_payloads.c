// SPDX-License-Identifier: GPL-2.0
/* Controller-only firmware data referenced by module_list in focaltech_flash.c. */
#include <linux/types.h>

u8 fw_file[180224] =
#include "fw_file.inc"
;
u8 fw_file2[180224] =
#include "fw_file2.inc"
;
