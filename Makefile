EE_BIN = BACKROOMS.ELF
EE_OBJS = main_ps2.o core.o
EE_LIBS = -lgskit -ldmakit -lpad -lm -lc -lkernel
EE_CFLAGS += -O2 -Wall -std=gnu99

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
