KERNELDIR ?= /lib/modules/$(shell uname -r)/build
obj-m := thalyx-power.o

all:
	$(MAKE) -C $(KERNELDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KERNELDIR) M=$(CURDIR) clean
