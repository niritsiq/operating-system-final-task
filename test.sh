#!/bin/bash
#
# ==============================================================================
# Comprehensive Test Suite for Modular Pipeline System
# ==============================================================================
#
# This test suite provides exhaustive validation of the pipeline system
# covering all requirements from the project specification including:
# - Build system validation
# - Argument handling and error cases
# - Core plugin functionality
# - Pipeline composition and data flow
# - Memory management and leak detection
# - Thread safety and synchronization
# - Performance under stress
# - Bonus features (multiple plugin instances)
#
# Usage: chmod +x build.sh
#        ./build.sh 
#        chmode +x test.sh
#        ./test.sh
#
# Author: Nir Itsiq
# Version: 1.0
#

# === Test Framework Configuration ===
VERBOSE=false
if [[ "$1" == "-v" || "$1" == "--verbose" ]]; then
    VERBOSE=true
    shift
fi

# === Color Definitions ===
declare -r RED='\033[0;31m'
declare -r GREEN='\033[0;32m'
declare -r YELLOW='\033[1;33m'
declare -r BLUE='\033[0;34m'
declare -r PURPLE='\033[0;35m'
declare -r CYAN='\033[0;36m'
declare -r BOLD='\033[1m'
declare -r NC='\033[0m'


# === Logging Functions ===
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

# === Test Statistics ===
declare -i TOTAL_TESTS=0
declare -i PASSED_TESTS=0
declare -i FAILED_TESTS=0
declare -i SECTION_TESTS=0
declare -i SECTION_PASSED=0
declare -i CURRENT_SECTION=0

# === Application Configuration ===
declare -r ANALYZER_PATH="./output/analyzer"
declare -r OUTPUT_DIR="./output"
declare -r BUILD_SCRIPT="./build.sh"

# === Build System Setup ===
# Always build first to ensure we have the latest version
log_info "Building project before testing..."
if ! ./build.sh; then
    echo -e "${RED}BUILD FAILED! Cannot continue testing.${NC}"
    exit 1
fi
log_info "Build completed successfully"

# === Test Categories ===
declare -a TEST_SECTIONS=(
    "BUILD_AND_SETUP"
    "PLUGIN_DISCOVERY"
    "INDIVIDUAL_PLUGINS"
    "BASIC_FUNCTIONALITY"
    "PIPELINE_COMPOSITION"
    "ARGUMENT_VALIDATION"
    "DATA_FLOW_INTEGRITY"
    "ERROR_HANDLING"
    "THREADING_SAFETY"
    "MEMORY_MANAGEMENT"
    "PERFORMANCE_STRESS"
    "CONSUMER_PRODUCER"
    "BONUS_FEATURES"
)

# === Utility Functions ===
log_info() {
    echo -e "${BLUE}[INFO]${NC} $*"
}

log_success() {
    echo -e "${GREEN}[PASS]${NC} $*"
}

log_failure() {
    echo -e "${RED}[FAIL]${NC} $*"
}

log_warning() {
    echo -e "${YELLOW}[WARN]${NC} $*"
}

print_section_header() {
    local section_name="$1"
    local section_num=$((++CURRENT_SECTION))
    SECTION_TESTS=0
    SECTION_PASSED=0
    
    echo ""
    echo -e "${BOLD}${PURPLE}==============================================================================${NC}"
    echo -e "${BOLD}${PURPLE} SECTION $section_num: $section_name${NC}"
    echo -e "${BOLD}${PURPLE}==============================================================================${NC}"
    echo ""
}

print_section_summary() {
    local section_name="$1"
    local failed_in_section=$((SECTION_TESTS - SECTION_PASSED))
    echo ""
    echo -e "${CYAN}--- Section Summary: $section_name ---${NC}"
    echo -e "${CYAN}Tests in section: $SECTION_TESTS${NC}"
    echo -e "${CYAN}Passed: $SECTION_PASSED${NC}"
    echo -e "${CYAN}Failed: $failed_in_section${NC}"
    echo ""
    # Reset section counters for next section
    SECTION_TESTS=0
    SECTION_PASSED=0
}

# === Test Suite Implementation ===

test_build_and_setup() {
    print_section_header "BUILD AND SETUP VERIFICATION"
    
    # Simple file existence checks first
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    if [[ -f "$BUILD_SCRIPT" ]]; then
        log_success "Build script exists"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Build script exists (not found: $BUILD_SCRIPT)"
        ((FAILED_TESTS++))
    fi
    
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    if [[ -x "$BUILD_SCRIPT" ]]; then
        log_success "Build script is executable"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Build script is executable"
        ((FAILED_TESTS++))
    fi
    
    # Build was already done at script start, just verify it worked
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Verifying build completed successfully..."
    log_success "Build script execution (completed at startup)"
    ((PASSED_TESTS++)); ((SECTION_PASSED++))
    
    # Check output directory
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    if [[ -d "$OUTPUT_DIR" ]]; then
        log_success "Output directory created"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Output directory created (not found: $OUTPUT_DIR)"
        ((FAILED_TESTS++))
    fi
    
    # Check analyzer executable
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    if [[ -f "$ANALYZER_PATH" ]]; then
        log_success "Analyzer executable exists"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Analyzer executable exists (not found: $ANALYZER_PATH)"
        ((FAILED_TESTS++))
    fi
    
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    if [[ -x "$ANALYZER_PATH" ]]; then
        log_success "Analyzer is executable"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Analyzer is executable"
        ((FAILED_TESTS++))
    fi
    
    # Test plugin files
    local plugins=("logger" "typewriter" "uppercaser" "rotator" "flipper" "expander")
    for plugin in "${plugins[@]}"; do
        ((TOTAL_TESTS++)); ((SECTION_TESTS++))
        if [[ -f "$OUTPUT_DIR/$plugin.so" ]]; then
            log_success "Plugin $plugin.so exists"
            ((PASSED_TESTS++)); ((SECTION_PASSED++))
        else
            log_failure "Plugin $plugin.so exists (not found: $OUTPUT_DIR/$plugin.so)"
            ((FAILED_TESTS++))
        fi
    done
    
    print_section_summary "BUILD AND SETUP VERIFICATION"
}

test_argument_validation() {
    print_section_header "ARGUMENT AND USAGE VALIDATION"
    
    # Test cases that should fail - NOW WITH STDIN CLOSED
    local test_cases=(
        "Rejects no arguments:$ANALYZER_PATH </dev/null"
        "Rejects missing plugin argument:$ANALYZER_PATH 10 </dev/null"
        "Rejects zero queue size:$ANALYZER_PATH 0 logger </dev/null"
        "Rejects negative queue size:$ANALYZER_PATH -5 logger </dev/null"
        "Rejects non-numeric queue size:$ANALYZER_PATH abc logger </dev/null"
        "Rejects invalid plugin name:$ANALYZER_PATH 10 nonexistent_plugin </dev/null"
        "Case sensitive plugin names:$ANALYZER_PATH 10 Logger </dev/null"
        "Case sensitive plugin names (uppercase):$ANALYZER_PATH 10 LOGGER </dev/null"
    )
    
    for test_case in "${test_cases[@]}"; do
        local test_name="${test_case%%:*}"
        local test_cmd="${test_case##*:}"
        
        ((TOTAL_TESTS++)); ((SECTION_TESTS++))
        # Use eval to properly handle the </dev/null redirection
        if eval "$test_cmd" >/dev/null 2>&1; then
            log_failure "$test_name (expected failure but command succeeded)"
            ((FAILED_TESTS++))
        else
            log_success "$test_name"
            ((PASSED_TESTS++)); ((SECTION_PASSED++))
        fi
    done
    
    # Test usage message appears (according to specification)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    # CRITICAL FIX: Close stdin with </dev/null
    local full_output=$($ANALYZER_PATH </dev/null 2>&1 || true)
    if echo "$full_output" | grep -q "Usage:"; then
        log_success "Usage message displayed (per specification)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Usage message displayed (expected 'Usage: ./analyzer <queue_size> <plugin1>...' in output)"
        echo "  Full output received:"
        echo "$full_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test error message on stderr
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    # CRITICAL FIX: Close stdin with </dev/null
    local error_output=$($ANALYZER_PATH </dev/null 2>&1 >/dev/null || true)
    if echo "$error_output" | grep -q "ERROR"; then
        log_success "Error message on stderr"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Error message on stderr (missing 'ERROR' in stderr)"
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "ARGUMENT AND USAGE VALIDATION"
}

test_plugin_discovery() {
    print_section_header "PLUGIN DISCOVERY AND LOADING"
    
    # Test loading existing plugins
    local plugins=("logger" "uppercaser" "rotator" "flipper" "expander" "typewriter")
    for plugin in "${plugins[@]}"; do
        ((TOTAL_TESTS++)); ((SECTION_TESTS++))
        log_info "Testing plugin loading: $plugin"
        local plugin_output=$(echo -e 'test\n<END>' | $ANALYZER_PATH 10 $plugin 2>&1)
        local plugin_exit_code=$?
        if [[ $plugin_exit_code -eq 0 ]]; then
            log_success "Loads existing $plugin plugin"
            ((PASSED_TESTS++)); ((SECTION_PASSED++))
        else
            log_failure "Loads existing $plugin plugin"
            echo "  Exit code: $plugin_exit_code"
            echo "  Output:"
            echo "$plugin_output" | sed 's/^/    /'
            ((FAILED_TESTS++))
        fi
    done
    
    # Test plugin with .so extension behavior (some implementations may accept this)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing plugin with .so extension: logger.so"
    local ext_output=$($ANALYZER_PATH 10 logger.so 2>&1)
    local ext_exit_code=$?
    if [[ $ext_exit_code -eq 0 ]]; then
        log_success "Accepts plugin with .so extension (implementation choice)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_success "Rejects plugin with .so extension (strict naming)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    fi
    
    # Test plugin loading error message
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing error message for missing plugin"
    local error_output=$($ANALYZER_PATH 10 missing_plugin 2>&1)
    local error_exit_code=$?
    if echo "$error_output" | grep -qi "plugin"; then
        log_success "Plugin loading error message"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Plugin loading error message"
        echo "  Expected: error message containing 'plugin'"
        echo "  Exit code: $error_exit_code"
        echo "  Output:"
        echo "$error_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "PLUGIN DISCOVERY AND LOADING"
}

test_basic_functionality() {
    print_section_header "BASIC PIPELINE FUNCTIONALITY"
    
    # Test simple logger output
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing: echo -e 'hello\\n<END>' | $ANALYZER_PATH 10 logger"
    local logger_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local logger_line=$(echo "$logger_output" | grep '\[logger\]' || true)
    if echo "$logger_line" | grep -q "\[logger\] hello"; then
        log_success "Simple logger output"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Simple logger output"
        echo "  Expected: [logger] hello"
        echo "  Got: $logger_line"
        echo "  Full output:"
        echo "$logger_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test pipeline shutdown message
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing pipeline shutdown message"
    local shutdown_output=$(echo -e 'test\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    if echo "$shutdown_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Pipeline shutdown message"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Pipeline shutdown message"
        echo "  Expected to find: 'Pipeline shutdown complete'"
        echo "  Full output:"
        echo "$shutdown_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test empty input handling
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing: echo -e '\\n<END>' | $ANALYZER_PATH 10 logger"
    local empty_output=$(echo -e '\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local empty_line=$(echo "$empty_output" | grep '\[logger\]' || true)
    if echo "$empty_line" | grep -q "\[logger\] $"; then
        log_success "Empty input handling"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Empty input handling"
        echo "  Expected: [logger] (empty line)"
        echo "  Got: '$empty_line'"
        echo "  Full output:"
        echo "$empty_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test multiple input lines
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing: echo -e 'line1\\nline2\\n<END>' | $ANALYZER_PATH 10 logger"
    local multi_output=$(echo -e 'line1\nline2\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local multi_count=$(echo "$multi_output" | grep -c '\[logger\]' || echo "0")
    if [[ "$multi_count" == "2" ]]; then
        log_success "Multiple input lines"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Multiple input lines"
        echo "  Expected: 2 logger outputs"
        echo "  Got: $multi_count logger outputs"
        echo "  Full output:"
        echo "$multi_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test END token processing
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing: echo -e 'data\\n<END>\\nignored' | $ANALYZER_PATH 10 logger"
    local end_output=$(echo -e 'data\n<END>\nignored' | $ANALYZER_PATH 10 logger 2>&1)
    local end_count=$(echo "$end_output" | grep -c '\[logger\]' || echo "0")
    if [[ "$end_count" == "1" ]]; then
        log_success "END token processing"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "END token processing"
        echo "  Expected: 1 logger output (should stop at <END>)"
        echo "  Got: $end_count logger outputs"
        echo "  Full output:"
        echo "$end_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test immediate END handling
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing: echo -e '<END>' | $ANALYZER_PATH 10 logger"
    local immediate_output=$(echo -e '<END>' | $ANALYZER_PATH 10 logger 2>&1)
    if echo "$immediate_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Immediate END handling"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Immediate END handling"
        echo "  Expected: 'Pipeline shutdown complete'"
        echo "  Full output:"
        echo "$immediate_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "BASIC PIPELINE FUNCTIONALITY"
}

test_individual_plugins() {
    print_section_header "INDIVIDUAL PLUGIN BEHAVIOR"
    
    # Logger plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing logger preserves input"
    local logger_test_output=$(echo -e 'preserve_this\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local logger_line=$(echo "$logger_test_output" | grep '\[logger\]' || true)
    if echo "$logger_line" | grep -q "\[logger\] preserve_this"; then
        log_success "Logger preserves input"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Logger preserves input"
        echo "  Expected: [logger] preserve_this"
        echo "  Got: $logger_line"
        echo "  Full output:"
        echo "$logger_test_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Uppercaser plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing uppercaser transforms lowercase"
    local upper_output=$(echo -e 'hello world\n<END>' | $ANALYZER_PATH 10 uppercaser logger 2>&1)
    local upper_line=$(echo "$upper_output" | grep '\[logger\]' || true)
    if echo "$upper_line" | grep -q "\[logger\] HELLO WORLD"; then
        log_success "Uppercaser transforms lowercase"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Uppercaser transforms lowercase"
        echo "  Expected: [logger] HELLO WORLD"
        echo "  Got: $upper_line"
        echo "  Full output:"
        echo "$upper_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Rotator plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing rotator shifts characters"
    local rotate_output=$(echo -e 'abc\n<END>' | $ANALYZER_PATH 10 rotator logger 2>&1)
    local rotate_line=$(echo "$rotate_output" | grep '\[logger\]' || true)
    if echo "$rotate_line" | grep -q "\[logger\] cab"; then
        log_success "Rotator shifts characters"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Rotator shifts characters"
        echo "  Expected: [logger] cab"
        echo "  Got: $rotate_line"
        echo "  Full output:"
        echo "$rotate_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Flipper plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing flipper reverses string"
    local flip_output=$(echo -e 'abcd\n<END>' | $ANALYZER_PATH 10 flipper logger 2>&1)
    local flip_line=$(echo "$flip_output" | grep '\[logger\]' || true)
    if echo "$flip_line" | grep -q "\[logger\] dcba"; then
        log_success "Flipper reverses string"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Flipper reverses string"
        echo "  Expected: [logger] dcba"
        echo "  Got: $flip_line"
        echo "  Full output:"
        echo "$flip_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Expander plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing expander adds spaces"
    local expand_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 expander logger 2>&1)
    local expand_line=$(echo "$expand_output" | grep '\[logger\]' || true)
    if echo "$expand_line" | grep -q "\[logger\] h e l l o"; then
        log_success "Expander adds spaces"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Expander adds spaces"
        echo "  Expected: [logger] h e l l o"
        echo "  Got: $expand_line"
        echo "  Full output:"
        echo "$expand_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Typewriter plugin tests
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing typewriter processes input"
    local typewriter_output=$(echo -e 'test\n<END>' | $ANALYZER_PATH 10 typewriter 2>&1)
    local typewriter_line=$(echo "$typewriter_output" | grep '\[typewriter\]' || true)
    if echo "$typewriter_line" | grep -q "\[typewriter\] test"; then
        log_success "Typewriter processes input"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Typewriter processes input"
        echo "  Expected: [typewriter] test"
        echo "  Got: $typewriter_line"
        echo "  Full output:"
        echo "$typewriter_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "INDIVIDUAL PLUGIN BEHAVIOR"
}

test_pipeline_composition() {
    print_section_header "PIPELINE COMPOSITION AND CHAINING"
    
    # Two plugin pipeline: uppercaser -> logger
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing two plugin pipeline: uppercaser -> logger"
    local two_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 uppercaser logger 2>&1)
    local two_line=$(echo "$two_output" | grep '\[logger\]' || true)
    if echo "$two_line" | grep -q "\[logger\] HELLO"; then
        log_success "Two plugin pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Two plugin pipeline"
        echo "  Expected: [logger] HELLO"
        echo "  Got: $two_line"
        echo "  Full output:"
        echo "$two_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Three plugin pipeline: uppercaser -> rotator -> logger
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing three plugin pipeline: uppercaser -> rotator -> logger"
    local three_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 uppercaser rotator logger 2>&1)
    local three_line=$(echo "$three_output" | grep '\[logger\]' || true)
    if echo "$three_line" | grep -q "\[logger\] OHELL"; then
        log_success "Three plugin pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Three plugin pipeline"
        echo "  Expected: [logger] OHELL (HELLO -> OHELL)"
        echo "  Got: $three_line"
        echo "  Full output:"
        echo "$three_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Four plugin pipeline: uppercaser -> rotator -> flipper -> logger
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing four plugin pipeline: uppercaser -> rotator -> flipper -> logger"
    local four_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 uppercaser rotator flipper logger 2>&1)
    local four_line=$(echo "$four_output" | grep '\[logger\]' || true)
    if echo "$four_line" | grep -q "\[logger\] LLEHO"; then
        log_success "Four plugin pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Four plugin pipeline"
        echo "  Expected: [logger] LLEHO (hello -> HELLO -> OHELL -> LLEHO)"
        echo "  Got: $four_line"
        echo "  Full output:"
        echo "$four_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Complex pipeline from the spec: uppercaser -> rotator -> logger -> flipper -> typewriter
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing spec example: uppercaser -> rotator -> logger -> flipper -> typewriter"
    local spec_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 20 uppercaser rotator logger flipper typewriter 2>&1)
    local spec_logger=$(echo "$spec_output" | grep '\[logger\]' || true)
    local spec_typewriter=$(echo "$spec_output" | grep '\[typewriter\]' || true)
    if echo "$spec_logger" | grep -q "\[logger\] OHELL" && echo "$spec_typewriter" | grep -q "\[typewriter\] LLEHO"; then
        log_success "Specification example pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Specification example pipeline"
        echo "  Expected logger: [logger] OHELL"
        echo "  Expected typewriter: [typewriter] LLEHO"
        echo "  Got logger: $spec_logger"
        echo "  Got typewriter: $spec_typewriter"
        echo "  Full output:"
        echo "$spec_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # All plugins in sequence test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing all plugins in sequence"
    local all_output=$(echo -e 'ab\n<END>' | $ANALYZER_PATH 10 uppercaser rotator flipper expander logger typewriter 2>&1)
    local all_exit_code=$?
    if [[ $all_exit_code -eq 0 ]] && echo "$all_output" | grep -q "Pipeline shutdown complete"; then
        log_success "All plugins in sequence"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "All plugins in sequence"
        echo "  Exit code: $all_exit_code"
        echo "  Full output:"
        echo "$all_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "PIPELINE COMPOSITION AND CHAINING"
}

test_data_flow_integrity() {
    print_section_header "DATA FLOW AND INTEGRITY"
    
    # Large input handling test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing large input handling (1000 'a' characters)"
    local large_output=$(head -c 1000 /dev/zero | tr '\0' 'a' | (cat; echo '<END>') | $ANALYZER_PATH 10 logger 2>&1)
    local large_exit_code=$?
    if [[ $large_exit_code -eq 0 ]] && echo "$large_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Large input handling"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Large input handling"
        echo "  Exit code: $large_exit_code"
        echo "  Output (first 500 chars):"
        echo "$large_output" | head -c 500 | sed 's/^/    /'
        if [[ ${#large_output} -gt 500 ]]; then
            echo "    ... (output truncated)"
        fi
        ((FAILED_TESTS++))
    fi
    
    # Special characters handling test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing special characters handling"
    local special_output=$(echo -e 'hello@#$%^&*()\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local special_exit_code=$?
    local special_line=$(echo "$special_output" | grep '\[logger\]' || true)
    if [[ $special_exit_code -eq 0 ]] && echo "$special_line" | grep -q "\[logger\] hello@"; then
        log_success "Special characters handling"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Special characters handling"
        echo "  Expected line containing: [logger] hello@"
        echo "  Got: $special_line"
        echo "  Exit code: $special_exit_code"
        echo "  Full output:"
        echo "$special_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Unicode handling test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing unicode character handling"
    local unicode_output=$(echo -e 'café\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local unicode_exit_code=$?
    local unicode_line=$(echo "$unicode_output" | grep '\[logger\]' || true)
    if [[ $unicode_exit_code -eq 0 ]] && echo "$unicode_line" | grep -q "\[logger\] café"; then
        log_success "Unicode character handling"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Unicode character handling"
        echo "  Expected: [logger] café"
        echo "  Got: $unicode_line"
        echo "  Exit code: $unicode_exit_code"
        echo "  Full output:"
        echo "$unicode_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "DATA FLOW AND INTEGRITY"
}

test_error_handling() {
    print_section_header "ERROR HANDLING AND EDGE CASES"
    
    # Test error cases
    local error_tests=(
        "Invalid queue size handling:$ANALYZER_PATH -1 logger"
        "Plugin not found error:$ANALYZER_PATH 10 nonexistent"
        "Empty plugin name:$ANALYZER_PATH 10 ''"
    )
    
    for test_case in "${error_tests[@]}"; do
        local test_name="${test_case%%:*}"
        local test_cmd="${test_case##*:}"
        
        ((TOTAL_TESTS++)); ((SECTION_TESTS++))
        if $test_cmd >/dev/null 2>&1; then
            log_failure "$test_name (expected failure but succeeded)"
            ((FAILED_TESTS++))
        else
            log_success "$test_name"
            ((PASSED_TESTS++)); ((SECTION_PASSED++))
        fi
    done
    
    print_section_summary "ERROR HANDLING AND EDGE CASES"
}

test_threading_safety() {
    print_section_header "THREADING AND SYNCHRONIZATION"
    
    # Concurrent pipeline execution test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing concurrent pipeline execution"
    local concurrent_output=$(echo -e 'test\n<END>' | $ANALYZER_PATH 10 uppercaser rotator flipper logger 2>&1)
    local concurrent_exit_code=$?
    if [[ $concurrent_exit_code -eq 0 ]] && echo "$concurrent_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Concurrent pipeline execution"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Concurrent pipeline execution"
        echo "  Exit code: $concurrent_exit_code"
        echo "  Full output:"
        echo "$concurrent_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Small queue stress test (queue size 1)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing small queue stress (size=1, 20 items)"
    local stress_output=$(for i in {1..20}; do echo "item$i"; done | (cat; echo '<END>') | $ANALYZER_PATH 1 logger 2>&1)
    local stress_exit_code=$?
    local stress_count=$(echo "$stress_output" | grep -c '\[logger\]' || echo "0")
    if [[ $stress_exit_code -eq 0 ]] && [[ "$stress_count" == "20" ]]; then
        log_success "Small queue stress test"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Small queue stress test"
        echo "  Expected: 20 logger outputs, exit code 0"
        echo "  Got: $stress_count logger outputs, exit code $stress_exit_code"
        echo "  First 10 lines of output:"
        echo "$stress_output" | head -10 | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Producer-consumer timing with typewriter
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing producer-consumer timing with typewriter"
    local timing_output=$(echo -e 'fast\nfast\nfast\n<END>' | $ANALYZER_PATH 2 typewriter 2>&1)
    local timing_exit_code=$?
    local timing_count=$(echo "$timing_output" | grep -c '\[typewriter\]' || echo "0")
    if [[ $timing_exit_code -eq 0 ]] && [[ "$timing_count" == "3" ]]; then
        log_success "Producer-consumer timing"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Producer-consumer timing"
        echo "  Expected: 3 typewriter outputs, exit code 0"
        echo "  Got: $timing_count typewriter outputs, exit code $timing_exit_code"
        echo "  Full output:"
        echo "$timing_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "THREADING AND SYNCHRONIZATION"
}

test_memory_management() {
    print_section_header "MEMORY MANAGEMENT"
    
    # Basic memory test with simple pipeline
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing memory with simple pipeline"
    local memory_output=$(echo -e 'memory_test\n<END>' | $ANALYZER_PATH 10 logger 2>&1)
    local memory_exit_code=$?
    if [[ $memory_exit_code -eq 0 ]] && echo "$memory_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Memory with simple pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Memory with simple pipeline"
        echo "  Exit code: $memory_exit_code"
        echo "  Full output:"
        echo "$memory_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Memory test with complex pipeline
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing memory with complex pipeline"
    local complex_memory_output=$(echo -e 'complex_test\n<END>' | $ANALYZER_PATH 10 uppercaser rotator flipper expander logger 2>&1)
    local complex_memory_exit_code=$?
    if [[ $complex_memory_exit_code -eq 0 ]] && echo "$complex_memory_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Memory with complex pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Memory with complex pipeline"
        echo "  Exit code: $complex_memory_exit_code"
        echo "  Full output:"
        echo "$complex_memory_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Valgrind test if available
    if command -v valgrind >/dev/null 2>&1; then
        log_info "Valgrind detected - running memory leak test (this may take time)"
        ((TOTAL_TESTS++)); ((SECTION_TESTS++))
        local valgrind_output=$(echo -e 'leak_test\n<END>' | valgrind --leak-check=full --error-exitcode=1 --quiet $ANALYZER_PATH 10 logger 2>&1)
        local valgrind_exit_code=$?
        if [[ $valgrind_exit_code -eq 0 ]]; then
            log_success "Valgrind: No leaks in simple pipeline"
            ((PASSED_TESTS++)); ((SECTION_PASSED++))
        else
            log_failure "Valgrind: No leaks in simple pipeline"
            echo "  Valgrind exit code: $valgrind_exit_code"
            echo "  Valgrind output:"
            echo "$valgrind_output" | sed 's/^/    /'
            ((FAILED_TESTS++))
        fi
    else
        log_warning "Valgrind not available - skipping memory leak detection tests"
    fi
    
    print_section_summary "MEMORY MANAGEMENT"
}

test_performance_stress() {
    print_section_header "PERFORMANCE AND STRESS TESTING"
    
    # High volume input processing test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing high volume input processing (100 lines)"
    local volume_output=$(for i in {1..100}; do echo "volume$i"; done | (cat; echo '<END>') | $ANALYZER_PATH 10 logger 2>&1)
    local volume_exit_code=$?
    local volume_count=$(echo "$volume_output" | grep -c '\[logger\]' || echo "0")
    if [[ $volume_exit_code -eq 0 ]] && [[ "$volume_count" == "100" ]]; then
        log_success "High volume input processing"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "High volume input processing"
        echo "  Expected: 100 logger outputs, exit code 0"
        echo "  Got: $volume_count logger outputs, exit code $volume_exit_code"
        echo "  First 5 lines of output:"
        echo "$volume_output" | head -5 | sed 's/^/    /'
        echo "  Last 5 lines of output:"
        echo "$volume_output" | tail -5 | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Maximum plugins in pipeline test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing maximum plugins in pipeline (all 6 plugins)"
    local max_plugins_output=$(echo -e 'max_plugins\n<END>' | $ANALYZER_PATH 10 logger uppercaser rotator flipper expander typewriter 2>&1)
    local max_plugins_exit_code=$?
    if [[ $max_plugins_exit_code -eq 0 ]] && echo "$max_plugins_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Maximum plugins in pipeline"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Maximum plugins in pipeline"
        echo "  Exit code: $max_plugins_exit_code"
        echo "  Full output:"
        echo "$max_plugins_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Large queue size performance test
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing large queue size performance (size=1000)"
    local large_queue_output=$(echo -e 'large_queue\n<END>' | $ANALYZER_PATH 1000 logger 2>&1)
    local large_queue_exit_code=$?
    if [[ $large_queue_exit_code -eq 0 ]] && echo "$large_queue_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Large queue size performance"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Large queue size performance"
        echo "  Exit code: $large_queue_exit_code"
        echo "  Full output:"
        echo "$large_queue_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "PERFORMANCE AND STRESS TESTING"
}

test_consumer_producer() {
    print_section_header "CONSUMER-PRODUCER TESTING"
    
    # Test multiple producers and consumers 
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing multiple producers and consumers (stress test)"
    local cp_output=$(for i in {1..50}; do echo "line$i"; done | (cat; echo '<END>') | timeout 60s $ANALYZER_PATH 5 logger uppercaser logger 2>&1)
    local cp_exit_code=$?
    local cp_count=$(echo "$cp_output" | grep -c '\[logger\]' || echo "0")
    if [[ $cp_exit_code -eq 0 ]] && [[ "$cp_count" == "100" ]] && echo "$cp_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Multiple producers and consumers stress test"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Multiple producers and consumers stress test failed"
        echo "  Expected: 100 logger outputs (50 x 2), exit code 0"
        echo "  Got: $cp_count logger outputs, exit code $cp_exit_code"
        if [[ $cp_exit_code -eq 124 ]]; then
            echo "  ERROR: Execution timed out after 60 seconds - possible deadlock!"
        fi
        echo "  First 10 lines of output:"
        echo "$cp_output" | head -10 | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test stress conditions 
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "Testing functionality under stress (many elements and producers/consumers, may take times)"
    local stress_output=$(for i in {1..30}; do echo "stress$i"; done | (cat; echo '<END>') | timeout 60s $ANALYZER_PATH 2 uppercaser rotator flipper logger typewriter 2>&1)
    local stress_exit_code=$?
    local stress_logger_count=$(echo "$stress_output" | grep -c '\[logger\]' || echo "0")
    local stress_typewriter_count=$(echo "$stress_output" | grep -c '\[typewriter\]' || echo "0")
    if [[ $stress_exit_code -eq 0 ]] && [[ "$stress_logger_count" == "30" ]] && [[ "$stress_typewriter_count" == "30" ]] && echo "$stress_output" | grep -q "Pipeline shutdown complete"; then
        log_success "Functionality under stress test"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "Functionality under stress test (-4.0 points)"
        echo "  Expected: 30 logger + 30 typewriter outputs, exit code 0"
        echo "  Got: $stress_logger_count logger + $stress_typewriter_count typewriter outputs, exit code $stress_exit_code"
        if [[ $stress_exit_code -eq 124 ]]; then
            echo "  ERROR: Execution timed out after 60 seconds - possible deadlock!"
        fi
        echo "  First 10 lines of output:"
        echo "$stress_output" | head -10 | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "CONSUMER-PRODUCER TESTING"
}

test_bonus_features() {
    print_section_header "BONUS FEATURES (+5 POINTS)"
    
    log_info "Testing multiple plugin instances (BONUS: +5 points if supported)"
    
    # Test multiple logger instances (BONUS +5 points)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "BONUS: Testing multiple logger instances"
    local double_logger_output=$(echo -e 'bonus_test\n<END>' | $ANALYZER_PATH 10 logger logger 2>&1)
    local double_logger_count=$(echo "$double_logger_output" | grep -c '\[logger\]' || echo "0")
    local double_logger_exit_code=$?
    if [[ $double_logger_exit_code -eq 0 ]] && [[ "$double_logger_count" == "2" ]]; then
        log_success "BONUS: Multiple logger instances (+5 points)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "BONUS: Multiple logger instances"
        echo "  Expected: 2 logger outputs, exit code 0"
        echo "  Got: $double_logger_count logger outputs, exit code $double_logger_exit_code"
        echo "  Full output:"
        echo "$double_logger_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test multiple uppercaser instances (BONUS)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "BONUS: Testing multiple uppercaser instances"
    local double_upper_output=$(echo -e 'bonus\n<END>' | $ANALYZER_PATH 10 uppercaser uppercaser logger 2>&1)
    local double_upper_line=$(echo "$double_upper_output" | grep '\[logger\]' || true)
    if echo "$double_upper_line" | grep -q "\[logger\] BONUS"; then
        log_success "BONUS: Multiple uppercaser instances (+5 points)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "BONUS: Multiple uppercaser instances"
        echo "  Expected: [logger] BONUS (double uppercase should still be BONUS)"
        echo "  Got: $double_upper_line"
        echo "  Full output:"
        echo "$double_upper_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test multiple rotator instances - 3 rotations should restore original (BONUS)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "BONUS: Testing multiple rotator instances (3x should restore)"
    local triple_rotate_output=$(echo -e 'abc\n<END>' | $ANALYZER_PATH 10 rotator rotator rotator logger 2>&1)
    local triple_rotate_line=$(echo "$triple_rotate_output" | grep '\[logger\]' || true)
    if echo "$triple_rotate_line" | grep -q "\[logger\] abc"; then
        log_success "BONUS: Multiple rotator instances (3x restore) (+5 points)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "BONUS: Multiple rotator instances (3x restore)"
        echo "  Expected: [logger] abc (abc -> cab -> bca -> abc)"
        echo "  Got: $triple_rotate_line"
        echo "  Full output:"
        echo "$triple_rotate_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test multiple flipper instances - 2 flips should restore original (BONUS)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "BONUS: Testing multiple flipper instances (2x should restore)"
    local double_flip_output=$(echo -e 'hello\n<END>' | $ANALYZER_PATH 10 flipper flipper logger 2>&1)
    local double_flip_line=$(echo "$double_flip_output" | grep '\[logger\]' || true)
    if echo "$double_flip_line" | grep -q "\[logger\] hello"; then
        log_success "BONUS: Multiple flipper instances (2x restore) (+5 points)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "BONUS: Multiple flipper instances (2x restore)"
        echo "  Expected: [logger] hello (hello -> olleh -> hello)"
        echo "  Got: $double_flip_line"
        echo "  Full output:"
        echo "$double_flip_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    # Test complex multiple instance pipeline (BONUS)
    ((TOTAL_TESTS++)); ((SECTION_TESTS++))
    log_info "BONUS: Testing complex multiple instance pipeline"
    local complex_bonus_output=$(echo -e 'test\n<END>' | $ANALYZER_PATH 10 logger uppercaser uppercaser rotator logger 2>&1)
    local complex_bonus_exit_code=$?
    local complex_logger_count=$(echo "$complex_bonus_output" | grep -c '\[logger\]' || echo "0")
    if [[ $complex_bonus_exit_code -eq 0 ]] && [[ "$complex_logger_count" == "2" ]]; then
        log_success "BONUS: Complex multiple instance pipeline (+5 points)"
        ((PASSED_TESTS++)); ((SECTION_PASSED++))
    else
        log_failure "BONUS: Complex multiple instance pipeline"
        echo "  Expected: 2 logger outputs, exit code 0"
        echo "  Got: $complex_logger_count logger outputs, exit code $complex_bonus_exit_code"
        echo "  Full output:"
        echo "$complex_bonus_output" | sed 's/^/    /'
        ((FAILED_TESTS++))
    fi
    
    print_section_summary "BONUS FEATURES"
}

# === Main Test Execution ===
main() {
    echo -e "${BOLD}${CYAN}==============================================================================${NC}"
    echo -e "${BOLD}${CYAN} COMPREHENSIVE MODULAR PIPELINE SYSTEM TEST SUITE${NC}"
    echo -e "${BOLD}${CYAN}==============================================================================${NC}"
    echo ""
    echo -e "${BLUE}This test suite validates all requirements from the project specification:${NC}"
    echo -e "${BLUE}• Build system and plugin discovery${NC}"
    echo -e "${BLUE}• Argument validation and error handling${NC}"
    echo -e "${BLUE}• Individual plugin functionality${NC}"
    echo -e "${BLUE}• Pipeline composition and data flow${NC}"
    echo -e "${BLUE}• Threading and synchronization${NC}"
    echo -e "${BLUE}• Memory management and leak detection${NC}"
    echo -e "${BLUE}• Performance under stress conditions${NC}"
    echo -e "${BLUE}• Bonus features (multiple plugin instances)${NC}"
    echo ""
    echo -e "${YELLOW}Expected Results:${NC}"
    echo -e "${YELLOW}• Build and setup: 12 tests should PASS${NC}"
    echo -e "${YELLOW}• Plugin discovery: 8 tests should PASS${NC}"
    echo -e "${YELLOW}• Individual plugins: 6 tests should PASS${NC}"
    echo -e "${YELLOW}• Basic functionality: 6 tests should PASS${NC}"
    echo -e "${YELLOW}• Pipeline composition: 5 tests should PASS${NC}"
    echo -e "${YELLOW}• Argument validation: 10 tests should PASS (errors correctly rejected)${NC}"
    echo -e "${YELLOW}• Data flow integrity: 3 tests should PASS${NC}"
    echo -e "${YELLOW}• Error handling: 3 tests should PASS${NC}"
    echo -e "${YELLOW}• Threading safety: 3 tests should PASS${NC}"
    echo -e "${YELLOW}• Memory management: 3+ tests should PASS${NC}"
    echo -e "${YELLOW}• Performance stress: 3 tests should PASS${NC}"
    echo -e "${YELLOW}• Consumer-Producer: 2 tests should PASS (critical for threading)${NC}"
    echo -e "${YELLOW}• Bonus features: 5 tests should PASS for +5 points${NC}"
    echo ""
    echo -e "${GREEN}Total Expected: ~69 tests should PASS${NC}"
    echo ""
    
    # Execute all test sections (different order from test.sh)
    test_build_and_setup
    test_plugin_discovery
    test_individual_plugins
    test_basic_functionality
    test_pipeline_composition
    test_argument_validation
    test_data_flow_integrity
    test_error_handling
    test_threading_safety
    test_memory_management
    test_performance_stress
    test_consumer_producer
    test_bonus_features
    
    # Final results
    echo ""
    echo -e "${BOLD}${PURPLE}==============================================================================${NC}"
    echo -e "${BOLD}${PURPLE} FINAL TEST RESULTS${NC}"
    echo -e "${BOLD}${PURPLE}==============================================================================${NC}"
    echo ""
    echo -e "${BOLD}${CYAN}Total Tests Run: $TOTAL_TESTS${NC}"
    echo -e "${BOLD}${GREEN}Tests Passed: $PASSED_TESTS${NC}"
    echo -e "${BOLD}${RED}Tests Failed: $FAILED_TESTS${NC}"
    echo ""
    
    if [[ $FAILED_TESTS -eq 0 ]]; then
        echo -e "${BOLD}${GREEN}🎉 ALL TESTS PASSED! 🎉${NC}"
        echo -e "${BOLD}${GREEN}Your implementation meets all requirements!${NC}"
        if [[ $PASSED_TESTS -ge 80 ]]; then
            echo -e "${BOLD}${YELLOW}🏆 BONUS FEATURES DETECTED - You should receive +5 points! 🏆${NC}"
            echo ""
            echo -e "${GREEN}Expected Grade: 105/105 (100 + 5 BONUS points)${NC}"
        else
            echo ""
            echo -e "${GREEN}Expected Grade: 100/100${NC}"
        fi
        exit 0
    else
        echo -e "${BOLD}${RED}❌ SOME TESTS FAILED ❌${NC}"
        echo -e "${RED}Please review the failed tests and fix the issues.${NC}"
        echo ""
        if [[ $FAILED_TESTS -ge 10 ]]; then
            echo -e "${RED}Grade Estimate: Significantly below 100/100 - Major issues detected${NC}"
        elif [[ $FAILED_TESTS -ge 5 ]]; then
            echo -e "${YELLOW}Grade Estimate: 70-85/100 - Multiple issues to fix${NC}"
        elif [[ $FAILED_TESTS -ge 2 ]]; then
            echo -e "${YELLOW}Grade Estimate: 85-95/100 - Few issues to fix${NC}"
        else
            echo -e "${YELLOW}Grade Estimate: 95-99/100 - Minor issues to fix${NC}"
        fi
        exit 1
    fi
}

# Check if script is being run directly
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
    main "$@"
fi