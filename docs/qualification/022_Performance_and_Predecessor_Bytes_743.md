# 022 — CI 743 evidence retention and predecessor byte audit

## Verified results on 0d53976587c76a6fb5b24e7287529aa536139ae8

[CI #743](https://github.com/july-rust/SParamView-Public/actions/runs/46568000220) passed all ten nonpublication jobs. Qt/source audit #9, CodeQL #98, file-preservation #52 passed. Normal and ASan/UBSan/float-cast-overflow: 78/78 each. Core original ID replay PASS including all 107 network IDs. The original 93 GUI/CLI IDs passed in the separate Linux job.

Downloaded core artifact 15448204533, SHA-256 5bfea7f16c4a1868b90cc43ebfec244cad069fa90421c5b07ee069b7e943d03f. Verified that the newly retained original cache CSV has 90 unique workload/trial/variant/operation rows, SHA-256 fa2c09d7d53cbcffa38a5b04b652d70ddf83ffaccf308cd0888eb55c621ebdbc. Compared source/trace hashes, dimensions, per-case trial coverage, output schema and exit statuses. CI confirmed 30 analytical S21 checks and 15 byte-identical output pairs. Median wall-time ratios for the 15 original workloads: 0.9926 to 1.0300 (not a user-approved SLA). ICN large-workload median ratios 1.8437 to 2.0976, consistent with additional continuous-spectrum quadrature work. Do not hide this cost or assume native/real-file performance acceptance. Documentation summary: 112 Markdown files, 813 link references, zero missing/unsafe, 11 matching image hashes, 12 identical display equations in each guide, no forbidden macro.

## Predecessor release bytes

The immutable baseline contains eight official releases and 155 assets (1,108,912,040 bytes), all with SHA-256 metadata. The existing release-predecessor guard compares tag object, release identity and asset IDs/sizes/digests. The prior automatic metadata check passed, but metadata comparison is not a fresh byte download. Local network resolution of github.com is unavailable in the working container.

Add a separate contents:read exact-head CI job to download one existing release at a time into a new temporary folder, compare actual names, bytes and SHA-256 against the pinned baseline, delete temporary downloads, and repeat the original metadata checks after all releases. Persist a CSV with one row per downloaded asset and a summary that remains INCOMPLETE until 155/155 and all 1,108,912,040 bytes match; a hash mismatch is FAIL. No publication, upload of release binaries, tag modification or release modification. Local synthetic checks confirmed valid content, same-size tampering, size mismatch, missing/extra assets and symlink rejection; CI also exercises duplicate/unsafe baseline-name rejection. Actual byte audit is pending until the new job completes and its artifact is independently checked.

## Open gates

Original private S36P files remain inaccessible (76 numerical rows). Full semantic source review, native real-data performance, complete legal/prose/current-screenshot review and exact final version qualification remain open. No version bump, final receipt, merge, tag or release.
