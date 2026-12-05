CC       ?= cc
CFLAGS   ?= -O2
CFLAGS   += -std=gnu11 -Wall -Wextra
CPPFLAGS += -Iinclude -Itests/stubs
BUILD    ?= build

.PHONY: all test test-api test-cc test-pkg clean

all: test

test: test-api test-cc test-pkg

test-api: $(BUILD)/app_api_test
	./$<

$(BUILD)/app_api_test: tests/app_api_test.c include/app_api.h | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< -o $@

test-cc: $(BUILD)/poscc_test
	./$<

$(BUILD)/poscc_test: tests/poscc_test.c src/poscc.c src/app_runtime.c src/hello.c tests/stubs/stubs.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@

test-pkg: $(BUILD)/pkg_test
	./$<

$(BUILD)/pkg_test: tests/pkg_test.c src/pkg.c src/poscc.c src/app_runtime.c src/hello.c tests/stubs/stubs.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
