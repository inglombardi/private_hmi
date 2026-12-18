CXX ?= c++
PKG_CONFIG ?= pkg-config
HIDAPI_PACKAGE ?= hidapi-libusb
BUILD_DIR ?= build
DRIVER_DIR := ../delcom_safety_button

CPPFLAGS += -I$(DRIVER_DIR)/include
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CXXFLAGS += -std=c++17
HIDAPI_CFLAGS := $(shell $(PKG_CONFIG) --cflags $(HIDAPI_PACKAGE) 2>/dev/null)
HIDAPI_LIBS := $(shell $(PKG_CONFIG) --libs $(HIDAPI_PACKAGE) 2>/dev/null)

.PHONY: all button-test run logic-test clean check-hidapi

all: button-test

$(BUILD_DIR):
	mkdir -p "$@"

check-hidapi:
	@$(PKG_CONFIG) --exists $(HIDAPI_PACKAGE) || { \
	  echo "Manca $(HIDAPI_PACKAGE); eseguire bash ./install_deps.sh." >&2; exit 1; }

button-test: check-hidapi | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(HIDAPI_CFLAGS) -DDELCOM_WITH_HIDAPI \
	  $(DRIVER_DIR)/src/driver.cpp $(DRIVER_DIR)/src/hidapi_transport.cpp \
	  button_test.cpp $(HIDAPI_LIBS) -o $(BUILD_DIR)/delcom_safety_button_button_test

logic-test: | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DRIVER_DIR)/src/driver.cpp \
	  $(DRIVER_DIR)/tests/driver_test.cpp -o $(BUILD_DIR)/driver_logic_test
	$(BUILD_DIR)/driver_logic_test

run: button-test
	$(BUILD_DIR)/delcom_safety_button_button_test $(ARGS)

clean:
	rm -rf "$(BUILD_DIR)"
