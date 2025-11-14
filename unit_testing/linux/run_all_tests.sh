#!/bin/bash
# OurCraft Linux Driver Verification - Master Test Runner
# This script runs the complete test suite and generates a comprehensive report

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
MAGENTA='\033[0;35m'
CYAN='\033[0;36m'
WHITE='\033[1;37m'
NC='\033[0m' # No Color

# Test result tracking
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0
WARNING_TESTS=0
SKIPPED_TESTS=0

# Test log file
LOG_FILE="ourcraft_test_results_$(date +%Y%m%d_%H%M%S).log"
SUMMARY_FILE="ourcraft_test_summary_$(date +%Y%m%d_%H%M%S).txt"

# Function to print colored output and log
log_and_print() {
    echo -e "$1" | tee -a "$LOG_FILE"
}

# Function to print header
print_header() {
    clear
    log_and_print "${BLUE}┌──────────────────────────────────────────────────────────────────────┐${NC}"
    log_and_print "${BLUE}│                    OURCRAFT LINUX TEST SUITE                        │${NC}"
    log_and_print "${BLUE}│                  Driver & Dependency Verification                   │${NC}"
    log_and_print "${BLUE}│                                                                      │${NC}"
    log_and_print "${BLUE}│  This suite will diagnose the segfault and verify system readiness  │${NC}"
    log_and_print "${BLUE}└──────────────────────────────────────────────────────────────────────┘${NC}"
    log_and_print ""
    log_and_print "${CYAN}Test started at: $(date)${NC}"
    log_and_print "${CYAN}Working directory: $(pwd)${NC}"
    log_and_print "${CYAN}System: $(uname -a)${NC}"
    log_and_print ""
}

# Function to run a single test and track results
run_test() {
    local test_name="$1"
    local test_executable="$2"
    local category="$3"

    TOTAL_TESTS=$((TOTAL_TESTS + 1))

    log_and_print "${WHITE}═══════════════════════════════════════════════════════════════${NC}"
    log_and_print "${WHITE}Running Test: $test_name${NC}"
    log_and_print "${WHITE}Category: $category${NC}"
    log_and_print "${WHITE}═══════════════════════════════════════════════════════════════${NC}"

    if [ ! -f "$test_executable" ]; then
        log_and_print "${RED}❌ TEST EXECUTABLE NOT FOUND: $test_executable${NC}"
        log_and_print "${YELLOW}Run 'make all' to build all tests first${NC}"
        FAILED_TESTS=$((FAILED_TESTS + 1))
        return 1
    fi

    # Run the test and capture exit code
    local start_time=$(date +%s.%N)
    if "$test_executable" >> "$LOG_FILE" 2>&1; then
        local end_time=$(date +%s.%N)
        local duration=$(echo "$end_time - $start_time" | bc)
        log_and_print "${GREEN}✅ TEST PASSED: $test_name (${duration}s)${NC}"
        PASSED_TESTS=$((PASSED_TESTS + 1))
        return 0
    else
        local exit_code=$?
        local end_time=$(date +%s.%N)
        local duration=$(echo "$end_time - $start_time" | bc)

        case $exit_code in
            1)
                log_and_print "${RED}❌ TEST FAILED: $test_name (${duration}s)${NC}"
                FAILED_TESTS=$((FAILED_TESTS + 1))
                ;;
            2)
                log_and_print "${YELLOW}⚠️  TEST WARNING: $test_name (${duration}s)${NC}"
                WARNING_TESTS=$((WARNING_TESTS + 1))
                ;;
            *)
                log_and_print "${CYAN}⏭️  TEST SKIPPED: $test_name (${duration}s)${NC}"
                SKIPPED_TESTS=$((SKIPPED_TESTS + 1))
                ;;
        esac
        return $exit_code
    fi
}

# Function to check dependencies
check_dependencies() {
    log_and_print "${MAGENTA}Checking build dependencies...${NC}"

    local deps_ok=true

    # Check if make is available
    if ! command -v make >/dev/null; then
        log_and_print "${RED}❌ make not found - install build-essential${NC}"
        deps_ok=false
    fi

    # Check if g++ is available
    if ! command -v g++ >/dev/null; then
        log_and_print "${RED}❌ g++ not found - install build-essential${NC}"
        deps_ok=false
    fi

    # Check for required headers
    local required_headers=(
        "/usr/include/GL/gl.h"
        "/usr/include/GLFW/glfw3.h"
        "/usr/include/alsa/asoundlib.h"
    )

    for header in "${required_headers[@]}"; do
        if [ ! -f "$header" ]; then
            log_and_print "${YELLOW}⚠️  Missing header: $header${NC}"
        fi
    done

    if [ "$deps_ok" = true ]; then
        log_and_print "${GREEN}✅ Basic dependencies appear to be installed${NC}"
    else
        log_and_print "${RED}❌ Missing critical dependencies${NC}"
        log_and_print "${YELLOW}Run: make install-deps${NC}"
        return 1
    fi

    log_and_print ""
}

# Function to build tests
build_tests() {
    log_and_print "${MAGENTA}Building test suite...${NC}"

    if make all >> "$LOG_FILE" 2>&1; then
        log_and_print "${GREEN}✅ Test suite built successfully${NC}"
    else
        log_and_print "${RED}❌ Test suite build failed${NC}"
        log_and_print "${YELLOW}Check the log file for details: $LOG_FILE${NC}"
        return 1
    fi

    log_and_print ""
}

# Function to run test categories
run_test_suite() {
    log_and_print "${MAGENTA}Starting comprehensive test execution...${NC}"
    log_and_print ""

    # Phase 1: Critical tests (segfault diagnosis)
    log_and_print "${RED}🔴 PHASE 1: CRITICAL TESTS (Segfault Diagnosis)${NC}"
    log_and_print "These tests directly address the segfault issue"
    log_and_print ""

    run_test "Resource Path Validation" "build/resource_path_test" "critical"
    run_test "Shader Loading Test" "build/shader_loading_test" "critical"
    run_test "Texture Loading Test" "build/texture_loading_test" "critical"
    run_test "Bindless Texture Test" "build/bindless_test" "critical"

    # Phase 2: Graphics system validation
    log_and_print ""
    log_and_print "${BLUE}🔵 PHASE 2: GRAPHICS SYSTEM VALIDATION${NC}"
    log_and_print "Testing OpenGL drivers and graphics subsystem"
    log_and_print ""

    run_test "OpenGL Driver Test" "build/opengl_test" "graphics"
    run_test "GLFW Window System Test" "build/glfw_test" "graphics"
    run_test "Assimp 3D Model Loading Test" "build/assimp_test" "graphics"

    # Phase 3: Audio system validation
    log_and_print ""
    log_and_print "${GREEN}🟢 PHASE 3: AUDIO SYSTEM VALIDATION${NC}"
    log_and_print "Testing audio drivers and sound subsystem"
    log_and_print ""

    run_test "ALSA Audio System Test" "build/alsa_test" "audio"
    run_test "raudio Backend Test" "build/raudio_test" "audio"

    # Phase 4: System validation (if implemented)
    log_and_print ""
    log_and_print "${YELLOW}🟡 PHASE 4: SYSTEM VALIDATION${NC}"
    log_and_print "Testing system-level requirements"
    log_and_print ""

    # Note: These tests may not exist yet
    if [ -f "build/x11_test" ]; then
        run_test "X11 Windowing System Test" "build/x11_test" "system"
    else
        log_and_print "${CYAN}⏭️  X11 test not implemented yet${NC}"
    fi

    if [ -f "build/avx2_test" ]; then
        run_test "AVX2 Instruction Set Test" "build/avx2_test" "system"
    else
        log_and_print "${CYAN}⏭️  AVX2 test not implemented yet${NC}"
    fi

    if [ -f "build/memory_test" ]; then
        run_test "Memory Allocation Test" "build/memory_test" "system"
    else
        log_and_print "${CYAN}⏭️  Memory test not implemented yet${NC}"
    fi
}

# Function to generate final report
generate_report() {
    log_and_print ""
    log_and_print "${WHITE}████████████████████████████████████████████████████████████████${NC}"
    log_and_print "${WHITE}                        FINAL REPORT                             ${NC}"
    log_and_print "${WHITE}████████████████████████████████████████████████████████████████${NC}"
    log_and_print ""

    # Test statistics
    log_and_print "${CYAN}TEST STATISTICS:${NC}"
    log_and_print "───────────────"
    log_and_print "Total Tests: $TOTAL_TESTS"
    log_and_print "${GREEN}Passed: $PASSED_TESTS${NC}"
    log_and_print "${RED}Failed: $FAILED_TESTS${NC}"
    log_and_print "${YELLOW}Warnings: $WARNING_TESTS${NC}"
    log_and_print "${CYAN}Skipped: $SKIPPED_TESTS${NC}"
    log_and_print ""

    # Overall assessment
    if [ $FAILED_TESTS -eq 0 ]; then
        if [ $WARNING_TESTS -eq 0 ]; then
            log_and_print "${GREEN}🎉 ALL SYSTEMS GO!${NC}"
            log_and_print "${GREEN}Your system appears ready to run OurCraft without segfaults${NC}"
        else
            log_and_print "${YELLOW}⚠️  SYSTEM READY WITH WARNINGS${NC}"
            log_and_print "${YELLOW}OurCraft should run but may have minor issues${NC}"
        fi
    else
        log_and_print "${RED}❌ CRITICAL ISSUES DETECTED${NC}"
        log_and_print "${RED}OurCraft will likely segfault - fixes required${NC}"

        # Generate specific recommendations
        log_and_print ""
        log_and_print "${YELLOW}RECOMMENDED IMMEDIATE ACTIONS:${NC}"
        log_and_print "1. Review failed tests in the log file: $LOG_FILE"
        log_and_print "2. Focus on fixing CRITICAL phase tests first"
        log_and_print "3. Install missing drivers/packages as recommended"
        log_and_print "4. Re-run tests after fixes: ./run_all_tests.sh"
    fi

    log_and_print ""
    log_and_print "${CYAN}FILES GENERATED:${NC}"
    log_and_print "Full log: $LOG_FILE"
    log_and_print "Summary: $SUMMARY_FILE"
    log_and_print ""

    # Generate summary file
    cat > "$SUMMARY_FILE" << EOF
OurCraft Linux Testing Suite - Summary Report
=============================================

Test Date: $(date)
System: $(uname -a)

RESULTS:
- Total Tests: $TOTAL_TESTS
- Passed: $PASSED_TESTS
- Failed: $FAILED_TESTS
- Warnings: $WARNING_TESTS
- Skipped: $SKIPPED_TESTS

OVERALL STATUS:
EOF

    if [ $FAILED_TESTS -eq 0 ]; then
        if [ $WARNING_TESTS -eq 0 ]; then
            echo "✅ READY - System should run OurCraft without issues" >> "$SUMMARY_FILE"
        else
            echo "⚠️  READY WITH WARNINGS - Minor issues possible" >> "$SUMMARY_FILE"
        fi
    else
        echo "❌ NOT READY - Critical fixes required before running OurCraft" >> "$SUMMARY_FILE"
    fi

    echo "" >> "$SUMMARY_FILE"
    echo "For detailed information, see: $LOG_FILE" >> "$SUMMARY_FILE"
}

# Main execution flow
main() {
    # Check if bc is available for duration calculations
    if ! command -v bc >/dev/null; then
        echo "Installing bc for duration calculations..."
        sudo apt update && sudo apt install -y bc
    fi

    print_header

    # Initialize log file
    echo "OurCraft Linux Testing Suite - Detailed Log" > "$LOG_FILE"
    echo "=============================================" >> "$LOG_FILE"
    echo "Started at: $(date)" >> "$LOG_FILE"
    echo "" >> "$LOG_FILE"

    check_dependencies || exit 1
    build_tests || exit 1
    run_test_suite
    generate_report

    log_and_print "${CYAN}Testing complete! Check $SUMMARY_FILE for a quick overview.${NC}"

    # Return appropriate exit code
    if [ $FAILED_TESTS -gt 0 ]; then
        exit 1
    elif [ $WARNING_TESTS -gt 0 ]; then
        exit 2
    else
        exit 0
    fi
}

# Handle command line arguments
case "${1:-full}" in
    "full")
        main
        ;;
    "quick")
        print_header
        check_dependencies || exit 1
        build_tests || exit 1
        log_and_print "${RED}Running QUICK DIAGNOSTIC (Critical tests only)${NC}"
        log_and_print ""
        run_test "Resource Path Validation" "build/resource_path_test" "critical"
        run_test "Shader Loading Test" "build/shader_loading_test" "critical"
        run_test "Texture Loading Test" "build/texture_loading_test" "critical"
        run_test "Bindless Texture Test" "build/bindless_test" "critical"
        generate_report
        ;;
    "help")
        echo "OurCraft Linux Testing Suite Runner"
        echo "Usage: $0 [full|quick|help]"
        echo ""
        echo "  full   - Run complete test suite (default)"
        echo "  quick  - Run only critical tests for segfault diagnosis"
        echo "  help   - Show this help message"
        ;;
    *)
        echo "Unknown option: $1"
        echo "Use '$0 help' for usage information"
        exit 1
        ;;
esac