"""Append the approved B impact cycle to the preserved A candidate."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--base',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 assert not a.out.exists(),'Preserve earlier candidates'
 shutil.copytree(a.base,a.out);path=a.out/'candidate-manifest.json';m=json.loads(path.read_text());d=m['density']
 assert m['impact_catalog']['schema']==1 and len(m['impact_catalog']['poses'])==8
 for row in m['impact_catalog']['poses']:row['variant']=0
 left=[]
 for f in range(4):
  folder=ROOT/f'assets/modernization/impact-b-animation-v1/f{f}';pkg=json.loads((folder/'manifest.json').read_text());asset=next(x for x in pkg['assets'] if x['density']==d)
  assert hashlib.sha256((folder/asset['file']).read_bytes()).hexdigest()==asset['sha256']
  assert all(x['id']!=asset['id'] and x['file']!=asset['file'] for x in m['assets'])
  shutil.copyfile(folder/asset['file'],a.out/asset['file']);m['assets'].append(asset)
  for row in m['impact_catalog']['poses']:
   if row['frame']==f:left.append(dict(row,variant=1,assets={str(d):asset['id']}))
 m['impact_catalog']['poses']+=left;m['impact_catalog']['schema']=2
 total=sum(x['width']*x['height']*d*d*4 for x in m['assets']);assert total<=64*1024*1024 and len(m['assets'])==489 and len(m['impact_catalog']['poses'])==16
 path.write_text(json.dumps(m,indent=2)+'\n');print(json.dumps(dict(density=d,assets=489,slots=16,bytes=total,sha256=hashlib.sha256(path.read_bytes()).hexdigest())))
