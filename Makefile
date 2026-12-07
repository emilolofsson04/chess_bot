CC ?= gcc 
TARGET := bot
OBJDIR := obj

COMMON_CFLAGS := -std=c23 -D_POSIX_C_SOURCE=200809L -Iinclude
COMMON_CFLAGS += -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
COMMON_CFLAGS += -Wformat=2 -Wundef -Wstrict-prototypes -Wmissing-prototypes -Werror
COMMON_CFLAGS += -mbmi2
COMMON_CFLAGS += -MMD -MP

ifeq ($(OPT),1)
    CFLAGS  := $(COMMON_CFLAGS) -O3 -march=native -flto #-DNDEBUG
    CFLAGS  += -fno-pie -fno-stack-protector -fcf-protection=none
    CFLAGS  += -falign-functions=64 -falign-loops=64 -falign-jumps=32 -falign-labels=32 -fno-tree-slp-vectorize
    LDFLAGS := $(CFLAGS) -no-pie 
    MODE := release
else
    CFLAGS := $(COMMON_CFLAGS) -g -O1 -fno-omit-frame-pointer
    CFLAGS += -fsanitize=address,undefined -DDEBUG
    LDFLAGS := -fsanitize=address,undefined
    MODE := debug
endif


LDLIBS := -lm

SOURCES := $(wildcard src/*.c)
OBJECTS := $(patsubst src/%.c,$(OBJDIR)/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)


all: $(TARGET)
	@echo "Build successful [$(MODE)]: ./$(TARGET)"


release:
	@$(MAKE) --no-print-directory clean
	@$(MAKE) --no-print-directory OPT=1

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) $(LDLIBS) -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OBJDIR)/%.o: src/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(TARGET)

-include $(DEPS)

