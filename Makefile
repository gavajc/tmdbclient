# ==============================================================================
# C++17 Library Makefile Template (Linux / macOS / MSYS2 / MinGW / UCRT64)
# ==============================================================================

PROJECT_NAME := tmdbclient
LIB_NAME     := $(PROJECT_NAME)

CXX          ?= g++
AR           ?= ar
DEBUG        ?= 0
OPT_FLAGS    := $(if $(filter 1,$(DEBUG)),-O0 -g,-O2)
CXXFLAGS     ?= -std=c++17 $(OPT_FLAGS) -Wall -Wextra -pedantic
LDFLAGS      ?=
PROJECT_DEFS := -DHUTILS_USE_BOOST_VIEW
PREFIX       ?= /usr/local

# ==============================================================================
# Project Inputs & Outputs
# ==============================================================================

PROJ_INC_DIR  := include
PROJ_SRC_DIR  := src
PROJ_DEPS_DIR := deps
PROJ_TEST_DIR := tests

OUT_BUILD_DIR := build
OUT_LIB_DIR   := lib
OUT_BIN_DIR   := bin

# ==============================================================================
# External Dependencies & Libraries (Single place to configure dependencies)
# ==============================================================================

BOOST_VERSION   ?=
BOOST_DIR       ?=
BOOST_LIB_DIR   ?=
GCC_VERSION     ?=
OPENSSL_DIR     ?=
OPENSSL_LIB_DIR ?=

BOOST_BASE_LIBS  := -lboost_url -lboost_json
SHARED_LIBS      ?= -lssl -lcrypto
CUSTOM_BASE_LIBS :=

# ==============================================================================
# Platform Detection & Configuration
# ==============================================================================

UNAME_S := $(shell uname -s 2>/dev/null)
ifneq ($(filter Windows_NT,$(OS)),)
    PLATFORM := windows
else ifneq ($(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)),)
    PLATFORM := windows
else ifeq ($(UNAME_S),Darwin)
    PLATFORM := macos
else
    PLATFORM := linux
endif

DBG_TAG := $(if $(filter 1,$(DEBUG)),-d,)
ifneq ($(strip $(BOOST_VERSION)),)
    GCC_TAG   := $(if $(strip $(GCC_VERSION)),-gcc$(GCC_VERSION),)
    BOOST_TAG := $(GCC_TAG)-mt$(DBG_TAG)-$(BOOST_VERSION)
else
    BOOST_TAG := $(if $(filter windows macos,$(PLATFORM)),-mt$(DBG_TAG),$(DBG_TAG))
endif

RAW_BOOST_LIBS := $(addsuffix $(BOOST_TAG),$(BOOST_BASE_LIBS))
CUSTOM_LIBS    ?= $(addsuffix $(if $(filter 1,$(DEBUG)),_d,),$(CUSTOM_BASE_LIBS))

ifeq ($(PLATFORM),windows)
    EXT_EXE        := .exe
    STATIC_LIB     := $(OUT_LIB_DIR)/lib$(LIB_NAME).a
    SHARED_LIB     := $(OUT_LIB_DIR)/$(LIB_NAME).dll
    IMPLIB         := $(OUT_LIB_DIR)/lib$(LIB_NAME).dll.a
    SHARED_FLAG    := -shared -Wl,--out-implib,$(IMPLIB)
    SHARED_DEFS    := -DTMDB_BUILDING_SHARED
    BOOST_LIBS     ?= -Wl,-Bstatic $(RAW_BOOST_LIBS) -Wl,-Bdynamic
    SYS_LIBS       := -lws2_32 -lcrypt32 -lbcrypt
    PLATFORM_FLAGS := -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Wa,-mbig-obj
else ifeq ($(PLATFORM),macos)
    STATIC_LIB     := $(OUT_LIB_DIR)/lib$(LIB_NAME).a
    SHARED_LIB     := $(OUT_LIB_DIR)/lib$(LIB_NAME).dylib
    SHARED_FLAG    := -dynamiclib
    BOOST_LIBS     ?= $(RAW_BOOST_LIBS)
    SYS_LIBS       := -lpthread -framework Security -framework CoreFoundation
    PLATFORM_FLAGS := -fPIC
else
    STATIC_LIB     := $(OUT_LIB_DIR)/lib$(LIB_NAME).a
    SHARED_LIB     := $(OUT_LIB_DIR)/lib$(LIB_NAME).so
    SHARED_FLAG    := -shared
    BOOST_LIBS     ?= $(RAW_BOOST_LIBS)
    SYS_LIBS       := -lpthread
    PLATFORM_FLAGS := -fPIC -fvisibility=hidden
    TEST_RPATH     := -Wl,-rpath,'$$ORIGIN/../$(OUT_LIB_DIR)'
endif

ALL_CXXFLAGS := $(CXXFLAGS) $(PLATFORM_FLAGS) $(PROJECT_DEFS)
INCLUDES     := -I$(PROJ_INC_DIR) -I$(PROJ_SRC_DIR) \
                -I$(PROJ_DEPS_DIR)/hutils/include -I$(PROJ_DEPS_DIR)/httpclient/include \
                $(addprefix -I,$(BOOST_DIR) $(OPENSSL_DIR))
LIB_PATHS    := $(addprefix -L,$(BOOST_LIB_DIR) $(OPENSSL_LIB_DIR))
LDLIBS       := $(LIB_PATHS) $(BOOST_LIBS) $(CUSTOM_LIBS) $(SHARED_LIBS) $(SYS_LIBS)

# ==============================================================================
# Sources & Build Rules
# ==============================================================================

LIB_SRCS := $(PROJ_SRC_DIR)/tmdbpoolexecutor.cpp \
            $(PROJ_SRC_DIR)/tmdbmapinvoke.cpp \
            $(PROJ_DEPS_DIR)/httpclient/src/httpclient.cpp

UNIT_SRCS := $(PROJ_TEST_DIR)/unit/unittest.cpp $(PROJ_SRC_DIR)/tmdbmapinvoke.cpp
INT_SRCS  := $(PROJ_TEST_DIR)/integration/inttest.cpp

PUBLIC_HEADERS := $(wildcard $(PROJ_INC_DIR)/*.h) $(wildcard $(PROJ_INC_DIR)/*.hpp) \
                  $(PROJ_DEPS_DIR)/hutils/include/exerrdef.hpp

STATIC_OBJS := $(patsubst %.cpp,$(OUT_BUILD_DIR)/static/%.o,$(LIB_SRCS))
SHARED_OBJS := $(patsubst %.cpp,$(OUT_BUILD_DIR)/shared/%.o,$(LIB_SRCS))

UNIT_BIN := $(OUT_BIN_DIR)/unittest$(EXT_EXE)
INT_BIN  := $(OUT_BIN_DIR)/inttest$(EXT_EXE)

.PHONY: lib all static shared tests check install uninstall clean help

lib: static shared

all: lib tests

static: $(STATIC_LIB)

shared: $(SHARED_LIB)

tests: $(UNIT_BIN) $(INT_BIN)

check: $(UNIT_BIN)
	./$(UNIT_BIN)

$(STATIC_LIB): $(STATIC_OBJS)
	@mkdir -p $(OUT_LIB_DIR)
	$(AR) rcs $@ $^

$(SHARED_LIB): $(SHARED_OBJS)
	@mkdir -p $(OUT_LIB_DIR)
	$(CXX) $(SHARED_FLAG) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(OUT_BUILD_DIR)/static/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(ALL_CXXFLAGS) -DTMDB_STATIC_DEFINE $(INCLUDES) -c $< -o $@

$(OUT_BUILD_DIR)/shared/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(ALL_CXXFLAGS) $(SHARED_DEFS) $(INCLUDES) -c $< -o $@

$(UNIT_BIN): $(UNIT_SRCS) $(SHARED_LIB)
	@mkdir -p $(OUT_BIN_DIR)
	$(CXX) $(ALL_CXXFLAGS) $(INCLUDES) -I$(PROJ_TEST_DIR)/unit $(UNIT_SRCS) $(LDFLAGS) $(TEST_RPATH) -L$(OUT_LIB_DIR) -l$(LIB_NAME) $(LDLIBS) -o $@

$(INT_BIN): $(INT_SRCS) $(SHARED_LIB)
	@mkdir -p $(OUT_BIN_DIR)
	$(CXX) $(ALL_CXXFLAGS) $(INCLUDES) $(INT_SRCS) $(LDFLAGS) $(TEST_RPATH) -L$(OUT_LIB_DIR) -l$(LIB_NAME) $(LDLIBS) -o $@

install: lib
	@mkdir -p $(PREFIX)/include/$(PROJECT_NAME) $(PREFIX)/lib
	cp -f $(PUBLIC_HEADERS) $(PREFIX)/include/$(PROJECT_NAME)/
	cp -f $(STATIC_LIB) $(SHARED_LIB) $(PREFIX)/lib/
ifeq ($(PLATFORM),windows)
	cp -f $(IMPLIB) $(PREFIX)/lib/
endif

uninstall:
	rm -rf $(PREFIX)/include/$(PROJECT_NAME)
	rm -f $(PREFIX)/lib/$(notdir $(STATIC_LIB)) $(PREFIX)/lib/$(notdir $(SHARED_LIB))
ifeq ($(PLATFORM),windows)
	rm -f $(PREFIX)/lib/$(notdir $(IMPLIB))
endif

clean:
	rm -rf $(OUT_BUILD_DIR) $(OUT_LIB_DIR) $(OUT_BIN_DIR)

help:
	@echo "$(PROJECT_NAME) - Build Targets:"
	@echo "  make              - Build static and shared libraries (default)"
	@echo "  make all          - Build libraries and unit/integration tests"
	@echo "  make static       - Build static library only"
	@echo "  make shared       - Build shared library only"
	@echo "  make tests        - Build unit and integration test binaries"
	@echo "  make check        - Build and run offline unit tests"
	@echo "  make install      - Install headers and libraries to PREFIX (default: /usr/local)"
	@echo "  make uninstall    - Remove installed files from PREFIX"
	@echo "  make clean        - Remove build/, lib/ and bin/ directories"
	@echo ""
	@echo "Optional Variables (override via CLI):"
	@echo "  DEBUG=1           - Enable debug build (-O0 -g and debug library suffixes)"
	@echo "  CXX=<compiler>    - C++ compiler (default: g++)"
	@echo "  CXXFLAGS=<flags>  - Compiler flags"
	@echo "  BOOST_VERSION=<v> - Boost version suffix (e.g. 1_82)"
	@echo "  BOOST_DIR=<path>  - Path to Boost headers"
	@echo "  BOOST_LIB_DIR=<p> - Path to Boost compiled libraries"
	@echo "  GCC_VERSION=<v>   - GCC version tag for Boost versioned libs (e.g. 13)"
	@echo "  OPENSSL_DIR=<dir> - Path to OpenSSL headers"
	@echo "  OPENSSL_LIB_DIR=p - Path to OpenSSL libraries"
	@echo "  PREFIX=<path>     - Installation directory (default: /usr/local)"
