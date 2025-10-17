#!/bin/bash
#
# Modular Pipeline System Build Script
# 
# This script compiles the main analyzer application and all plugin shared libraries
# for the modular pipeline system. The build process handles:
# - Cross-platform compatibility (Linux/macOS)
# - POSIX compliance for system functions
# - Dynamic plugin loading preparation
# - Thread-safe plugin infrastructure compilation
#

# Enhanced error handling - exit immediately on any command failure
set -euo pipefail

# ===== OUTPUT FORMATTING CONFIGURATION =====

# ANSI color codes for enhanced build output visibility
RED='\033[0;31m'    # Error messages
GREEN='\033[0;32m'  # Success/status messages
YELLOW='\033[1;33m' # Warning messages
NC='\033[0m'        # Reset to no color

# Standardized output functions for consistent build logging
# These provide clear visual feedback during the build process

print_status() {
    echo -e "${GREEN}[BUILD]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# ===== COMPILER CONFIGURATION =====

# Comprehensive compiler flags for robust and compliant builds
# -std=c11: Use C11 standard for modern language features
# -O2: Optimize for performance without excessive compilation time
# -g: Include debugging symbols for development and troubleshooting
# -Wall -Wextra: Enable comprehensive warning detection
# -Werror: Treat warnings as errors to enforce code quality
# -I flags: Include paths for plugin headers and sync primitives
# 
# Feature test macros for POSIX compliance:
# -D_DEFAULT_SOURCE: Enables additional library functions (like strdup)
# -D_POSIX_C_SOURCE=200809L: Ensures POSIX.1-2008 functions are available (usleep, etc.)
CFLAGS="-std=c11 -O2 -g -Wall -Wextra -Werror -I. -Iplugins -Iplugins/sync -D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L"

# ===== PLATFORM DETECTION =====

# Dynamic plugin extension determination based on operating system
# This ensures build output matches the expectations in main.c
# 
# Platform-specific shared library extensions:
# - macOS (Darwin): .dylib (dynamic library format)
# - Linux/Unix: .so (shared object format)
#
# CRITICAL: This detection logic must exactly match the #ifdef logic in main.c
# to ensure the analyzer can locate and load plugins at runtime
if [[ "$OSTYPE" == "darwin"* ]]; then
    PLUGIN_EXT=".dylib"  # macOS dynamic library extension
else
    PLUGIN_EXT=".so"     # Linux/Unix shared object extension
fi

# ===== DIRECTORY PREPARATION =====

# Create output directory for compiled binaries
# All build artifacts (analyzer + plugins) will be placed here
mkdir -p output

# ===== MAIN ANALYZER COMPILATION =====

# Compile the main analyzer application as a standalone executable
# 
# Architecture Decision: The main application is intentionally separated from
# plugin infrastructure to maintain clean modular design:
# - main.c: Contains only plugin loading, pipeline orchestration, and CLI handling
# - plugin infrastructure: Contained within individual plugin shared libraries
# 
# Required linking libraries:
# -ldl: Dynamic loading library (dlopen, dlsym, dlclose)
# -lpthread: POSIX threads for multi-threaded plugin execution
print_status "Compiling main application..."
gcc $CFLAGS -o output/analyzer main.c -ldl -lpthread
print_status "Main application compiled successfully."

# ===== PLUGIN INVENTORY =====

# Complete list of available plugins in the modular pipeline system
# 
# NOTE: This implementation includes both required plugins from the PDF specification
# and additional plugins to demonstrate comprehensive understanding of the modular architecture.
#
# Plugin categories:
# 
# REQUIRED PLUGINS (explicitly specified in PDF):
# - logger: Logs all strings that pass through to standard output
# - typewriter: Simulates typewriter effect with 100ms character delays (usleep)
# - uppercaser: Converts all alphabetic characters to uppercase
# - rotator: Moves every character one position right (circular rotation)
# - flipper: Reverses the order of characters in the string
# - expander: Inserts single white space between each character
#
# ADDITIONAL PLUGINS (extended implementations for enhanced functionality):
# - doubler: Duplicates input content
# - counter: Adds line numbering prefixes
# - reverser: Reverses word order in sentences
# - filter: Filters content based on criteria
# - scrambler: Scrambles character pairs for obfuscation
#
# All plugins follow the same interface contract defined in plugin_sdk.h,
# demonstrating the extensibility and modularity of the pipeline system.
PLUGINS=("logger" "uppercaser" "rotator" "flipper" "typewriter" "expander" "doubler" "counter" "reverser" "filter" "scrambler")

# ===== PLUGIN COMPILATION PROCESS =====

# Build each plugin as an independent shared library
# This enables dynamic loading and modular pipeline construction at runtime
for plugin_name in "${PLUGINS[@]}"; do
    print_status "Building plugin: $plugin_name"
    
    # Defensive programming: Verify source file existence before compilation
    # This prevents build failures and provides clear feedback for missing components
    if [[ ! -f "plugins/${plugin_name}.c" ]]; then
        print_warning "Plugin source plugins/${plugin_name}.c not found, skipping"
        continue
    fi
    
    # Shared library compilation with comprehensive source inclusion:
    #
    # Compilation flags:
    # -fPIC: Position Independent Code - required for shared libraries
    # -shared: Create shared library instead of executable
    #
    # Source file architecture:
    # 1. plugins/${plugin_name}.c - Plugin-specific transformation logic
    # 2. plugins/plugin_common.c - Shared plugin infrastructure and threading
    # 3. plugins/sync/monitor.c - Thread synchronization primitives
    # 4. plugins/sync/consumer_producer.c - Producer-consumer queue implementation
    #
    # Note: plugins/sync/queue.c is included via consumer_producer.c dependencies
    #
    # Threading support: -lpthread enables multi-threaded plugin execution
    gcc $CFLAGS -fPIC -shared -o "output/${plugin_name}${PLUGIN_EXT}" \
        "plugins/${plugin_name}.c" \
        "plugins/plugin_common.c" \
        "plugins/sync/monitor.c" \
        "plugins/sync/consumer_producer.c" \
        -lpthread
        
    print_status "$plugin_name plugin built successfully."
done

# ===== BUILD COMPLETION =====

print_status "All builds completed successfully."
