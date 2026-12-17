# gauss — build
#
# Plain C11, no external dependencies. Produces a static library (libgauss.a) from
# everything under src/, and builds the test programs under tests/ against it.
#
# Sanitizers are first-class. A test is not considered passing until it passes CLEAN
# under AddressSanitizer + UndefinedBehaviorSanitizer — that proves not just "right
# answer" but no memory corruption, leaks, out-of-bounds, signed-overflow or other
# undefined behaviour. Use:
#
#   make check        plain build + run
#   make check-asan   rebuild + run under AddressSanitizer + UBSan (-fsanitize=address,undefined)
#   make check-ubsan  rebuild + run under UBSan only
#   make check-san    both sanitizer passes
#   make check-all    plain, then both sanitizer passes — the full gate
#
# (Note: unsigned wraparound is DEFINED in C and is used intentionally in places such as
# hashing/rotations, so UBSan does not flag it; it flags signed overflow, bad shifts,
# OOB, misalignment, etc.)

CC       ?= cc
AR       ?= ar

CFLAGS   ?= -std=c11 -O2 -g
CFLAGS   += -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
CFLAGS   += -Isrc

# Sanitizer selection. Each sanitizer gets its own build directory so instrumented and
# plain objects never mix. -fno-sanitize-recover=all turns every finding into a hard,
# non-zero-exit failure, so `make check-*` and CI actually fail on it.
SAN ?= none

ifeq ($(SAN),asan)
    SANFLAGS := -fsanitize=address,undefined -fno-sanitize-recover=all -O1
    BUILD    := build/asan
else ifeq ($(SAN),ubsan)
    SANFLAGS := -fsanitize=undefined -fno-sanitize-recover=all
    BUILD    := build/ubsan
else ifeq ($(SAN),none)
    SANFLAGS :=
    BUILD    := build
else
    $(error unknown SAN=$(SAN); use none, asan or ubsan)
endif

CFLAGS += $(SANFLAGS)

LIB      := $(BUILD)/libgauss.a

SRCS     := $(shell find src -name '*.c')
OBJS     := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

TEST_SRCS := $(wildcard tests/*.c)
TEST_BINS := $(patsubst tests/%.c,$(BUILD)/tests/%,$(TEST_SRCS))

.PHONY: all lib tests check check-asan check-ubsan check-san check-all clean

all: lib tests

lib: $(LIB)

tests: $(TEST_BINS)

# Run every test binary, stopping on the first failure. Under a sanitizer, a leak or UB
# finding makes the binary exit non-zero, so it is caught here too. The *_OPTIONS are
# harmless to (ignored by) the plain, non-instrumented binaries.
check: tests
	@for t in $(TEST_BINS) ; do \
		echo "==> $$t" ; \
		ASAN_OPTIONS=detect_leaks=1:abort_on_error=1 \
		UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
		$$t || exit 1 ; \
	done
	@echo "all tests passed ($(SAN))"

check-asan:
	@$(MAKE) --no-print-directory SAN=asan check

check-ubsan:
	@$(MAKE) --no-print-directory SAN=ubsan check

check-san: check-asan check-ubsan

check-all: check check-asan check-ubsan
	@echo "ALL checks passed: plain + asan + ubsan"

$(LIB): $(OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $(OBJS)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/tests/%: tests/%.c $(LIB)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(LIB) -o $@

clean:
	rm -rf build
