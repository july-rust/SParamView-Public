# 033_06 | Post-archive CodeQL review

Baseline 990c488f99edfb1cd2a8da15c205511f87f78a29, after PR #175.
[Processed analyses and live count](https://github.com/july-rust/SParamView-Public/actions/runs/50224476754/job/154905833225)
show 77 open findings, 77 C++ results (2432686487), zero Python and zero Actions.
The [SARIF totals](https://github.com/july-rust/SParamView-Public/actions/runs/50224476754/job/154899839169)
match the [033_04 inventory](033_04_CPP_CodeQL_Review.md) filtered to active files
in every rule. This comparison establishes counts, not continuity of individual IDs.
The 25 archived rows include all four medium assessments.

|Active rule|Count|Disposition|
|---|---:|---|
|poorly-documented-function|17|Documentation warnings. No functional change justified by comment density.|
|equality-on-floats|30|Keep exact knots, JSON integer checks, state keys and test invariants. See trace repair below.|
|include-non-header|19|CMake source partitions with one owning translation unit.|
|declaration-hides-variable|5|ICN list entry and four test locals have distinct scopes.|
|complex-block|3|Long test scenarios. Preserve their coverage.|
|complex-condition|1|CLI arity matches positional accesses and optional arguments.|
|large-parameter|1|Direction builder accepts temporary jobs and copies per direction. No measured performance defect.|
|loop-variable-changed|1|Mapping decoder checks both hex digits before consuming a three-character escape.|

## Trace interpolation near historical finding 980

Exact frequency identity is intentional. The early return bypassed the finite-result
check on direct API calls. A probe returned an imaginary NaN at the first, middle
and last knots. The crop entry point already validates inputs. No invalid file
acceptance was demonstrated. Separately, cropping a finite trace between opposite
signed maximum doubles at its midpoint threw a non-finite sample error because the
difference overflowed. This is a synthetic numerical boundary.

Check exact samples too. Use component-wise linear interpolation with the original
formula for ordinary values and C++20 lerp for extreme finite components. Keep
the sorted frequency precondition. Core tests cover both components, the midpoint,
quarter point, non-finite knots and stored negative zero. Linux C++20 core suite
passed 1,147 assertions. No alert dismissal, query change or COM execution.
