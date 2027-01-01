# Original scalar B-spline evaluation in isolated O2 translation unit

Default OFF `DUKEMP_XBOX_GRANNY_BSPLINE_EVAL_O2`, audited Xbox Granny
only. Original source owner retains Sample, original constructor and
all other code. Build generator extracts the exact original pure
GetWeights/EvaluatePosition/Rotation/Scale region from the pinned
source into a generated build-directory unit; no duplicated authored
formula in production. Final O2, no fast math or contraction. Four
original definitions move into one appended namespace-isolated archive
member; the original constructor identities and external import set
remain unchanged. Every other member identical.

`./build_host.sh LLVM_BIN NEW_OUT` separate O0 reference and O0/O2/Os
candidate compiles, independent ordered Float32 oracle, strictly
increasing ordinary knots, degrees0–3, components3/4/9, bounded
finite synthetic values/signed zero. Actual independent each PASS
414,721 checks / 27,648 cases / 147,456 bit-identical outputs, inputs
and guard bytes unchanged. Actual configured generated target COFF
matches exact expected owner, and strict link preserves all 198
constructor entries and existing imports. Raw code reduction only
1,349B; not a claimed material memory saving or native speedup.
