# FocalTech SPI and factory diagnostics.
obj-y += focaltech_core.o panel_selector.o focaltech_ex_fun.o focaltech_ex_mode.o
obj-y += focaltech_gesture.o focaltech_esdcheck.o focaltech_point_report_check.o
obj-y += focaltech_test/ focaltech_payloads.o focaltech_flash.o focaltech_spi.o

# Peripheral firmware is external data consumed by the touch controller.
targets += fw_file.inc fw_file2.inc
quiet_cmd_fts_data = BIN2C   $@
      cmd_fts_data = test "$$(wc -c < $<)" -eq 180224 && scripts/basic/bin2c < $< > $@
$(obj)/fw_file.inc $(obj)/fw_file2.inc: $(obj)/%.inc: $(srctree)/firmware/focaltech/%.bin scripts/basic/bin2c FORCE
	$(call if_changed,fts_data)
$(obj)/focaltech_payloads.o: $(obj)/fw_file.inc $(obj)/fw_file2.inc
