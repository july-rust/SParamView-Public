# 022 — Independent package and offline documentation checkpoint, CI 742

All ten nonpublication jobs of [CI #742](https://github.com/july-rust/SParamView-Public/actions/runs/46561436446) passed. Core 78/78 and ASan/UBSan 78/78; all original 494 nonprivate IDs passed within the revised EYE-01 criterion. Qt/source #8, CodeQL #97 and Audit #51 passed. Candidate 3a4c1d3d1c35101d64a567d6599595be6519fad8 and CI synthetic merge cf366c0b69b943df785f20259f152d1293eef0ed both have exact Git tree 0421481e55e42e3f9a76308df810d58c26894b11.

## Actual downloaded package bytes

Independently downloaded and SHA-256 verified twelve workflow artifacts (including both original Windows package archives and their staged-directory exports, actual macOS ZIP/DMG, native receipts, cross ARM64 receipts, source, core and Linux GUI). Extracted five actual ZIP payloads and verified package inventory, members and architectures; matched native user-package smoke receipts to exact inner package SHA-256. Windows stage-directory artifacts contain QA files by design; their member maps match the actual QA ZIPs, not the slim user ZIPs. Slim ZIPs exclude QA binaries. Mac DMG byte hash and size agree with the sidecar and mounted native CI receipt; no local DMG mount on Linux.

| Package | Bytes | Files | Executable/DLL or Mach-O modules | SHA-256 |
|---|---:|---:|---:|---|
| Windows x64 user ZIP | 32104089 | 216 | 31 | d6986ddb6c00264e46e2b9003e6df5a8a5bc9d323b6de4930333f3c4e96023d0 |
| Windows x64 QA ZIP | 49421608 | 287 | 98 | 14e849c58fc6a5cf3a288aa5d7411762dd5e69c9da2b1216f881234a42ef175a |
| Windows ARM64 user ZIP | 20726379 | 213 | 28 | 47c6c892dbffb2c3bf2bcec5f8e68fd786da97b580ca4adc3dd049fd19bcf5e5 |
| Windows ARM64 QA ZIP | 37204967 | 284 | 95 | 65698e2087886fbf08147cd26b5846b45f9465da4f779bfabfe5147be7969b31 |
| macOS ZIP | 20582916 | 148 | 13 | c0db153938a4cf70bf470dddf16879da27ebd80f10d277e704c800c982737e24 |
| macOS DMG | 23096230 | — | — | e10a38ea65c0b1799aeb2389c560da20e848afd43bdea276cdec7d8e1a6f36d0 |

PE machine codes x64 0x8664 and ARM64 0xaa64 checked for all executable/DLL members. macOS Mach-O CPU 0x0100000c checked on all 13 regular modules; hash equality to both extracted and mounted runtime inventories. All five ZIPs contain 40 direct guide targets and 47 sample/legal resource files, including project license, Qt notices, both font licenses, and demo inputs. On Windows the compared text files differ from git archive only in CRLF line endings; binary resources match byte-for-byte. Exact staged Windows guide hashes match CI inventory, and macOS resources match source directly. No duplicate or traversing ZIP member paths found. This is a package-content/architecture/receipt check, not a new native execution or a legal compliance certification. Full prior-release byte audit and final v1.4.5 packages remain pending.

## Documentation

Original 019 offline scanner against exact #742 snapshot: 111 Markdown files, 811 inline link references, zero missing relative paths, 11 declared screenshots match dimensions and SHA-256, 12 display equations per guide, no forbidden math macro. Two formula pairs were semantically identical with different TeX typography; unified Korean equation strings to English canonical strings. New strict offline check tested locally on this modified snapshot: PASS; mutated screenshot bytes and missing relative link negative controls rejected. CI now scans archived tracked source and uploads CSV and JSON evidence. Scope excludes external URL reachability, transitive link closure in portable packages, rendered GitHub math and full prose audit. Actual #742 native ARM64 combined Eye PNG (1200x1476) visually inspected: all three graph headings and absolute-delay limitation readable; historical guide image remains explicitly historical until updated from a qualified final capture.

## Remaining gates

Raw CSV for the five original cache workloads was omitted by #742 artifact upload, though log confirms all 90 paired rows and checks; fixed path, rerun required. Private S36P bytes unavailable; no 76-row PASS. Native real-data interactive performance, full source semantic audit, final legal and documentation review, prior release asset byte recheck and exact v1.4.5 qualification remain mandatory. No release authorization or receipt issued.
