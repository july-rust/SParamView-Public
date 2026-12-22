# Qt 6.12.1 package qualification

Run **Qt 6.12.1 application**. Each native job restores its verified SDK once
and packages the same Release executable used for the application suite.
The Windows ZIP includes native CRT DLLs. The macOS ZIP and read-only DMG
carry an ad-hoc signed app. Each target retains its packages and SHA-256
manifest for 14 days. Compare the downloaded inner archives with the
archives section of manifest.json. The files section covers payload content
and symbolic link targets. The outer Actions artifact has its own digest.

The job removes staging, moves the SDK aside and runs from a separate
working directory with system PATH and native QPA. Each copy must match
the staged inventory before and after the packaged demo selftest.
PNG, XLSX and project outputs are retained in the smoke artifact.

These are internal migration checks using the current application version.
Public release requires corresponding Qt sources, final version metadata,
release assets and publication checks. The published 6.8.5 lane remains
available. Ad-hoc signing does not establish publisher identity or notarization.
