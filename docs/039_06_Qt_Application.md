# Qt 6.12.1 application build

Run **Qt 6.12.1 application** on the selected ref. Changes to the application
qualification workflow, driver or CMake guard also run the matrix on PRs.
Use manual dispatch for source-only changes during migration to avoid duplicating
release CI. The [SDK](039_03_Qt_SDK.md) must already exist for every native runner.
A missing SDK or a different Qt version or directory stops the build.

Each runner builds the Release application and two GUI tests with Ninja.
Check the executable architecture, native platform startup, demo load, 144 quick
results, RL and NEXT comparisons, project save/reload, PNG signatures and XLSX
archive integrity. Run channel window and header controls tests. Smoke artifacts
are retained for 14 days and logs record SDK and executable hashes.
This qualification uses the restored development libraries. Deployment,
corresponding source and the published 6.8.5 rollback path remain separate.
