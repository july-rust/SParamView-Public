# 033_07 | Reusing qualified Qt SDKs

Baseline [main run 50243345754](https://github.com/july-rust/SParamView-Public/actions/runs/50243345754)
at f609508. From the timestamps at consecutive step starts, Windows x64 spent
36 min 03 s and Windows ARM64 46 min 38 s building Qt **and the application**.
macOS spent 22 min 37 s on Qt and corresponding source. Runner queue time
and time savings cannot be derived from these step durations alone.

Only full push/PR checks for an already published version can consume SDKs.
Manual builds and unpublished versions use the complete cold path. Documentation
routing, CodeQL, native app builds, RSS, GUI, export and package checks remain.
The original source pins, 35 patch dispositions and combined source fingerprints
are checked even on hits. macOS reconstructs corresponding source each time.

Only main pushes upload a newly built SDK (14 days). A consumer requires a
successful completed main push from the same repository and workflow, matching
run and commit, exact target, runner image, architecture, deployment setting,
Qt scripts and compiler identity. It verifies the GitHub artifact SHA-256 before
unpacking and checks the producer receipt, evidence presence and native binaries.
The upload is a tar inside a ZIP to preserve macOS framework symlinks.
Producer evidence stays under upstream/. The deployment receipt uses current
run coordinates and records sdk_origin and sdk_key on hits. Test counts refer
to the original qualification. The SDK lookup alone receives a read token.

A miss, rejected archive or unavailable API triggers a source build. Cold builds
with a key exercise archive extraction and validation before staging. Inspect
the job summary for cold, rejected or reused and the originating run. The first
successful main build seeds the next compatible run. Compare like-for-like
native step durations after an actual hit. For a clean manual control use
workflow_dispatch. Delete an obsolete SDK artifact to evict it.
