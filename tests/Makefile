
# ==============================================================================
# HUTILS Library - Multiplatform Makefile (Linux / macOS / Windows MinGW, URCT64, CYGWIN)
# ==============================================================================

CXX       ?= g++
STD       ?= -std=c++17
CXXFLAGS  ?= -Wall -Wextra -pedantic -O2

ANSIUTILS_PRJCT = unittest_ansistrutils
EXERRDEF_PRJCT  = unittest_exerrdef
JSONUTILS_PRJCT = unittest_jsonutils

INC_DIR   ?= ../include
BOOST_INC ?=

INCLUDES  := -I$(INC_DIR)
ifneq ($(strip $(BOOST_INC)),)
    INCLUDES += -I$(BOOST_INC)
endif

# Platform detection
UNAME_S := $(shell uname -s 2>/dev/null)
ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)))
    EXT := .exe
    ifneq (,$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)))
        CXXFLAGS += -D_DEFAULT_SOURCE
    endif
else ifeq ($(OS),Windows_NT)
    EXT := .exe
else
    EXT :=
endif

BIN_DIR  := bin
BIN_STR  := $(BIN_DIR)/$(ANSIUTILS_PRJCT)$(EXT)
BIN_ERR  := $(BIN_DIR)/$(EXERRDEF_PRJCT)$(EXT)
BIN_JSON := $(BIN_DIR)/$(JSONUTILS_PRJCT)$(EXT)
TARGETS  := $(BIN_STR) $(BIN_ERR) $(BIN_JSON)

.PHONY: all build clean help

# Default target: compile & execute all tests (3 tests)
all: build
	@echo "--- Ejecutando $(BIN_STR) ---"
	./$(BIN_STR)
	@echo ""
	@echo "--- Ejecutando $(BIN_ERR) ---"
	./$(BIN_ERR)
	@echo ""
	@echo "--- Ejecutando $(BIN_JSON) ---"
	./$(BIN_JSON)

build: $(TARGETS)

$(BIN_STR): $(ANSIUTILS_PRJCT).cpp | $(BIN_DIR)
	$(CXX) $(STD) $(CXXFLAGS) $(INCLUDES) $< -o $@

$(BIN_ERR): $(EXERRDEF_PRJCT).cpp | $(BIN_DIR)
	$(CXX) $(STD) $(CXXFLAGS) $(INCLUDES) $< -o $@

$(BIN_JSON): $(JSONUTILS_PRJCT).cpp | $(BIN_DIR)
	$(CXX) $(STD) $(CXXFLAGS) -DHUTILS_JSON_HEADER_ONLY $(INCLUDES) $< -o $@
    
$(BIN_DIR):
	@mkdir -p $@

clean:
	rm -rf $(BIN_DIR)

help:
	@echo "Usage: make [target] [OPTIONS]"
	@echo ""
	@echo "Targets:"
	@echo "  (default)  Compile and run all tests"
	@echo "  build      Only compile the tests without running them"
	@echo "  clean      Remove generated executables"
	@echo "  help       Show this help message"
	@echo ""
	@echo "Options:"
	@echo "  BOOST_INC  Boost include path (e.g. make BOOST_INC=/opt/boost)"
	@echo "  INC_DIR    hutils headers path (default: ../include)"
	@echo "  CXX        C++ compiler (default: g++)"
	@echo "  STD        C++ standard (default: -std=c++17)"

