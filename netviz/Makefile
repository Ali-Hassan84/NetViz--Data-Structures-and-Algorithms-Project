CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Isrc

ifeq ($(OS),Windows_NT)
  PLATFORM := windows
  EXE := .exe
  GFX := -lraylib -lopengl32 -lgdi32 -lwinmm
else
  PLATFORM := $(shell uname -s)
  ifeq ($(PLATFORM),Darwin)
    BREW_PREFIX := $(firstword $(wildcard /opt/homebrew /usr/local))
    RAYLIB_INC ?= $(BREW_PREFIX)/include
    RAYLIB_LIB ?= $(BREW_PREFIX)/lib
    GFX := -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
  else
    GFX := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
  endif
endif
ifdef RAYLIB_LIB
  LIBDIR := -L$(RAYLIB_LIB)
endif

# the terminal tools and tests run without raylib
BUILD := build/$(PLATFORM)
CORE := $(wildcard src/algorithms/*/*.cpp src/data_structures/*.cpp src/datasets/*.cpp src/geometry/*.cpp)
APP := $(wildcard src/app/*.cpp)
WINDOW := src/main.cpp $(wildcard src/raylib/*/*.cpp)
TESTS := $(wildcard tests/*.cpp)
TOOLS := $(wildcard tools/*.cpp)

objects = $(patsubst %.cpp,$(BUILD)/%.o,$(1))
CORE_OBJ := $(call objects,$(CORE))
APP_OBJ := $(call objects,$(APP))
WINDOW_OBJ := $(call objects,$(WINDOW))
TEST_OBJ := $(call objects,$(TESTS))
TOOL_OBJ := $(call objects,$(TOOLS))

.PHONY: all run demo test bench gen asan clean
all: netviz$(EXE)

netviz$(EXE): $(CORE_OBJ) $(APP_OBJ) $(WINDOW_OBJ)
	$(CXX) $^ -o $@ $(LIBDIR) $(GFX)

netviz_report$(EXE): $(CORE_OBJ) $(APP_OBJ) $(BUILD)/tools/report.o
	$(CXX) $^ -o $@

netviz_tests$(EXE): $(CORE_OBJ) $(APP_OBJ) $(TEST_OBJ)
	$(CXX) $^ -o $@

netviz_bench$(EXE): $(CORE_OBJ) $(BUILD)/tools/benchmark.o
	$(CXX) $^ -o $@

netviz_gen$(EXE): $(CORE_OBJ) $(BUILD)/tools/gen_dataset.o
	$(CXX) $^ -o $@

run: netviz$(EXE)
	./netviz$(EXE)

demo: netviz_report$(EXE)
	./netviz_report$(EXE) data/backbone.txt London Singapore Warsaw
	./netviz_report$(EXE) data/campus.txt Library Clinic Core
	./netviz_report$(EXE) data/hospital.txt ICU Archive Gateway

test: netviz_tests$(EXE)
	./netviz_tests$(EXE)

bench: netviz_bench$(EXE)
	./netviz_bench$(EXE)

gen: netviz_gen$(EXE)

asan:
	$(CXX) $(CPPFLAGS) -std=c++17 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer \
	  $(CORE) $(APP) $(TESTS) -o netviz_tests_asan$(EXE)
	./netviz_tests_asan$(EXE)

# windows cmd and posix shells use different folder commands
BINARIES := $(addsuffix $(EXE),netviz netviz_tests netviz_bench netviz_gen netviz_report netviz_tests_asan)
ifeq ($(strip $(shell echo $$0)),$$0)
  MKDIR_DIR = if not exist "$(subst /,\,$(patsubst %/,%,$(1)))" mkdir "$(subst /,\,$(patsubst %/,%,$(1)))"
  RM_CLEAN = if exist "$(BUILD)" rmdir /s /q "$(BUILD)" & del /f /q $(BINARIES) 2>nul & exit /b 0
else
  MKDIR_DIR = mkdir -p $(1)
  RM_CLEAN = rm -rf $(BUILD) $(BINARIES) netviz_tests_asan.dSYM
endif

ifdef RAYLIB_INC
  $(WINDOW_OBJ): CPPFLAGS += -isystem $(RAYLIB_INC)
endif

$(BUILD)/%.o: %.cpp
	@$(call MKDIR_DIR,$(dir $@))
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(patsubst %.o,%.d,$(CORE_OBJ) $(APP_OBJ) $(WINDOW_OBJ) $(TEST_OBJ) $(TOOL_OBJ))

clean:
	$(RM_CLEAN)
