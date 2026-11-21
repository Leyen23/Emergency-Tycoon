CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Iinclude

BUILD_DIR := out
SFML_USER_ROOT := $(HOME)/.local/usr
SFML_ROOT ?= $(if $(wildcard $(SFML_USER_ROOT)/include/SFML/Graphics.hpp),$(SFML_USER_ROOT),/usr)
WITH_SFML ?= $(if $(wildcard $(SFML_ROOT)/include/SFML/Graphics.hpp),1,0)
MULTIARCH := $(shell $(CXX) -print-multiarch)

ifeq ($(WITH_SFML),1)
BUILD_FLAVOR := sfml
GAME_SRCS := $(wildcard src/game/*.cpp)
CXXFLAGS += -DEM_TYCOON_WITH_SFML=1 -I$(SFML_ROOT)/include
SFML_AUDIO_SHARED := $(wildcard $(SFML_ROOT)/lib/$(MULTIARCH)/libsfml-audio.so.3.0)
ifneq ($(SFML_AUDIO_SHARED),)
CXXFLAGS += -DEM_TYCOON_WITH_AUDIO=1
SFML_AUDIO_LIB := -lsfml-audio
endif
SFML_LIBS := -L$(SFML_ROOT)/lib/$(MULTIARCH) -Wl,--disable-new-dtags -Wl,-rpath,$(SFML_ROOT)/lib/$(MULTIARCH) -lsfml-graphics -lsfml-window $(SFML_AUDIO_LIB) -lsfml-system
else
BUILD_FLAVOR := terminal
GAME_SRCS := $(filter-out src/game/GraphicalApp.cpp,$(wildcard src/game/*.cpp))
SFML_LIBS :=
endif

OBJ_DIR := $(BUILD_DIR)/obj-$(BUILD_FLAVOR)
CORE_SRCS := $(wildcard src/core/*.cpp)
SIM_SRCS := $(wildcard src/simulation/*.cpp)
APP_SRCS := $(CORE_SRCS) $(SIM_SRCS) $(GAME_SRCS)
APP_OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(APP_SRCS))
APP := $(BUILD_DIR)/emergency_tycoon
TESTS := $(BUILD_DIR)/emergency_tycoon_tests
SANITIZED_TESTS := $(BUILD_DIR)/emergency_tycoon_tests_sanitized
TEST_SRCS := $(CORE_SRCS) $(SIM_SRCS) tests/SimulationTests.cpp
SANITIZE_FLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer -D_GLIBCXX_ASSERTIONS

.PHONY: all run test sanitize clean

all: $(APP)

run: $(APP)
	./$(APP)

$(APP): $(APP_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(SFML_LIBS)

$(OBJ_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TESTS): $(TEST_SRCS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(TESTS)
	./$(TESTS)

$(SANITIZED_TESTS): $(TEST_SRCS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SANITIZE_FLAGS) $^ -o $@

sanitize: $(SANITIZED_TESTS)
	ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1 ./$(SANITIZED_TESTS)

clean:
	rm -rf $(BUILD_DIR)

-include $(APP_OBJS:.o=.d)
