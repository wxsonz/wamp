# Makefile: a thin wrapper over CMake (APP-9).
# make check = build with -Werror (gcc and clang), every test, the same
# tests under ASan/UBSan, and the rule scripts in tests/lib/.
JOBS ?= $(shell nproc)
PREFIX ?= $(HOME)/.local

.PHONY: build test clang asan rules check install uninstall clean

build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
	cmake --build build -j $(JOBS)

test: build
	ctest --test-dir build --output-on-failure -j $(JOBS)

# one folder's tests: make test-draw, make test-smoke
test-%: build
	ctest --test-dir build --output-on-failure -R '(^|/)$*/'

# C-1: the second compiler
clang:
	CC=clang cmake -S . -B build-clang -DCMAKE_BUILD_TYPE=RelWithDebInfo
	cmake --build build-clang -j $(JOBS)

asan:
	cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DWT_ASAN=ON
	cmake --build build-asan -j $(JOBS)
	ctest --test-dir build-asan --output-on-failure -j $(JOBS)

# PROOF-4: the rules a script can hold
rules:
	tests/lib/columns
	tests/lib/core_pure
	tests/lib/contracts

check: test clang asan rules
	@echo "check: pass"

install: build
	cmake --install build --prefix $(PREFIX)

uninstall:
	rm -f $(PREFIX)/bin/wamp
	rm -rf $(PREFIX)/share/wamp

clean:
	rm -rf build build-clang build-asan
