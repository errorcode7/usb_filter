# Kernel module Makefile
obj-m += usb_filter.o
usb_filter-objs := src/main.o src/hook.o \
	src/parse/parse.o \
	src/core/list.o src/core/api.o \
	src/storage/efi.o \
	src/iface/sysfs.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean 