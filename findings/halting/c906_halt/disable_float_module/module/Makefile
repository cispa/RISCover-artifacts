obj-m += sample.o
ccflags-y += -Wno-unused-result -march=rv64gczicsr

EXTRA_CFLAGS += -march=rv64gcvzicsr_xtheadsync_xtheadmemidx

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

