"""Verify actual candidate runtime inventory and all direct local guide links."""
import argparse,hashlib,json,pathlib,re,subprocess,zipfile
from urllib.parse import urlsplit,unquote
p=argparse.ArgumentParser()
p.add_argument('mode',choices=['stage','windows-zip','mac-runtime'])
p.add_argument('repo',type=pathlib.Path);p.add_argument('target',type=pathlib.Path);p.add_argument('evidence',type=pathlib.Path)
a=p.parse_args()
repo=a.repo.resolve();target=a.target.resolve();a.evidence.parent.mkdir(parents=True,exist_ok=True)
def digest(b):return hashlib.sha256(b).hexdigest()
guides=[repo/'docs/USER_GUIDE_EN.md',repo/'docs/USER_GUIDE_KO.md']
paths=set(guides)
for guide in guides:
    for ref in re.findall(r'!?\[[^\[\]]*\]\(([^)\s]+)\)',guide.read_text(encoding='utf-8-sig')):
        u=urlsplit(ref)
        if u.scheme or not u.path:continue
        path=(guide.parent/unquote(u.path)).resolve()
        if not path.is_file() or not path.is_relative_to(repo):raise SystemExit('Missing/unsafe direct guide target '+ref)
        if not (path.is_relative_to(repo/'docs') or path.name in ('README.md','README_EN.md','README_KO.md')):
            raise SystemExit('Unexpected guide target '+ref)
        paths.add(path)
required={path.relative_to(repo).as_posix():path.read_bytes() for path in paths}
modules=[]
if a.mode=='stage':
    for name,data in required.items():
        dest=target/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
    actual={name:(target/name).read_bytes() for name in required}
elif a.mode=='windows-zip':
    import pefile
    with zipfile.ZipFile(target) as z:
        actual={name:z.read(name) for name in required}
        names={pathlib.PurePosixPath(name).name.lower() for name in z.namelist() if not name.startswith('tests/')}
        for name in z.namelist():
            if not name.lower().endswith(('.exe','.dll')) or name.startswith('tests/'):continue
            data=z.read(name);pe=pefile.PE(data=data,fast_load=True)
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT'],pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT']])
            imports=sorted({i.dll.decode('ascii').lower() for field in ('DIRECTORY_ENTRY_IMPORT','DIRECTORY_ENTRY_DELAY_IMPORT') for i in getattr(pe,field,[])})
            modules.append(dict(path=name,machine=hex(pe.FILE_HEADER.Machine),sha256=digest(data),
                                bundled_imports=[x for x in imports if x in names],external_imports=[x for x in imports if x not in names]))
            pe.close()
        for name in ('qt6core.dll','qt6gui.dll','qt6widgets.dll','qt6network.dll','qt6svg.dll','msvcp140.dll','vcruntime140.dll'):
            if name not in names:raise SystemExit('Missing actual runtime '+name)
        missing=[(m['path'],x) for m in modules for x in m['external_imports']
                 if x.startswith(('qt6','msvcp140','vcruntime140','concrt140','vccorlib140'))]
        if missing:raise SystemExit('Unbundled Qt/MSVC runtime imports: '+str(missing))
        if names.intersection({'libstdc++-6.dll','libgcc_s_seh-1.dll','libwinpthread-1.dll','libssp-0.dll'}):
            raise SystemExit('Unexpected MinGW runtime in MSVC package')
        for name in ('LICENSE','COPYRIGHT.txt','third_party/NOTICE.txt','third_party/Qt-LICENSES/LGPL-3.0-only.txt','third_party/NanumGothic-OFL.txt','fonts/NotoSansJP-OFL.txt'):
            if not z.read(name):raise SystemExit('Missing legal resource '+name)
else:
    for f in sorted(target.rglob('*')):
        if f.is_symlink() or not f.is_file():continue
        if 'Mach-O' not in subprocess.check_output(['file','-b',str(f)],text=True):continue
        arch=subprocess.check_output(['lipo','-archs',str(f)],text=True).strip()
        if arch!='arm64':raise SystemExit('Wrong Mach-O architecture '+arch)
        modules.append(dict(path=str(f.relative_to(target)),architecture=arch,sha256=digest(f.read_bytes()),
                            linked=subprocess.check_output(['otool','-L',str(f)],text=True).splitlines()[1:]))
    if not modules:raise SystemExit('No Mach-O runtime modules')
    actual={name:(target/'Contents/Resources'/name).read_bytes() for name in required}
for name,data in required.items():
    if actual[name]!=data:raise SystemExit('Guide target byte mismatch: '+name)
a.evidence.write_text(json.dumps(dict(mode=a.mode,status='PASS',direct_guide_targets=len(required),
    guide_target_hashes={n:digest(b) for n,b in sorted(required.items())},runtime_modules=modules,
    scope='Direct guide links and actual binary inventory only; transitive source links, external links and legal compliance separate'),indent=2)+'\n')
print('PASS:',a.mode,len(required),'guide targets;',len(modules),'binary modules inventoried')
