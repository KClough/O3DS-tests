#!/usr/bin/env bash
# sum.sh <log>...   the last run in each returned log, in a few lines
for f in "$@"; do echo "## $(basename $f)"; awk '/^==== /{b=""} {b=b $0 "\n"} END{printf "%s",b}' "$f" > /tmp/o3sum.$$
grep -E "^memory:|core 1 at|OUT OF|FAILED|CRASH|STOPPED|refused, trying" /tmp/o3sum.$$ | head -${N:-5} | cut -c1-200; grep "NO PICTURE" /tmp/o3sum.$$ | tail -1
grep "pictures/s" /tmp/o3sum.$$ | grep -v TOTAL | tail -3 | cut -c1-140; grep "core 0 idle" /tmp/o3sum.$$ | tail -1 | cut -c12-290; rm -f /tmp/o3sum.$$; done
