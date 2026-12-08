"""024_32: isolated QtCore-only native diagnostic, never a product build."""
import hashlib
import json
import pathlib
import subprocess
import sys
import difflib

from qt_685_source_build import validate_source
from qt_685_native_build import normalized_diff, DIFFS
from qt_685_additional_trial import collect

PIN = "feb9556bde250306b5a1157aaccb76106844909e"
COMBINED = "cd691f8ece069381aff62464a43e6bdd9e07f76f6aadf8c7cac7215bac5811fe"
FILES = [
    "src/corelib/tools/qhash.h",
    "src/widgets/kernel/qapplication.cpp",
    "src/widgets/styles/qstylesheetstyle.cpp",
    "src/widgets/styles/qstylesheetstyle_p.h",
]
def checked(cmd, cwd=None):
    return subprocess.check_output(cmd, cwd=cwd)
def replace_once(text, before, after):
    if text.count(before) != 1:
        raise ValueError("Unmatched or ambiguous source anchor: " + before)
    return text.replace(before, after, 1)
def main():
    src, evidence = map(lambda x: pathlib.Path(x).resolve(), sys.argv[1:3])
    q = src / "qtbase"
    if checked(["git", "rev-parse", "HEAD"], q).decode().strip() != PIN:
        raise ValueError("Qtbase revision mismatch")
    security = evidence / "qt-security"
    validate_source(src, security)
    for module, expected in DIFFS.items():
        if normalized_diff(security / (module + "-build-source.diff")) != expected:
            raise ValueError("Baseline patch diff mismatch: " + module)
    additional = security / "additional-patches"
    if collect(q, additional) != 0:
        raise ValueError("Additional Qtbase patches failed")
    if normalized_diff(additional / "qtbase-additional-trial.diff") != COMBINED:
        raise ValueError("Combined Qtbase diff mismatch")
    out = evidence / "source"
    out.mkdir(parents=True, exist_ok=True)
    rows = []
    for f in FILES:
        upstream = checked(["git", "show", "HEAD:" + f], q)
        patched = (q / f).read_bytes()
        for label, b in [("upstream", upstream), ("patched", patched)]:
            (out / (label + "-" + pathlib.Path(f).name)).write_bytes(b)
            rows.append(dict(path=f, kind=label, sha256=hashlib.sha256(b).hexdigest()))
    (out / "provenance.json").write_text(json.dumps(rows, indent=2))
    (out / "revision.txt").write_bytes(checked(["git", "rev-parse", "HEAD", "HEAD^{tree}"], q))
    p = q / FILES[0]
    old = p.read_text()
    s = replace_once(old, "class tst_QHash; // for befriending",
        """#include <cstdint>
struct Q32Key;
extern "C" void q32_event(int, std::uintptr_t, std::size_t) noexcept;
class tst_QHash; // for befriending""")
    # Only this unique control key has enabled tracing. QtCore and control
    # compile from the same instrumented header, no second template definition.
    s = replace_once(s, "    QtPrivate::RefCount ref = {{1}};\n", """    QtPrivate::RefCount ref = {{1}};
    static constexpr bool q32Target = std::is_same_v<Key, ::Q32Key>;
    template<typename... A> static Data *q32Create(A&&... a)
    {
        Data *p = new Data(std::forward<A>(a)...);
        if constexpr (q32Target)
            ::q32_event(1, reinterpret_cast<std::uintptr_t>(p), sizeof(Data));
        return p;
    }
    static void q32Delete(Data *p) noexcept
    {
        if constexpr (q32Target) {
            auto address = reinterpret_cast<std::uintptr_t>(p);
            delete p;
            ::q32_event(4, address, 0);
        } else {
            delete p;
        }
    }
    bool q32Up() noexcept
    {
        bool r = ref.ref();
        if constexpr (q32Target)
            ::q32_event(2, reinterpret_cast<std::uintptr_t>(this), ref.atomic.loadRelaxed());
        return r;
    }
    bool q32Down() noexcept
    {
        bool r = ref.deref();
        if constexpr (q32Target)
            ::q32_event(3, reinterpret_cast<std::uintptr_t>(this), ref.atomic.loadRelaxed());
        return r;
    }
""")
    a = s.index("    static Data *detached(Data *d)")
    b = s.index("    void clear()", a)
    chunk = s[a:b]
    for x,y,n in [
        ("return new Data;", "return q32Create();",1),
        ("return new Data(size);","return q32Create(size);",1),
        ("new Data(*d);","q32Create(*d);",1),
        ("new Data(*d, size);","q32Create(*d, size);",1),
        ("d->ref.deref()","d->q32Down()",2),
        ("delete d;","q32Delete(d);",2),
    ]:
        if chunk.count(x)!=n: raise ValueError("Data anchor "+x)
        chunk=chunk.replace(x,y)
    s=s[:a]+chunk+s[b:]
    a=s.index("\nclass QHash\n")
    b=s.index("\nclass QMultiHash\n",a)
    chunk=s[a:b]
    for x,y,n in [
        ("d(new Data(list.size()))","d(Data::q32Create(list.size()))",1),
        ("d->ref.ref()","d->q32Up()",1),
        ("o->ref.ref()","o->q32Up()",1),
        ("d->ref.deref()","d->q32Down()",3),
        ("delete d;","Data::q32Delete(d);",3),
    ]:
        if chunk.count(x)!=n: raise ValueError("QHash anchor "+x)
        chunk=chunk.replace(x,y)
    chunk=replace_once(chunk, "    inline QHash() noexcept = default;", """    std::uintptr_t q32Pointer() const noexcept
    {
        static_assert(Data::q32Target, "diagnostic control only");
        return reinterpret_cast<std::uintptr_t>(d);
    }
    inline QHash() noexcept = default;""")
    s=s[:a]+chunk+s[b:]
    p.write_text(s)
    (out/"instrumentation.diff").write_text("".join(difflib.unified_diff(
        old.splitlines(True),s.splitlines(True),fromfile="patched/qhash.h",tofile="diagnostic/qhash.h")))
    (out/"instrumented-qhash.h").write_text(s)
    (out/"coverage.txt").write_text(
        "CONTROL TYPE ONLY: QHash<Q32Key,int>. Data creation/deletion and ref operations; "
        "single-threaded tested constructor/copy/detach/clear/destruction paths. "
        "Not QtWidgets/QRenderRule, not all QHash methods, not malloc-zone census. "
        "Allocation event is successful C++ Data construction; free event follows delete. "
        "Object pointers observed at explicit control checkpoints, not general reference graph.\n")
if __name__=="__main__":
    main()
