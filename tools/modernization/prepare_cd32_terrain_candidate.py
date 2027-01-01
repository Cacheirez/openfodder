"""Private copy of the qualified actor candidate plus one existing grass asset."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil


def prepare(base, art, out):
    assert not out.exists(), 'Preserve actor candidate and previous runs'
    manifest=json.loads((base/'candidate-manifest.json').read_text())
    d=manifest['density']
    reference=json.loads((art/'manifest.json').read_text())
    asset=next(a for a in reference['export']['assets'] if a['density']==d)
    assert len(manifest['assets'])==486 and asset['width']==asset['height']==16 and asset['opaque']
    blob=(art/asset['file']).read_bytes()
    assert len(blob)==256*d*d*4 and hashlib.sha256(blob).hexdigest()==asset['sha256']
    total=sum(a['width']*a['height']*a['density']**2*4 for a in manifest['assets'])+len(blob)
    assert total < 64*1024*1024
    out.mkdir(parents=True)
    for a in manifest['assets']:
        src=base/a['file'];assert hashlib.sha256(src.read_bytes()).hexdigest()==a['sha256']
        dest=out/a['file'];dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest)
    name='terrain/'+asset['file'];dest=out/name;dest.parent.mkdir();dest.write_bytes(blob)
    manifest['assets'].append({k:asset[k] for k in ('id','density','width','height','sha256')})
    manifest['assets'][-1]['file']=name
    manifest['terrain_fragment']=dict(version=1,asset=asset['id'])
    (out/'candidate-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('PASS private candidate',d,'x: 487 existing assets,',total,'resident RGBA bytes')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('base','art','out'):p.add_argument('--'+key,type=Path,required=True)
    a=p.parse_args();prepare(a.base,a.art,a.out)
