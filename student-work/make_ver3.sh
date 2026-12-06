SW=/workspace/student-work

for op in add mul mac; do
  for n in 50 500 5000; do
    for mode in sw hw; do
      tag="v3_${op}_${mode}_N${n}"
      bdir="$SW/build/matched/$tag"

      cmake -S "$SW" -B "$bdir" \
        -DTEST_SELECT=v3_matched \
        -DVEC_OP="$op" \
        -DVEC_MODE="$mode" \
        -DVEC_N="$n"

      cmake --build "$bdir" --target "$tag"
    done
  done
done
