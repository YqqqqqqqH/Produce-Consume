#!/bin/bash
# CLI 参数矩阵测试
BIN="./producer_consumer"
PASS=0; FAIL=0

check() {
    local desc="$1"; shift
    if "$@" > /dev/null 2>&1; then
        echo "[PASS] $desc"; ((PASS++))
    else
        echo "[FAIL] $desc"; ((FAIL++))
    fi
}

check "default params run"    $BIN --duration=2 --output=/tmp/cli_default.csv
check "semaphore sync"        $BIN --sync=semaphore --duration=2 --output=/tmp/cli_sem.csv
check "condvar sync"          $BIN --sync=condvar   --duration=2 --output=/tmp/cli_cv.csv
check "lockfree sync"         $BIN --sync=lockfree  --duration=2 --output=/tmp/cli_lf.csv
check "8P8C bufsize=256"      $BIN --producers=8 --consumers=8 --bufsize=256 --duration=2 --output=/tmp/cli_8p8c.csv
check "--help exits 0"        $BIN --help
check "invalid sync exits 1"  bash -c "! $BIN --sync=invalid 2>/dev/null"
check "invalid producers"     bash -c "! $BIN --producers=0 2>/dev/null"
check "CSV has data"          python3 -c "
import csv, sys
rows = list(csv.DictReader(open('/tmp/cli_8p8c.csv')))
sys.exit(0 if rows and float(rows[0]['throughput_items_per_sec']) > 0 else 1)
"

echo "CLI tests: ${PASS} passed, ${FAIL} failed"
[ $FAIL -eq 0 ] && exit 0 || exit 1