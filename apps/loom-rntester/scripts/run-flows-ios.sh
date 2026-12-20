#!/bin/bash
# Runs loom-flows on the booted iOS simulator for both flavors and diffs Loom against the Stock baselines.
# usage: scripts/run-flows-ios.sh <out dir> [flow names...]   (UDID in $IOS_UDID)
set -u
cd "$(dirname "$0")/.."
out=$1; shift
udid=${IOS_UDID:?}
mkdir -p "$out"
flows=("$@")
[ ${#flows[@]} -eq 0 ] && flows=($(ls loom-flows/*.yml loom-flows/ios/*.yml | sed 's#loom-flows/##; s#\.yml$##'))
for flavor in stock loom; do
  if [ $flavor = stock ]; then app=com.loom.rntester.stock; scheme=rntester-legacy; else app=com.loom.rntester.loom; scheme=rntester; fi
  for n in "${flows[@]}"; do
    f=loom-flows/$n.yml
    log=$out/$(basename $n)-$flavor-snapshots
    xcrun simctl terminate $udid $app >/dev/null 2>&1
    snaps=$(xcrun simctl get_app_container $udid $app data)/Documents/oracle
    rm -rf "$snaps"
    timeout 400 maestro --device $udid test -e APP_ID=$app -e SCHEME=$scheme $f > $out/$(basename $n)-$flavor.maestro 2>&1
    status=$?
    # The flow's end state, laid out for `pixels.mjs diff` (shots/<flavor>/<flow>/0.png).
    shot=$out/shots/$flavor/$(echo $n | tr / _)
    mkdir -p "$shot"; xcrun simctl io $udid screenshot --type=png "$shot/0.png" >/dev/null 2>&1
    echo "$flavor $n maestro=$status"
    rm -rf "$log"; mkdir -p "$log"; cp -R "$snaps"/. "$log" 2>/dev/null
    if [ $flavor = stock ]; then node scripts/oracle-diff.mjs record ios $log; else node scripts/oracle-diff.mjs diff ios $log | head -4; fi
  done
done
