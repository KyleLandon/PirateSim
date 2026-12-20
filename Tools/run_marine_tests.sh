#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build"

if ! command -v cmake >/dev/null 2>&1; then
  echo "error: cmake is required to build the marine tests" >&2
  exit 1
fi
if ! command -v g++ >/dev/null 2>&1; then
  echo "error: g++ is required to build the marine tests" >&2
  exit 1
fi

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build "${BUILD_DIR}" --parallel
"${BUILD_DIR}/marine_tests"
