KDIR ?= /lib/modules/$(shell uname -r)/build
M ?= $(PWD)

all:
	$(MAKE) -C $(KDIR) M=$(M) modules

clean:
	$(MAKE) -C $(KDIR) M=$(M) clean

inject:
	chmod +x inject.sh
	M=$(M) OBJM="$(obj-m)" ./inject.sh
