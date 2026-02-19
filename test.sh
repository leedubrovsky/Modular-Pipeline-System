#!/usr/bin/env bash
###############################################################################
# test.sh – Automated verifier for the Modular Pipeline System assignment
# 1. Rebuilds the whole project with build.sh
# 2. Runs functional (positive) and error-handling (negative) tests
# 3. Optionally builds + runs unit tests if the sources exist
# 4. Prints colourised PASS / FAIL lines and exits non-zero on first failure
###############################################################################

set -euo pipefail
IFS=$'\n\t'

############################
# Colours + helper output  #
############################
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

pass()  { echo -e "${GREEN}[TEST]${NC} $1: PASS"; }
fail()  { echo -e "${RED}[TEST]${NC} $1: FAIL – $2"; exit 1; }
info()  { echo -e "${YELLOW}[TEST]${NC} $1"; }

#################
# 0. Build step #
#################
info "Running build.sh"
./build.sh > /dev/null

#######################################
# 1. Helper to run an individual test #
#######################################
# usage: run_test "name" "input_text" "expected_substring" queue_size plugin1 …
run_test() {
  local name="$1" input="$2" expect="$3" queue="$4"; shift 4
  local plugins=("$@")

  info "Executing: $name"
  # Feed input → analyzer; strip any ANSI colour codes before matching
  local output
  output=$( printf "%b\n" "$input" \
           | ./output/analyzer "$queue" "${plugins[@]}" 2>/dev/null \
           | sed $'s/\x1B\\[[0-9;]*[mK]//g' )

  [[ "$output" == *"$expect"* ]] \
    && pass "$name" \
    || fail "$name" "wanted '$expect', got '$output'"
}

###########################################################
# 2. Helper for tests that must FAIL (non-zero exit code)  #
###########################################################
# usage: run_failure "name" queue_size plugin1 …
run_failure() {
  local name="$1" queue="$2"; shift 2
  local plugins=("$@")

  info "Expect-fail: $name"
  if printf "dummy\n" | ./output/analyzer "$queue" "${plugins[@]}" 2>/dev/null; then
    fail "$name" "command unexpectedly succeeded"
  else
    pass "$name"
  fi
}

###################################
# 3. Functional (positive) tests  #
###################################
info "Running functional tests"

run_test "Example uppercaser→logger" \
         "hello\n<END>" "[logger] HELLO" \
         10 uppercaser logger

run_test "uppercaser→rotator→logger" \
         "hello\n<END>" "[logger] OHELL" \
         10 uppercaser rotator logger

run_test "Five-plugin reference chain" \
         "hello\n<END>" "[typewriter] LLEHO" \
         10 uppercaser rotator logger flipper typewriter

# long-input edge case (exactly 1,024 chars)
long_line=$(printf 'x%.0s' {1..1024})
run_test "1,024-character line" \
         "${long_line}\n<END>" "[logger] ${long_line}" \
         12 logger

# empty string edge case
run_test "Empty line" \
         "\n<END>" "[logger] " \
         8 logger

# expander check
run_test "expander→logger" \
         "hi\n<END>" "[logger] h i" \
         6 expander logger

#############################################
# 4. Negative / error-handling test set     #
#############################################
info "Running negative-case tests"

run_failure "queue size 0 (invalid)"    0          logger
run_failure "unknown plugin name"       10         not_a_real_plugin
run_failure "missing command arguments" ""         # no plugins, no queue

#####################################################
# 5. Optional unit tests (only if sources are there) #
#####################################################
build_and_run_unit() {
  local src="$1" bin="$2"
  gcc -std=c11 -Wall -Werror -o "output/$bin" \
      "$src" plugins/sync/monitor.c plugins/sync/consumer_producer.c -lpthread
  "./output/$bin" \
      && pass "$bin unit-test" \
      || fail "$bin unit-test" "program reported failure"
}

if [[ -f plugins/sync/monitor_test.c ]]; then
  info "Building + running monitor_test.c"
  build_and_run_unit plugins/sync/monitor_test.c monitor_test
fi

if [[ -f plugins/sync/consumer_producer_test.c ]]; then
  info "Building + running consumer_producer_test.c"
  build_and_run_unit plugins/sync/consumer_producer_test.c cp_test
fi

#################
# 6. All green  #
#################
info "ALL TESTS PASSED ✔"
exit 0
