"""Original M1/M2 mutation controls and TSan replay, isolated from production."""
import json,os,pathlib,shutil,subprocess,sys,tempfile
repo,build,out=(pathlib.Path(x).resolve() for x in sys.argv[1:4])
out.mkdir(parents=True,exist_ok=True)
cc=['g++','-std=c++20','-O0','-g1','-pthread','-I'+str(repo/'include')]
def core_sources(root):
    paths = (build/'core-sources.txt').read_text(encoding='utf-8').splitlines()
    return [root/path for path in paths]
results={}
def run(name,cmd,expected=None):
    p=subprocess.run([str(x) for x in cmd],capture_output=True,text=True,timeout=240)
    log=p.stdout+p.stderr
    (out/(name+'.log')).write_text(log,encoding='utf-8')
    if expected is None:
        if p.returncode!=0: raise RuntimeError(name+' failed; see log')
    elif not (p.returncode==1 and expected in log):
        raise RuntimeError(name+' failed to reject at original criterion')
def mutate(path,old,new):
    text=path.read_text()
    if text.count(old)!=1:raise RuntimeError('Mutation anchor changed: '+str(path))
    path.write_text(text.replace(old,new))
with tempfile.TemporaryDirectory(prefix='022-quality-') as d:
    tmp=pathlib.Path(d)
    run('M1-original',[build/'si_golden_tests',tmp/'original-golden'])
    run('M2-original',[build/'si_ild_tests'])
    shutil.copytree(repo/'src',tmp/'src')
    mutate(tmp/'src/trace.cpp',': 20 * std::log10(a)',': 10 * std::log10(a)')
    run('M1-build',cc+[*core_sources(tmp),repo/'tests/golden_tests.cpp','-o',tmp/'mutant-golden'])
    run('M1-mutant',[tmp/'mutant-golden',tmp/'mutant-fixtures'],'GOLDEN TEST FAILED: S11 golden return loss')
    results['Q15-02']='PASS'
    mutate(tmp/'src/channel_analysis/ild.cpp','const double residual=value.insertionLossDb[i]-fitted',
           'const double residual=fitted-value.insertionLossDb[i]')
    run('M2-build',cc+[tmp/'src/channel_analysis/ild.cpp',repo/'tests/channel_analysis/ild_tests.cpp',
        build/'libsi_channel_analysis.a',build/'libsi_core.a','-o',tmp/'mutant-ild'])
    run('M2-mutant',[tmp/'mutant-ild'],'ILD FAIL: irregular signed residual')
    results['Q15-03']='PASS'
    (out/'quality-results.json').write_text(json.dumps(results,indent=2)+'\n')
    run('tsan-build',cc+['-fsanitize=thread',*core_sources(repo),repo/'tests/performance_tests.cpp','-o',tmp/'performance-tsan'])
    p=subprocess.run([str(tmp/'performance-tsan')],capture_output=True,text=True,timeout=180,
                     env=dict(os.environ,TSAN_OPTIONS='halt_on_error=1',TMPDIR=str(tmp)))
    log=p.stdout+p.stderr
    (out/'tsan.log').write_text(log,encoding='utf-8')
    if 'WARNING: ThreadSanitizer:' in log:status='FAIL'
    elif p.returncode==0 and 'PASS loaded trace identity' in log:status='PASS'
    elif any(s in log for s in ('unexpected memory mapping','personality','incompatible memory layout')):status='BLOCKED'
    else:status='FAIL'
    results['Q13-02']=status
    (out/'quality-results.json').write_text(json.dumps(results,indent=2)+'\n')
    print(json.dumps(results,indent=2))
    if status=='FAIL':raise SystemExit(1)
