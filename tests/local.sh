#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
gcc -O2 -Wall -Wextra -Werror -fshort-wchar -o build/policy_opt tests/policy.c
./build/policy_opt
gcc -O2 -fno-builtin -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections tests/controls.c -o build/controls
./build/controls
echo 'PASS - settings, API errors, unavailable API, CPU groups, read-back mismatch, load and cooldown, overlapping games, power plans and external changes'

gcc -O2 -Wall -Wextra -Werror tests/logpane.c -o build/logpane
./build/logpane

gcc -O2 -Wall -Werror -fshort-wchar -fno-builtin -Wno-unused-function tests/startup.c -o build/startup
./build/startup

gcc -O2 -Wall -Werror -fshort-wchar -fno-builtin -Wno-unused-function tests/layout.c -o build/layout
./build/layout

gcc -O2 -Wall -Wextra -Werror tests/history.c -o build/history
./build/history

gcc -O2 -fno-builtin -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections tests/elevation.c -o build/elevation
./build/elevation

gcc -O2 -Wall -Werror -fshort-wchar -fno-builtin -Wno-unused-function tests/automation.c -o build/automation
./build/automation
echo 'PASS - game catalog, profile validation, thresholds, exclusions, presets and corrupt options'

gcc -O2 -fno-builtin -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections tests/updater.c -o build/updater
./build/updater
echo 'PASS - updater launch, duplicate check, cancel, failure, no upgrade, busy UI and ready signal (mock Windows API)'
