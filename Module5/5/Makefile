obj-m += main.o

#MAKEFLAGS += --no-builtin-rules
#Makefile: ;

COMMONDIR ?= ../common
PAYLOAD := client

run:
	$(MAKE) all && $(MAKE) inject

all:
	$(MAKE) -C $(COMMONDIR) M=$(PWD) all
	$(CC) $(PAYLOAD).c -o $(PAYLOAD)

clean:
	$(MAKE) -C $(COMMONDIR) M=$(PWD) clean
	rm -f $(PAYLOAD)

inject:
	PAYLOAD=$(PAYLOAD) $(MAKE) -C $(COMMONDIR) M=$(PWD) inject

%:
	$(MAKE) -C $(COMMONDIR) M=$(PWD) $@
