# Build the selected Himax in-cell driver and its SPI glue.
ccflags-$(CONFIG_KALLSYMS_ALL) += -D__KERNEL_KALLSYMS_ALL_ENABLED__
ccflags-$(CONFIG_FB) += -DHX_CONFIG_FB
ccflags-$(CONFIG_TOUCHSCREEN_HIMAX_IC_HX83112) += -D__HIMAX_HX83112_MOD__ -DHX_ZERO_FLASH

obj-$(CONFIG_TOUCHSCREEN_HIMAX_INSPECT) += himax_inspection.o
obj-$(CONFIG_TOUCHSCREEN_HIMAX_INCELL) += himax_ic_incell_core.o
obj-$(CONFIG_TOUCHSCREEN_HIMAX_IC_HX83112) += himax_ic_HX83112.o
obj-$(CONFIG_TOUCHSCREEN_HIMAX_COMMON) += himax_common.o himax_platform.o
