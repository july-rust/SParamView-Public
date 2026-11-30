"""Strict CLI integer/arity checks, source and prior CSV byte preservation."""
import hashlib, os, pathlib, subprocess, sys, tempfile
cli=pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix="sparamview-cli-ports-") as d:
    root=pathlib.Path(d); src=root/'original.s2p'; dst=root/'trace.csv'
    src.write_bytes(b'# Hz S RI R 50\n1 .1 0 .8 0 .6 0 .2 0\n2 .1 0 .8 0 .6 0 .2 0\n')
    source_sha=hashlib.sha256(src.read_bytes()).hexdigest()
    env=dict(os.environ,TMPDIR=d,TMP=d,TEMP=d)
    def run(args):
        return subprocess.run([str(cli),*map(str,args)],env=env,capture_output=True,text=True,timeout=30)
    sentinel=b'previous csv must survive\n'; checks=0
    def reject(args):
        global checks
        dst.write_bytes(sentinel); p=run(args)
        assert p.returncode==1 and 'runtime error:' not in p.stderr and 'AddressSanitizer' not in p.stderr, (args,p.returncode,p.stderr)
        assert dst.read_bytes()==sentinel and hashlib.sha256(src.read_bytes()).hexdigest()==source_sha, args
        assert not list(root.glob('SParamView-cli-session-*')), args
        checks+=1
    for token in ('1junk','1.5','0junk','-2147483648','2147483648','4294967296','-1','-2','+1',' 1','1 ','','NaN','0','3'):
        reject(['trace',src,token,1,dst])
        reject(['trace',src,1,token,dst])
    for token in ('1junk','1.5','0junk','-2147483648','2147483648','4294967296','-1','-2','+1',' 1','1 ','','NaN'):
        for i in range(4):
            ports=['1','0','2','0']; ports[i]=token
            reject(['channel',src,*ports,'IL',dst])
    for args in (['inspect'],['bogus',src],['inspect',src,root/'cache','extra'],
                 ['trace',src,1,1,dst,root/'cache','extra'],
                 ['channel',src,1,0,2,0,'IL',dst,'reference','extra']):
        reject(args)
    p=run(['trace',src,2,1,dst]); assert p.returncode==0,p.stderr
    assert dst.read_text().splitlines()==['Frequency_Hz,Real,Imaginary','1,0.80000000000000004,0','2,0.80000000000000004,0']
    p=run(['channel',src,1,0,2,0,'IL',dst]); assert p.returncode==0,p.stderr
    assert abs(float(p.stdout.split('worst=')[1].splitlines()[0])-20*__import__('math').log10(.8))<1e-12
    p=run(['channel',src,1,0,0,0,'RL',dst]); assert p.returncode==0,p.stderr
    assert abs(float(p.stdout.split('worst=')[1].splitlines()[0])+20)<1e-12
    assert run(['--help']).returncode==0 and run([]).returncode==0
    assert hashlib.sha256(src.read_bytes()).hexdigest()==source_sha
    assert not list(root.glob('SParamView-cli-session-*'))
    print(f'PASS: {checks} rejected CLI inputs; valid trace/IL/near-only RL and help controls; source SHA-256 {source_sha}')
