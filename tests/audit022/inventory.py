"""Inventory every tracked candidate file; never equate inventory with semantic review."""
import csv,hashlib,pathlib,subprocess,sys
root=pathlib.Path(sys.argv[1]).resolve()
out=pathlib.Path(sys.argv[2]);out.parent.mkdir(parents=True,exist_ok=True)
def git(*args):
    return subprocess.check_output(['git','-C',str(root),*args])
head=git('rev-parse','HEAD').decode().strip()
base=sys.argv[3]
files=git('ls-files','-z').decode().rstrip('\0').split('\0')
old=set(git('ls-tree','-r','--name-only','-z',base).decode().rstrip('\0').split('\0'))
changed=set(git('diff','--name-only','-z',base,head).decode().rstrip('\0').split('\0'))
with out.open('w',newline='',encoding='utf-8') as f:
    w=csv.writer(f)
    w.writerow(['path','commit','size','sha256','change_vs_v144','semantic_status','inventory_status'])
    for name in files:
        data=(root/name).read_bytes()
        state='ADDED' if name not in old else 'CHANGED' if name in changed else 'UNCHANGED'
        w.writerow([name,head,len(data),hashlib.sha256(data).hexdigest(),state,'NOT VERIFIED','PASS'])
    for name in sorted(old-set(files)):
        w.writerow([name,head,'','','DELETED','NOT VERIFIED','PASS'])
print(f'Inventory: {len(files)} tracked candidate files; {len(changed)} changed paths; semantic review is separate')
