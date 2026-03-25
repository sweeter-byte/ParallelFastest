#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-smoke"
DATASET_DIR="${ROOT_DIR}/dataset/yeast"

echo "[validate] Root: ${ROOT_DIR}"

if [[ ! -f "${DATASET_DIR}/yeast.graph" ]]; then
  echo "[validate] Missing dataset: ${DATASET_DIR}/yeast.graph"
  echo "[validate] Download the benchmark dataset and place it under dataset/."
  exit 1
fi

if [[ ! -f "${DATASET_DIR}/yeast_ans.txt" ]]; then
  echo "[validate] Missing query list: ${DATASET_DIR}/yeast_ans.txt"
  exit 1
fi

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}"
cmake --build "${BUILD_DIR}" -j

echo "[validate] Running index-only smoke test"
(
  cd "${BUILD_DIR}"
  ./Fastest -d yeast -x --STRUCTURE X
)

QUERY_LIST="$(mktemp)"
trap 'rm -f "${QUERY_LIST}"' EXIT
head -n 1 "${DATASET_DIR}/yeast_ans.txt" > "${QUERY_LIST}"

echo "[validate] Running one-query smoke test"
(
  cd "${BUILD_DIR}"
  ./Fastest -d yeast -q "${QUERY_LIST}" --STRUCTURE X
)

echo "[validate] Smoke test passed"
