#!/bin/bash
# Prints what malloc does on this macOS, then how often the undo aborts
# (exit 134). Always exits 0.
cd "$(dirname "$0")" || exit 1
echo "macOS $(sw_vers -productVersion) ($(sw_vers -buildVersion)), $(uname -m), $(rustc --version 2>/dev/null)"
echo
./malloc-probe
for n in 48 80 128; do ./malloc-probe $n 2>/dev/null; echo " exit $?"; done
echo
bin=${LORO_UNDO_BIN:-target/release/loro-undo-macos}
codes=$(for _ in 1 2 3 4 5 6 7 8 9 10; do "$bin" >/dev/null 2>&1; echo $?; done | sort | uniq -c | awk '{printf "%s of 10 runs exit %s; ", $1, $2}')
MallocNanoZone=0 "$bin" >/dev/null 2>&1
echo "loro undo: ${codes}with MallocNanoZone=0 exit $?"
exit 0
