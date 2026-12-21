obj-m += vuln_kmod.o
KDIR ?= /home/wojx/kernel-kasan-demo/build-kernel

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
