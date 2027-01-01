# Same-owner pure bone lookup reuse

Default-off optional audited Xbox Granny `DUKEMP_XBOX_GRANNY_BONE_BINDING_ALIAS`
reuses the immediately preceding original first-match FindBone only
when the actual skeleton objects are identical. All distinct-owner
lookups, original sentinel logic, original Inverse/Multiply and
allocation/order remain untouched. Existing known ordinary callsites
pass the same skeleton three times; lookup work could reduce 3 to 1,
not a measured whole-game performance change.

`./build_host.sh LLVM_BIN NEW_OUT` uses exact original source name
comparison, FindBone and Build with positive synthetic arrays and
rest-tag transform arithmetic. O0/O2/Os actual PASS 225,505 checks,
960 cohorts, 46,896 versus 31,200 lookups, 648,638 versus 431,631 name
comparisons, exact independent first-match oracle and unchanged math
call trace/arguments. Not a whole skeletal numeric rendering proof.
Pinned OFF reproduces original exactly; ON same symbols/constructor,
only one of 86 namespace-isolated Granny members changes. Native speed
and normal gameplay comparison pending.
