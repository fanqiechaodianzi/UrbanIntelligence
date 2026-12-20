#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
compiler="${CXX:-g++}"
flags=(-std=c++17 -O0 -Iinclude -UNDEBUG)
for name in DataLoader POIRepository AVLTree Recommendation Travel WeightedGraph RouteOptimizer PlanValidator GroupTimeCoordinator ScheduleBuilder App ItineraryEditor; do
  "$compiler" "${flags[@]}" -c "src/$name.cpp" -o "$tmp/$name.o"
done
ar rcs "$tmp/libcore.a" "$tmp"/*.o
for name in test_data test_avltree test_avl_repository test_recommendation test_route test_core_integration; do
  "$compiler" "${flags[@]}" "tests/$name.cpp" "$tmp/libcore.a" -o "$tmp/$name"
  "$tmp/$name"
done
"$compiler" "${flags[@]}" tests/test_schedule.cpp src/ScheduleBuilder.cpp src/PlanValidator.cpp src/GroupTimeCoordinator.cpp -o "$tmp/test_schedule"
"$tmp/test_schedule"
"$compiler" "${flags[@]}" -fsyntax-only src/main.cpp
echo 'Core checks passed.'
