# ==============================================================================
# HTTPCLIENT Library - Multiplatform Makefile (Linux / macOS / Windows MinGW, UCRT64, CYGWIN)
#
#      Visual Studio does not use this file; there MSVC needs the /bigobj option.
# ==============================================================================

PRJCT_NAME   = httpclient

# COMPILE CONFIG
CXX         ?= g++
AR          ?= ar
STD         ?= -std=c++17
CXXFLAGS    ?= $(STD) -Wall -Wextra -pedantic -O2

# PATHS
BOOST_INC   ?=
OPENSSL_INC ?=
OPENSSL_LIB ?=
INC_DIR     := include
SRC_DIR     := src
TEST_DIR    := test
BUILD_DIR   := build
BIN_DIR     := bin
LIB_DIR     := lib

INCLUDES  := -I$(INC_DIR)
ifneq ($(strip $(BOOST_INC)),)
    INCLUDES += -I$(BOOST_INC)
endif

ifneq ($(strip $(OPENSSL_INC)),)
    INCLUDES += -I$(OPENSSL_INC)
endif

# Platform detection
UNAME_S := $(shell uname -s 2>/dev/null)
ifneq ($(filter Windows_NT,$(OS)),)
    IS_WINDOWS := 1
else ifneq ($(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)),)
    IS_WINDOWS := 1
endif

CPPFLAGS += $(INCLUDES)
LDFLAGS  += -L$(LIB_DIR) $(if $(OPENSSL_LIB),-L$(OPENSSL_LIB))
LDLIBS   := -l$(PRJCT_NAME) -lssl -lcrypto

ifeq ($(IS_WINDOWS),1)
    # -Wa,-mbig-obj: Asio and Beast generate more sections than the default object format allows
    CPPFLAGS += -D_WIN32_WINNT=0x0A00
    CXXFLAGS += -Wa,-mbig-obj
    LDLIBS   += -lws2_32 -lmswsock -lcrypt32
    EXT      := .exe
else ifeq ($(UNAME_S),Darwin)
    LDLIBS   += -framework Security -framework CoreFoundation
else
    CXXFLAGS += -pthread
    LDLIBS   += -pthread
endif

# FILES
SRCS       := $(wildcard $(SRC_DIR)/*.cpp)
OBJS       := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))
STATIC_LIB := $(LIB_DIR)/lib$(PRJCT_NAME).a

TEST_SRC   := $(TEST_DIR)/testclient.cpp
TEST_BIN   := $(BIN_DIR)/test_$(PRJCT_NAME)$(EXT)

.PHONY: all static compile tests clean help

# Default: builds static library, builds test, and runs offline + online tests
all: static $(TEST_BIN) tests

# Builds only the static library (.a)
static: $(STATIC_LIB)

# Builds static library and test executable without running them
compile: static $(TEST_BIN)

# Packages object files into the static library
$(STATIC_LIB): $(OBJS) | $(LIB_DIR)
	$(AR) rcs $@ $^

# Compiles source files into build/
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Compiles and links the test executable into bin/
$(TEST_BIN): $(TEST_SRC) $(STATIC_LIB) | $(BIN_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

# Runs offline tests first, then online tests
tests: $(TEST_BIN)
	@echo "=== Running offline tests ==="
	./$(TEST_BIN)
	@echo "=== Running online tests ==="
	./$(TEST_BIN) --online

# Creates output directories if they do not exist
$(BUILD_DIR) $(LIB_DIR) $(BIN_DIR):
	mkdir -p $@

# Removes generated artifacts and directories
clean:
	rm -rf $(BUILD_DIR) $(LIB_DIR) $(BIN_DIR)

help:
	@echo "Usage: make [target] [OPTIONS]"
	@echo ""
	@echo "Targets:"
	@echo "  all        Build static library, test binary, and run offline & online tests (default)"
	@echo "  static     Build only the static library ($(STATIC_LIB))"
	@echo "  compile    Build static library and test binary without running tests"
	@echo "  tests      Run offline and online tests"
	@echo "  clean      Remove generated build, lib, and bin directories"
	@echo "  help       Show this help message"
	@echo ""
	@echo "Options:"
	@echo "  BOOST_INC    Boost include path (e.g. make BOOST_INC=/opt/boost)"
	@echo "  OPENSSL_INC  OpenSSL include path"
	@echo "  OPENSSL_LIB  OpenSSL library path"
	@echo "  CXX          C++ compiler (default: g++)"
	@echo "  STD          C++ standard (default: -std=c++17)"
