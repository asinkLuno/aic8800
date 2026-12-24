obj-m += aic_load_fw/
obj-m += aic8800_fdrv/

# KVER names the kernel to build for; DKMS passes the target kernel, which may
# not be the running one (e.g. after an upgrade, before the reboot).
KVER  ?= $(shell uname -r)
KDIR  ?= /lib/modules/$(KVER)/build
ARCH ?= $(shell uname -m | sed -e s/i.86/i386/ -e s/armv.l/arm/ -e s/aarch64/arm64/ -e s/loongarch64/loongarch/ -e s/loong64/loongarch/)
CROSS_COMPILE ?=

MAKEFLAGS += -j$(shell nproc)

all: modules
modules:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -rf modules.order Module.symvers .modules.order.cmd .Module.symvers.cmd .tmp_versions/ .module* ..module* common/*.o common/.*.cmd
