CC ?= cc
CPPFLAGS := -Isrc
CFLAGS := -std=c11 -Wall -Wextra -Wno-unused-parameter -pthread -fsanitize=thread
LDFLAGS := -pthread -fsanitize=thread
BUILD_DIR := build

COMMON_SRCS := \
	src/core/buffer.c \
	src/core/sync_semaphore.c \
	src/core/sync_condvar.c \
	src/core/sync_lockfree.c \
	src/workload/wl_msg_queue.c \
	src/metrics/metrics.c \
	src/metrics/reporter.c

COMMON_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(COMMON_SRCS))
MAIN_OBJ := $(BUILD_DIR)/src/main.o
DEADLOCK_OBJ := $(BUILD_DIR)/src/deadlock/deadlock_demo.o
TEST_SRCS := tests/test_buffer.c tests/test_sync.c tests/test_metrics.c
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))

.PHONY: all test clean

all: producer_consumer deadlock_demo $(TEST_BINS)

producer_consumer: $(MAIN_OBJ) $(COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(MAIN_OBJ) $(COMMON_OBJS) -o $@ $(LDFLAGS)

deadlock_demo: $(DEADLOCK_OBJ) $(COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEADLOCK_OBJ) $(COMMON_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/%: tests/%.c $(COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(COMMON_OBJS) -o $@ $(LDFLAGS)

test: all
	for test_bin in $(TEST_BINS); do \
		setarch "$$(uname -m)" -R "$$test_bin"; \
	done
	bash tests/test_main_cli.sh

clean:
	rm -rf $(BUILD_DIR) producer_consumer deadlock_demo
