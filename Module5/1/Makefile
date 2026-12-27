obj-m += main.o

#MAKEFLAGS += --no-builtin-rules
#Makefile: ;

COMMONDIR ?= ../common

run:
	$(MAKE) all && $(MAKE) inject

%:
	$(MAKE) -C $(COMMONDIR) M=$(PWD) $@
