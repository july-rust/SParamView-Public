"""Scoped offline documentation integrity gate (019 relative links and image declarations)."""
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
from urllib.parse import unquote, urlsplit


def check(root, out):
    root = root.resolve()
    out.mkdir(parents=True, exist_ok=True)
    links, images, equations, forbidden = [], [], {}, []
    docs = sorted(root.rglob('*.md'))
    for p in docs:
        rel = p.relative_to(root).as_posix()
        text = p.read_text(encoding='utf-8-sig')
        if '\\operatorname' in text:
            forbidden.append(rel)
        for line, value in enumerate(text.splitlines(), 1):
            for ref in re.findall(r'!?\[[^\[\]]*\]\(([^)\s]+)\)', value):
                u = urlsplit(ref)
                if u.scheme or not u.path:
                    status = 'external_or_anchor'
                else:
                    target = (p.parent / unquote(u.path)).resolve()
                    status = 'present' if target.is_relative_to(root) and target.exists() else 'missing_or_unsafe'
                links.append((rel, line, ref, status))
        if rel in ('docs/USER_GUIDE_EN.md', 'docs/USER_GUIDE_KO.md'):
            equations[rel] = re.findall(r'\$\$(.+?)\$\$', text, flags=re.S)
    declaration = (root / 'docs/images/README.md').read_text(encoding='utf-8-sig')
    for name, w, h, expected in re.findall(r'\| \x60([^\x60]+\.png)\x60 \| (\d+) × (\d+) \| \x60([a-f0-9]{64})\x60', declaration):
        data = (root / 'docs/images' / name).read_bytes()
        size = struct.unpack('>II', data[16:24])
        got = hashlib.sha256(data).hexdigest()
        images.append((name, int(w), int(h), *size, expected, got,
                       data[:8] == b'\x89PNG\r\n\x1a\n' and size == (int(w), int(h)) and got == expected))
    for name, header, rows in (
        ('markdown-links.csv', ('source', 'line', 'target', 'status'), links),
        ('guide-image-hashes.csv', ('filename', 'declared_width', 'declared_height', 'actual_width', 'actual_height', 'declared_sha256', 'actual_sha256', 'match'), images)):
        with (out / name).open('w', newline='', encoding='utf-8') as f:
            writer = csv.writer(f)
            writer.writerow(header)
            writer.writerows(rows)
    missing = sum(r[-1] == 'missing_or_unsafe' for r in links)
    required = {f'{i:02d}' for i in range(1, 16)}
    declared = {r[0] for r in images}
    guide_images = [
        re.findall(r'!\[[^\]]*\]\(images/([^/)]+\.png)\)', (root / path).read_text(encoding='utf-8-sig'))
        for path in equations
    ]
    image_ok = (len(images) == len(required) and {name[:2] for name in declared} == required
                and declared == {p.name for p in (root / 'docs/images').glob('*.png')}
                and all(len(names) == len(declared) and set(names) == declared for names in guide_images)
                and all(r[-1] for r in images))
    math_ok = len(equations) == 2 and len(equations.get('docs/USER_GUIDE_EN.md', [])) == 12 and equations.get('docs/USER_GUIDE_EN.md') == equations.get('docs/USER_GUIDE_KO.md')
    passed = not missing and image_ok and math_ok and not forbidden
    summary = dict(status='PASS' if passed else 'FAIL', markdown_count=len(docs), links=len(links), missing_or_unsafe=missing,
                   matching_images=sum(r[-1] for r in images), display_equation_count={k: len(v) for k, v in equations.items()},
                   identical_display_equations=math_ok, forbidden_macro_files=forbidden,
                   scope='offline relative paths, screenshot declared bytes/dimensions, identical paired formula source; external URLs, rendering, prose semantics and current screenshots separate')
    (out / 'documentation-summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(summary, indent=2))
    return passed


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('Usage: check_docs.py SOURCE_ARCHIVE_TREE OUTPUT_DIRECTORY')
    raise SystemExit(0 if check(Path(sys.argv[1]), Path(sys.argv[2])) else 1)
