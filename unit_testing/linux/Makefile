# OurCraft Linux Driver Verification Testing Suite
# Makefile for building and running all tests

# Compiler settings
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
INCLUDES = -I./common -I/usr/include/assimp
LIBS = -lGL -lGLU -lglfw -lX11 -lasound -ldl -lassimp -lpthread

# Directories
COMMON_DIR = common
CRITICAL_DIR = critical
GRAPHICS_DIR = graphics
AUDIO_DIR = audio
SYSTEM_DIR = system
INTEGRATION_DIR = integration
BUILD_DIR = build

# Common source files
COMMON_SOURCES = $(COMMON_DIR)/test_framework.cpp $(COMMON_DIR)/system_info.cpp
COMMON_OBJECTS = $(COMMON_SOURCES:%.cpp=$(BUILD_DIR)/%.o)

# Test executables
CRITICAL_TESTS = $(BUILD_DIR)/resource_path_test $(BUILD_DIR)/shader_loading_test $(BUILD_DIR)/texture_loading_test $(BUILD_DIR)/bindless_test
GRAPHICS_TESTS = $(BUILD_DIR)/opengl_test $(BUILD_DIR)/glfw_test $(BUILD_DIR)/assimp_test
AUDIO_TESTS = $(BUILD_DIR)/alsa_test $(BUILD_DIR)/raudio_test
SYSTEM_TESTS = $(BUILD_DIR)/x11_test $(BUILD_DIR)/avx2_test $(BUILD_DIR)/memory_test

ALL_TESTS = $(CRITICAL_TESTS) $(GRAPHICS_TESTS) $(AUDIO_TESTS) $(SYSTEM_TESTS)

# Default target
.PHONY: all
all: $(ALL_TESTS)

# Create build directories
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)/$(COMMON_DIR) $(BUILD_DIR)/$(CRITICAL_DIR) $(BUILD_DIR)/$(GRAPHICS_DIR) $(BUILD_DIR)/$(AUDIO_DIR) $(BUILD_DIR)/$(SYSTEM_DIR)

# Compile common objects
$(BUILD_DIR)/$(COMMON_DIR)/%.o: $(COMMON_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Critical tests
$(BUILD_DIR)/resource_path_test: $(CRITICAL_DIR)/resource_path_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/shader_loading_test: $(CRITICAL_DIR)/shader_loading_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/texture_loading_test: $(CRITICAL_DIR)/texture_loading_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/bindless_test: $(CRITICAL_DIR)/bindless_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

# Graphics tests
$(BUILD_DIR)/opengl_test: $(GRAPHICS_DIR)/opengl_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/glfw_test: $(GRAPHICS_DIR)/glfw_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/assimp_test: $(GRAPHICS_DIR)/assimp_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

# Audio tests
$(BUILD_DIR)/alsa_test: $(AUDIO_DIR)/alsa_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/raudio_test: $(AUDIO_DIR)/raudio_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

# System tests (placeholder - will be implemented)
$(BUILD_DIR)/x11_test: $(SYSTEM_DIR)/x11_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -lX11 -lXrandr -lXinerama -o $@

$(BUILD_DIR)/avx2_test: $(SYSTEM_DIR)/avx2_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -mavx2 $< $(COMMON_OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/memory_test: $(SYSTEM_DIR)/memory_test.cpp $(COMMON_OBJECTS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(COMMON_OBJECTS) $(LIBS) -o $@

# Run individual test categories
.PHONY: critical graphics audio system
critical: $(CRITICAL_TESTS)
	@echo "Running critical tests..."
	@for test in $(CRITICAL_TESTS); do \
		echo ""; \
		echo "═══════════════════════════════════════════════════════════════"; \
		echo "Running $$test"; \
		echo "═══════════════════════════════════════════════════════════════"; \
		$$test || true; \
	done

graphics: $(GRAPHICS_TESTS)
	@echo "Running graphics tests..."
	@for test in $(GRAPHICS_TESTS); do \
		echo ""; \
		echo "═══════════════════════════════════════════════════════════════"; \
		echo "Running $$test"; \
		echo "═══════════════════════════════════════════════════════════════"; \
		$$test || true; \
	done

audio: $(AUDIO_TESTS)
	@echo "Running audio tests..."
	@for test in $(AUDIO_TESTS); do \
		echo ""; \
		echo "═══════════════════════════════════════════════════════════════"; \
		echo "Running $$test"; \
		echo "═══════════════════════════════════════════════════════════════"; \
		$$test || true; \
	done

system: $(SYSTEM_TESTS)
	@echo "Running system tests..."
	@for test in $(SYSTEM_TESTS); do \
		echo ""; \
		echo "═══════════════════════════════════════════════════════════════"; \
		echo "Running $$test"; \
		echo "═══════════════════════════════════════════════════════════════"; \
		$$test || true; \
	done

# Run all tests
.PHONY: test
test: $(ALL_TESTS)
	@echo "Running complete OurCraft Linux driver verification test suite..."
	@echo ""
	@echo "██████╗ ██╗   ██╗██████╗  ██████╗██████╗  █████╗ ███████╗████████╗"
	@echo "██╔══██╗██║   ██║██╔══██╗██╔════╝██╔══██╗██╔══██╗██╔════╝╚══██╔══╝"
	@echo "██║  ██║██║   ██║██████╔╝██║     ██████╔╝███████║█████╗     ██║   "
	@echo "██║  ██║██║   ██║██╔══██╗██║     ██╔══██╗██╔══██║██╔══╝     ██║   "
	@echo "██████╔╝╚██████╔╝██║  ██║╚██████╗██║  ██║██║  ██║██║        ██║   "
	@echo "╚═════╝  ╚═════╝ ╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝╚═╝  ╚═╝╚═╝        ╚═╝   "
	@echo ""
	@echo "Linux Driver & Dependency Verification Test Suite"
	@echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
	@echo ""
	@$(MAKE) critical
	@$(MAKE) graphics
	@$(MAKE) audio
	@$(MAKE) system

# Quick test - just run critical tests to diagnose segfault
.PHONY: quick
quick: $(CRITICAL_TESTS)
	@echo "Running quick diagnostic tests for segfault..."
	@$(MAKE) critical

# Install dependencies (Ubuntu/Debian)
.PHONY: install-deps
install-deps:
	@echo "Installing required development packages..."
	sudo apt update
	sudo apt install -y \
		build-essential \
		libgl1-mesa-dev \
		libglu1-mesa-dev \
		libglfw3-dev \
		libasound2-dev \
		libassimp-dev \
		libx11-dev \
		libxrandr-dev \
		libxinerama-dev \
		mesa-utils \
		alsa-utils

# Check system dependencies
.PHONY: check-deps
check-deps:
	@echo "Checking system dependencies..."
	@echo -n "g++ compiler: "; which g++ || echo "❌ MISSING"
	@echo -n "OpenGL headers: "; [ -f /usr/include/GL/gl.h ] && echo "✅ FOUND" || echo "❌ MISSING"
	@echo -n "GLFW headers: "; [ -f /usr/include/GLFW/glfw3.h ] && echo "✅ FOUND" || echo "❌ MISSING"
	@echo -n "ALSA headers: "; [ -f /usr/include/alsa/asoundlib.h ] && echo "✅ FOUND" || echo "❌ MISSING"
	@echo -n "Assimp headers: "; [ -f /usr/include/assimp/Importer.hpp ] && echo "✅ FOUND" || echo "❌ MISSING"

# Clean build artifacts
.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)

# Help target
.PHONY: help
help:
	@echo "OurCraft Linux Testing Suite"
	@echo "============================"
	@echo ""
	@echo "Targets:"
	@echo "  all           - Build all tests"
	@echo "  test          - Run complete test suite"
	@echo "  quick         - Run only critical tests (for segfault diagnosis)"
	@echo "  critical      - Run critical tests (resource paths, shaders, textures)"
	@echo "  graphics      - Run graphics tests (OpenGL, GLFW, Assimp)"
	@echo "  audio         - Run audio tests (ALSA, raudio)"
	@echo "  system        - Run system tests (X11, AVX2, memory)"
	@echo "  install-deps  - Install required Ubuntu/Debian packages"
	@echo "  check-deps    - Check if dependencies are installed"
	@echo "  clean         - Remove build artifacts"
	@echo "  help          - Show this help message"
	@echo ""
	@echo "Usage Examples:"
	@echo "  make install-deps    # Install required packages first"
	@echo "  make quick          # Quick segfault diagnosis"
	@echo "  make test           # Full system validation"
	@echo "  make critical       # Test critical issues only"

# Show build status
.PHONY: status
status:
	@echo "Build Status:"
	@echo "============="
	@for test in $(ALL_TESTS); do \
		if [ -f $$test ]; then \
			echo "✅ $$test"; \
		else \
			echo "❌ $$test"; \
		fi \
	done