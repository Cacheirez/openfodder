"""Re-export an existing swimming master at a reviewed scale; never edit master pixels."""
import argparse
import copy
import json
import os
import re
import subprocess
import tempfile
from pathlib import Path
from PIL import Image
from prepare_enemy_blue import ROOT, sha

BUILDERS = Path('C:/Users/migue/.codex/visualizations/2026/11/06/01a1b328-fed4-7e22-8351-edd56f133b83/openfodder-d3-crops')


def pose_manifest(path):
    m=json.loads(path.read_text(encoding='utf-8'))
    if 'source' in m:return m
    contracts=json.loads((ROOT/'assets/modernization/swimming-legacy-contracts.json').read_text())
    c=next(c for c in contracts['poses'] if c['original_manifest']==path.relative_to(ROOT).as_posix())
    assert sha(path)==c['original_manifest_sha256'] and sha(path.parent/'source.png')==c['source']['sha256']
    return {**m,'pose':c['pose'],'source':c['source'],'export':c['export']}


def raster(source,crop,placement,density):
    x,y,width,height=placement;d=density
    with tempfile.TemporaryDirectory(prefix='openfodder-swim-raster-') as scratch:
        header=Path(scratch)/'pixels.hpp'
        subprocess.run([str(BUILDERS/'openfodder_batch_builder.exe'),str(source),str(header),str(d),'PlayerPose',
            *map(str,crop),str(x),str(width),str(height)],check=True,stdout=subprocess.DEVNULL)
        values=[int(v) for v in re.findall(r'(\d+)u',header.read_text())];assert len(values)==16*14*d*d
        raw=bytes(v for c in values for v in ((c>>16)&255,(c>>8)&255,c&255,c>>24))
    shift=(14-y-height)*d*16*d*4;assert not any(raw[:shift])
    return (raw[shift:]+bytes(shift))[:16*14*d*d*4]


def export(original, out, crop, placement):
    assert not out.exists(), 'Preserve every previous export'
    before=pose_manifest(original); source=(original.parent/before['source']['file']).resolve()
    assert sha(source)==before['source']['sha256']
    assert (0x18<=before['pose']['sheet']<=0x1f or 0x5a<=before['pose']['sheet']<=0x61) and before['pose']['frame'] in (0,1)
    assert len(crop)==4 and 0<=crop[0]<crop[2]<=Image.open(source).width and 0<=crop[1]<crop[3]<=Image.open(source).height
    x,y,width,height=placement
    assert all(type(v)==int for v in placement) and 0<=x<x+width<=16 and 0<=y<y+height<=14
    revised=copy.deepcopy(before); revised['previous_art_export']=copy.deepcopy(before['export'])
    revised['export']['crop']=crop
    revised['export']['placement']=dict(x=x,y=y,width=width,height=height)
    assert revised['export']['native']==before['export']['native']
    out.mkdir(parents=True)
    revised['source']['file']=Path(os.path.relpath(source,out)).as_posix()
    revised['scale_correction']=dict(original_manifest=original.relative_to(ROOT).as_posix(),
        original_source_sha256=sha(source),native_canvas_unchanged=[16,14],
        purpose='Match validated walking anatomy; avoid fitting body to long wave tail',
        derivative_alpha='Intentionally changes with art framing/scale; source alpha/RGB and native signatures unchanged',
        acceptance='Internal prototype; Miguel visual review required')
    with tempfile.TemporaryDirectory(prefix='openfodder-swim-scale-') as scratch:
        for asset in revised['assets']:
            d=asset['density']; assert (asset['width'],asset['height'])==(16,14)
            raw=raster(source,crop,placement,d)
            dest=out/asset['file'];dest.write_bytes(raw);asset['sha256']=sha(dest)
            Image.frombytes('RGBA',(16*d,14*d),raw).save(dest.with_suffix('.png'))
            alpha=raw[3::4]
            assert any(alpha) and all(not a or x*d<=i%(16*d)<(x+width)*d and y*d<=i//(16*d)<(y+height)*d for i,a in enumerate(alpha))
    assert sha(source)==before['source']['sha256']
    revised['status']='Swimming scale prototype, native contract preserved; not activated in a candidate'
    (out/'manifest.json').write_text(json.dumps(revised,indent=2)+'\n')
    return dict(sheet=before['pose']['sheet'],frame=before['pose']['frame'],source_sha256=sha(source),
        crop=crop,placement=revised['export']['placement'],assets=len(revised['assets']))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--original',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--crop',type=int,nargs=4,required=True);p.add_argument('--placement',type=int,nargs=4,required=True)
    a=p.parse_args();print(json.dumps(export(a.original.resolve(),a.out.resolve(),a.crop,a.placement)))
