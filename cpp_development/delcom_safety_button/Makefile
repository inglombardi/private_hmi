CXX ?= c++
PKG_CONFIG ?= pkg-config
HIDAPI_PACKAGE ?= hidapi-libusb
BUILD_DIR ?= build

CPPFLAGS += -Iinclude
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CXXFLAGS += -std=c++17
HIDAPI_CFLAGS := $(shell $(PKG_CONFIG) --cflags $(HIDAPI_PACKAGE) 2>/dev/null)
HIDAPI_LIBS := $(shell $(PKG_CONFIG) --libs $(HIDAPI_PACKAGE) 2>/dev/null)

.PHONY: all monitor test run clean check-hidapi

all: monitor

$(BUILD_DIR):
	mkdir -p "$@"

check-hidapi:
	@$(PKG_CONFIG) --exists $(HIDAPI_PACKAGE) || { \
	  echo "Missing $(HIDAPI_PACKAGE) development files; install libhidapi-devel." >&2; exit 1; }

monitor: check-hidapi | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(HIDAPI_CFLAGS) -DDELCOM_WITH_HIDAPI \
	  src/driver.cpp src/hidapi_transport.cpp src/monitor.cpp \
	  $(HIDAPI_LIBS) -o $(BUILD_DIR)/delcom_safety_button_monitor

test: | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/driver.cpp tests/driver_test.cpp \
	  -o $(BUILD_DIR)/delcom_safety_button_test
	$(BUILD_DIR)/delcom_safety_button_test

run: monitor
	$(BUILD_DIR)/delcom_safety_button_monitor $(ARGS)

clean:
	rm -rf "$(BUILD_DIR)"
