// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#include "pico/stdlib.h"
#include "pico-fault-reporting.hpp"
#include "pico-test-runner.hpp"
#include "run-tests.h"

int main() {
    stdio_init_all();
    OnDeviceTesting::installFaultReporting();
    OnDeviceTesting::runPicoTests(runTests);
}
