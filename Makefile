# Simple Makefile for simple-magnum-gui

BUILD_DIR ?= build
CMAKE ?= cmake
CMAKE_BUILD_TYPE ?= Release
CMAKE_PRESET ?=
BUILD_CONFIG ?=

ifeq ($(OS),Windows_NT)
  CMAKE_GENERATOR ?= Ninja
  PARALLEL ?= --parallel $(if $(NUMBER_OF_PROCESSORS),$(NUMBER_OF_PROCESSORS),4)
  CMAKE_PRESET ?= windows-vcpkg
else
  CMAKE_GENERATOR ?= $(shell command -v ninja > /dev/null 2>&1 && echo "Ninja" || echo "Unix Makefiles")
  PARALLEL ?= --parallel $(shell nproc 2>/dev/null || echo 4)
endif

CMAKE_FLAGS := -DCMAKE_BUILD_TYPE=$(CMAKE_BUILD_TYPE)
CMAKE_EXTRA_FLAGS ?=

.PHONY: all configure build clean install test install-tools uninstall-tools package-linux install-sdk

all: build

configure: $(BUILD_DIR)/CMakeCache.txt

$(BUILD_DIR)/CMakeCache.txt:
ifneq ($(strip $(CMAKE_PRESET)),)
	$(CMAKE) --preset $(CMAKE_PRESET)
else
	$(CMAKE) -B $(BUILD_DIR) -G "$(CMAKE_GENERATOR)" $(CMAKE_FLAGS) $(CMAKE_EXTRA_FLAGS)
endif

build: configure
	$(CMAKE) --build $(BUILD_DIR) $(PARALLEL) $(if $(strip $(BUILD_CONFIG)),--config $(BUILD_CONFIG),)

clean:
	rm -rf $(BUILD_DIR)

install: build
	$(CMAKE) --install $(BUILD_DIR)

test: build
	cd $(BUILD_DIR) && ctest --output-on-failure

# example programs as tools: bin/smg-<name> under PREFIX, with private libs in lib/smg-tools
PREFIX ?= $(HOME)/.local
TOOLS ?= fview csvplot files diskusage sysinfo

install-tools: build
	@for t in $(TOOLS); do $(CMAKE) --install $(BUILD_DIR) --component tool-$$t --prefix "$(PREFIX)" || exit 1; done

# removes every smg tool link in PREFIX/bin and the lib/smg-tools they point into
uninstall-tools:
	@dir=""; for l in "$(PREFIX)"/bin/*; do \
		[ -L "$$l" ] || continue; t=$$(readlink "$$l"); \
		case "$$t" in */smg-tools/bin/*) dir=$$(cd "$$(dirname "$$l")/$$(dirname "$$t")/.." && pwd); rm -f "$$l"; echo "removed $$l";; esac; \
	done; \
	if [ -n "$$dir" ] && [ "$$(basename "$$dir")" = smg-tools ]; then rm -rf "$$dir"; echo "removed $$dir"; fi

# relocatable tools tarball + .sha256 in dist/ (the release workflow's Linux artifact)
VERSION ?= 0.0.0-dev
package-linux: build
	scripts/package_linux.sh $(BUILD_DIR) $(VERSION)
	scripts/package_linux.sh --smoke dist/smg-tools-$(VERSION)-linux-x86_64.tar.gz

# dev SDK (headers, libsmg, bundled Magnum, smgConfig.cmake) for find_package(smg) consumers;
# Magnum builds are heavy, so nice'd and -j2 unless overridden
SDK_BUILD_DIR ?= build-sdk
SDK_JOBS ?= 2
install-sdk: PREFIX = $(HOME)/.local/opt/smg
install-sdk:
	$(CMAKE) --preset sdk -B $(SDK_BUILD_DIR)
	nice -n 19 $(CMAKE) --build $(SDK_BUILD_DIR) -j$(SDK_JOBS)
	$(CMAKE) --install $(SDK_BUILD_DIR) --prefix "$(PREFIX)"
