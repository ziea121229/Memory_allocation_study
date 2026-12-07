#!/usr/bin/env bash
set -euo pipefail

N="${1:-1000000}"
REPS="${2:-5}"
BUILD_DIR="build"
OUT_DIR="perf-results"

if ! command -v perf >/dev/null 2>&1; then
  echo "Error: Linux perf is not installed or not on PATH." >&2
  exit 1
fi

if [[ ! -x "${BUILD_DIR}/memory_bench" ]]; then
  echo "Build first: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j" >&2
  exit 1
fi

mkdir -p "${OUT_DIR}"

echo "Running all three container benchmarks under perf..."
perf stat -r "${REPS}" \
  -e cycles,instructions,cache-references,cache-misses \
  -o "${OUT_DIR}/perf-stat.txt" \
  "${BUILD_DIR}/memory_bench" "${N}" "${REPS}" \
  2> "${OUT_DIR}/program-stderr.txt" \
  | tee "${OUT_DIR}/benchmark.csv"

echo
echo "Saved output to ${OUT_DIR}/"
echo "Note: these counters cover the whole program (all three cases), not each"
echo "container independently. For per-container counters, use perf record or"
echo "add a command-line filter to the benchmark before making per-container claims."
