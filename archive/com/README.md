# Historical research archive

For supported analyses, see the [English user guide](../../docs/USER_GUIDE_EN.md). Keep archived identifiers and fixture names unchanged when citing earlier results.

COM development and calculation are discontinued. The supported advanced
analyses are ILD, generic ICN and simulated NRZ Eye. Do not register an
engine, execute archived tests, calculate COM, or include these files in
current builds, packaging or release qualification.

The [012_43 freeze](https://github.com/july-rust/SParamView-Public/blob/v1.5.1/docs/Release_Scope_Stabilization_012_43.md) hid
the feature but kept numerical targets. This archive supersedes that policy.
The [last full tree](https://github.com/july-rust/SParamView-Public/tree/e4fb6ce73be01c1a4e7b7228135da664e32f1920)
preserves the original context, including mixed files. Each of 125 dedicated
files retains its original bytes and relative path here with an added .txt
suffix. The 28 sources and 28 headers include the dedicated package,
two-port and mixed-mode network helpers. The remaining files are 46 test
and fixture files, 13 scripts, three oracle tools and seven workflow files.
[Research notes](https://github.com/july-rust/SParamView-Public/blob/v1.5.1/docs/Channel_Analysis_COM_012_09.md) and qualification
records are available in the tagged snapshot.

The current library contains common, ILD, ICN and Eye only. The former
fourth GUI ID stays invalid. The 31 C++ and three Python CTest registrations
for COM are retired. The mixed numerical replay retains 106 ILD and ICN
checks and drops COM-known and COM-unknown. Their IDs plus the 106 retained
IDs reproduce the original 108-ID fingerprint. The public audit now covers
399 core and 93 GUI IDs. The 76 private rows remain separate.

The [033_04 snapshot](../../docs/qualification/033_04_CPP_CodeQL_Review.md)
included 25 findings on archived paths, including all four medium assessments.
These are historical observations. No numerical repairs are planned.
Existing release tags and previously published packages remain unchanged.
