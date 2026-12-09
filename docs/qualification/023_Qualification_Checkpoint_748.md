# 023 — CI #748 and SEC-01 trial disposition

Candidate 8dff81985a08ab71c82691bd9efae8fb65a35144. RELEASE BLOCKED.

- CI #748: all ten nonpublication jobs SUCCESS, publisher skipped. Actual native ARM64 log confirms `PASS bounded_json` (job 142480663318). CodeQL #103 and file preservation #57 SUCCESS.
- Source/Qt #14 FAILED on the upstream patch trial. Exact downloaded artifact 15462597480 SHA-256 6bda18993e7391cc329cae197a4d389360f20b58f0e6a5d3a0a7da75b9e2b766 matched job log. Official source archive availability, source/static, Qt 6.8.2 replay and predecessor byte checks are distinct from patch applicability.
- 10/18 patches applied to 6.8.3 trial source, eight failed. Failure paths: CVE-2025-6338 qx509_schannel_p.h; CVE-2025-5992 qcolortransfergeneric_p.h; CVE-2026-19248 qdom.cpp; CVE-2026-82292 qdomhelpers.cpp; CVE-2025-10728 tst_qsvgrenderer.cpp; CVE-2026-8168 parts 0001 qsvgstyle_p.h, 0002 qsvgtinydocument.cpp and 0003 qsvgstructure.cpp. Neither passing nor failing application proves CVE closure. Original failed trial evidence is retained, not reclassified.
- Public Qt 6.8.5 LGPL source announced October 2026: https://lists.qt-project.org/pipermail/announce/2026-October/000659.html ; official tag v6.8.5-lts-lgpl. Public source availability does not imply a prebuilt SDK or fully patched runtime. Qt 6.8 platform policy: https://doc.qt.io/qt-6.8/supported-platforms.html . Do not narrow macOS support.
- The new separate 6.8.5 diagnostic job obtains the public official tag, checks exact advertised commit, pins all 18 prior patch hashes, saves failed patch bytes and exact conflict source, and distinguishes forward application, reverse-context match and failure. The original 6.8.3 source delivery job returns to its original source-availability-only scope; the security diagnostic has its own failure gate. No waiver or patched release build. Remaining advisory coverage (including CVE-2026-78253, 96432, 105946 and 116337), third-party SBOM and actual binary applicability still require review.
- Private S36P data byte access is still blocked; original 019 evidence ZIP recovered previously. The 76 physical rows remain BLOCKED. Full source semantic review, native direct ARM64 build, actual native workload/memory, documentation/licensing and exact final v1.4.5 gates remain unqualified.

Sources: https://github.com/july-rust/SParamView-Public/actions/runs/46598141763 ; https://github.com/july-rust/SParamView-Public/actions/runs/46598141726/job/142472317958 ; https://wiki.qt.io/List_of_known_vulnerabilities_in_Qt_products .

No main merge, version change, tag or publication. All original publisher receipt requirements remain.
