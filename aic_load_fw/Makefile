# AIC8800 firmware-downloader for USB (AIC8800 / D80 / D80X2), Linux >= 7.3.
# Built out-of-tree (top-level Makefile / DKMS); nothing here is configurable.

obj-m := aic_load_fw.o

aic_load_fw-y := \
	aic_bluetooth_main.o \
	aicbluetooth.o \
	aicbluetooth_cmds.o \
	aic_compat_8800d80.o \
	aic_compat_8800d80x2.o \
	aic_txrxif.o \
	aicwf_rx_prealloc.o \
	aicwf_txq_prealloc.o \
	aicwf_usb.o \
	../common/md5.o

ccflags-y += -Wno-implicit-fallthrough -Wno-missing-prototypes -Wno-missing-declarations
ccflags-y += -I$(src)/../common
