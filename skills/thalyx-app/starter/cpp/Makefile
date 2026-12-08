# Builds hello-zero against the SDK kit, linked static: the app carries
# the SDK, so it runs on stock firmware too.
#
#   make THALYX_SDK=path/to/thalyx-app-sdk-1-arm64
#
# For the device, build on an arm64 Linux (a Debian trixie container
# does), or cross from an x86 PC: make CXX=aarch64-linux-gnu-g++ ...
THALYX_SDK ?= $(error set THALYX_SDK to the unpacked SDK kit)
PKG_CONFIG ?= pkg-config
SDK = PKG_CONFIG_PATH=$(THALYX_SDK)/lib/pkgconfig $(PKG_CONFIG)
CXXFLAGS ?= -O2 -Wall -Wextra

hello-zero: main.cpp
	$(CXX) -std=c++17 $(CXXFLAGS) $$($(SDK) --cflags thalyx_app) main.cpp -o $@ $$($(SDK) --libs thalyx_app)

clean:
	rm -f hello-zero

.PHONY: clean
