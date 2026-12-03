# 024_03 — bounded residual source audit

Start HEAD: `c1f683a3f822b25614d26ef30708dbabcefcf1c8`. PR #142, issue #143. Existing five workflows on this head report success (#767, CodeQL #123, preservation #76, native #15, source #33). No new local Qt test execution: this environment lacks Qt6 and direct GitHub DNS. Connector source reads succeeded.

## APP-05 — self-unreadable oversized project/preset output

023 added a 16 MiB read limit to project and preset JSON. The exact start-HEAD save callers serialized and committed bytes without checking that same limit. A generated JSON object above the budget could overwrite an existing readable project with a file the reader rejects; dirty state would then be cleared. Source-confirmed mismatch, not a locally executed GUI reproduction. The patch enforces the existing read budget before constructing/opening ProtectedSaveFile, for both project and preset. It does not change format, numeric algorithms, or the read budget. Existing localized size errors retained.

Existing v124_gui_bounded_json expanded to verify exact budget accepted, budget + 1 rejected, actual project save failure preserves previous bytes and dirty state, oversized new destination remains absent, normal save/load control. CI execution pending; no PASS claim. Preset caller shares guard; direct preset GUI invocation not independently executed here. Test intentionally uses synthetic metadata, no user files. A rejected project can still be edited/saved after reducing size; no silent truncation. Existing files above the read limit remain outside supported input policy.

## Register reconciliation

022 register retains historical 24 scoped defect regression passes, DOC-01/DOC-02 partial, SEC-01 open at 022 freeze, and two physical-limit rows. 024_01 issue comment 7359279233 supersedes SEC-01 for scoped candidate security/runtime (not exact final release). 024_02 matrix and issue comment 7370672280 retain native hardware, memory, profiling and macOS 12 gates; #767 subsequently reports success. No complete semantic coverage claim. DOC-01/DOC-02, original private 76 numerical rows, final release and all unresolved qualification gates stay open. New APP-05 implementation/qualification pending, no merge or publication.
