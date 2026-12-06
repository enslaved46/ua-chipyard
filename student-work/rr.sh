#!/usr/bin/env bash
set -e

echo "Starting Version 3 matched benchmarks"

ulimit -s unlimited || true
ulimit -c 16384 || true

SW=/workspace/student-work
CHIPYARD=/workspace/chipyard
SIMDIR="$CHIPYARD/sims/verilator"

SIM_HW="$SIMDIR/simulator-chipyard.harness-ComplexNumAccWConfig"
SIM_SW="$SIMDIR/simulator-chipyard.harness-BaselineConfig"

BUILD_ROOT="$SW/build/matched"
RESULT_ROOT="$SW/results_matched"

BUILD_JOBS=30
MAX_SIM_JOBS=9

mkdir -p "$BUILD_ROOT"
mkdir -p "$RESULT_ROOT"

cd "$CHIPYARD"
source env.sh >/dev/null 2>&1
cd "$SW"

if [ ! -x "$SIM_SW" ]; then
    echo "ERROR: Missing simulator: $SIM_SW"
    exit 1
fi

if [ ! -x "$SIM_HW" ]; then
    echo "ERROR: Missing simulator: $SIM_HW"
    exit 1
fi

# ------------------------------------------------------------
# Phase 1: Configure and compile all 24 binaries
# ------------------------------------------------------------
for VEC_SIZE in 1 50 500 5000; do
    echo "============================================================"
    echo " Building Version 3 tests for VEC_N = ${VEC_SIZE}"
    echo "============================================================"

    for OPERATION in add mul mac; do
        for MODE in sw hw; do
            TARGET="v3_${OPERATION}_${MODE}_N${VEC_SIZE}"
            
            cmake -S "$SW" \
                -B "$BUILD_ROOT/$TARGET" \
                -DTEST_SELECT=v3_matched \
                -DVEC_OP="$OPERATION" \
                -DVEC_MODE="$MODE" \
                -DVEC_N="${VEC_SIZE}" \
                >/dev/null

            cmake --build "$BUILD_ROOT/$TARGET" \
                --target "$TARGET" \
                --parallel "$BUILD_JOBS" \
                >/dev/null
        done
    done

    echo "Compilation completed for N=${VEC_SIZE}"
done

# ------------------------------------------------------------
# Phase 2: Run all 24 simulations, max 10 at once
# ------------------------------------------------------------
echo "============================================================"
echo " Running all simulations (up to ${MAX_SIM_JOBS} concurrently)"
echo "============================================================"

for VEC_SIZE in 1 50 500 5000; do
    for OPERATION in add mul mac; do
        for MODE in sw hw; do
            # Throttle: wait until fewer than MAX_SIM_JOBS are active
            while [ "$(jobs -rp | wc -l)" -ge "$MAX_SIM_JOBS" ]; do
                wait -n
            done

            if [ "$MODE" = "sw" ]; then
                SIM_BIN="$SIM_SW"
            else
                SIM_BIN="$SIM_HW"
            fi

            TARGET="v3_${OPERATION}_${MODE}_N${VEC_SIZE}"
            echo "Launching $TARGET..."

            stdbuf -oL -eL "$SIM_BIN" \
                "$BUILD_ROOT/$TARGET/$TARGET.riscv" \
                >"$RESULT_ROOT/$TARGET.txt" 2>&1 &
        done
    done
done

# Wait for remaining background simulations to finish
wait
echo "All 24 simulations completed"

# ------------------------------------------------------------
# Phase 3: Verify results
# ------------------------------------------------------------
for VEC_SIZE in 1 50 500 5000; do
    for OPERATION in add mul mac; do
        for MODE in sw hw; do
            RESULT_FILE="$RESULT_ROOT/v3_${OPERATION}_${MODE}_N${VEC_SIZE}.txt"

            if ! grep -q "mismatches=0" "$RESULT_FILE"; then
                echo "ERROR: Test failed or mismatch line is missing:"
                echo "$RESULT_FILE"
                tail -n 30 "$RESULT_FILE"
                exit 1
            fi
        done
    done
done

echo
echo "============================================================"
echo " All Version 3 simulations completed successfully"
echo " Results saved in: $RESULT_ROOT"
echo "============================================================"

grep -h -E "^(v3_|RESULT|MAC_RESULT)" \
    "$RESULT_ROOT"/v3_*.txt || true

