#!/usr/bin/env bash
# Run from MSYS2 UCRT64: bash scripts/fetch_third_party.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/third_party"
curl -sL "https://raw.githubusercontent.com/mackron/miniaudio/master/miniaudio.h" \
  -o "$ROOT/third_party/miniaudio.h"
echo "Wrote third_party/miniaudio.h"
