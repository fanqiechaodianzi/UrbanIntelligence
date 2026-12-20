#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
exe=build/bin/WeekendExplorer
if [ ! -x "$exe" ]; then echo 'Build first: cmake -S . -B build && cmake --build build'; exit 1; fi
csv=data/tianjin_poi.csv
if [ "${1:-}" = test ]; then csv=data/test_poi.csv; fi
exec "$exe" "$csv" --serve 8787
