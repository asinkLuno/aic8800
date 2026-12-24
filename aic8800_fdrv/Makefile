# AIC8800 Wi-Fi driver for USB (AIC8800DC/DW/D80/D80X2), Linux >= 7.3.
# Built out-of-tree (top-level Makefile / DKMS); nothing here is configurable.

obj-m := aic8800_fdrv.o

aic8800_fdrv-y := \
	aicwf_compat_8800d80.o \
	aicwf_compat_8800d80x2.o \
	aicwf_compat_8800dc.o \
	aicwf_tcp_ack.o \
	aicwf_txrxif.o \
	aicwf_usb.o \
	ipc_host.o \
	regdb.o \
	rwnx_cfgfile.o \
	rwnx_cmds.o \
	rwnx_irqs.o \
	rwnx_main.o \
	rwnx_mesh.o \
	rwnx_mod_params.o \
	rwnx_msg_rx.o \
	rwnx_msg_tx.o \
	rwnx_platform.o \
	rwnx_radar.o \
	rwnx_rx.o \
	rwnx_strs.o \
	rwnx_tdls.o \
	rwnx_tx.o \
	rwnx_txq.o \
	rwnx_utils.o \
	rwnx_wakelock.o \
	usb_host.o \
	../common/md5.o

# Limits shared with the firmware's IPC layout.
ccflags-y += -DNX_VIRT_DEV_MAX=4
ccflags-y += -DNX_REMOTE_STA_MAX_FOR_OLD_IC=8
ccflags-y += -DNX_REMOTE_STA_MAX=32
ccflags-y += -DNX_TXDESC_CNT=64
ccflags-y += -DNX_TX_MAX_RATES=4
ccflags-y += -DNX_CHAN_CTXT_CNT=3
ccflags-y += -DNX_TXQ_CNT=5
ccflags-y += -DCONFIG_USER_MAX=1
ccflags-y += -DDEFAULT_COUNTRY_CODE="\"00\""

ccflags-y += -Wno-implicit-fallthrough -Wno-missing-prototypes -Wno-missing-declarations
ccflags-y += -I$(src)/../common -I$(src)/.
