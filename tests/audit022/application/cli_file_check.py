from pathlib import Path
import tempfile,hashlib,subprocess,sys,csv
root=Path(__file__).resolve().parent
content=(root/'gui/asymmetric.s4p').read_bytes()
with tempfile.TemporaryDirectory() as d, (root/'cli-file-results.csv').open('w',newline='') as fp:
 w=csv.writer(fp);w.writerow(['area','test_id','input','reference','expected','actual','error','criterion','verdict','note'])
 for same in [False,True]:
  src=Path(d)/'source.s4p';src.write_bytes(content);dest=src if same else Path(d)/'trace.csv'
  r=subprocess.run([sys.argv[1],'channel',str(src),'1','2','3','4','IL',str(dest)],capture_output=True,text=True)
  safe=src.read_bytes()==content;ok=safe and ((r.returncode!=0) if same else (r.returncode==0 and dest.exists()))
  w.writerow(['File / Cache','CLI-SOURCE-'+str(int(same)),'channel: same source/output' if same else 'channel: separate CSV','source preservation','unchanged, reject' if same else 'unchanged, success',f'preserved={safe}, rc={r.returncode}, prefix={src.read_bytes()[:22]!r}',int(not ok),'exact','PASS' if ok else 'FAIL','audit-generated throwaway input'])
