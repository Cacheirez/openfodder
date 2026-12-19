"""Overlay only the32qualified existing swimmers; preserve all runtime catalogs."""
import argparse
import copy
import json
import shutil
from pathlib import Path
from PIL import Image,ImageDraw
from prepare_enemy_blue import ROOT,sha
from reframe_swimming_pose import pose_manifest


def build(previous,out):
    assert not out.exists(), 'Preserve every previous candidate'
    registry=json.loads((ROOT/'assets/modernization/swimming-scale-art.json').read_text())
    assert registry['counts']==dict(poses=32,derivatives=64)
    expected={(s,f) for s in list(range(0x18,0x20))+list(range(0x5a,0x62)) for f in (0,1)}
    assert {(p['sheet'],p['frame']) for p in registry['poses']}==expected
    replacements={};masters=[]
    for pose in registry['poses']:
        path=ROOT/pose['manifest'];m=json.loads(path.read_text());old=pose_manifest(ROOT/pose['original_manifest'])
        assert m['pose']==old['pose'] and m['export']['native']==old['export']['native']
        assert m['export']['placement']['y']+m['export']['placement']['height']==old['export']['placement']['y']+old['export']['placement']['height']
        source=(path.parent/m['source']['file']).resolve();assert sha(source)==old['source']['sha256']==m['source']['sha256']
        masters.append(dict(sheet=pose['sheet'],frame=pose['frame'],sha256=sha(source)))
        by_id={a['id']:a for a in old['assets']}
        for a in m['assets']:
            assert a['id'] not in replacements and (a['width'],a['height'])==(16,14)
            assert sha(path.parent/a['file'])==a['sha256']
            replacements[a['id']]=(path.parent,a,by_id[a['id']])
    assert len(replacements)==64
    plans=[];summaries={};consumed=set()
    for density in (8,12):
        base=previous/f'{density}x';old=json.loads((base/'candidate-manifest.json').read_text());m=copy.deepcopy(old)
        paths={};leaves={};count=0
        for a in m['assets']:
            original=copy.deepcopy(a);source=base/a['file'];assert sha(source)==a['sha256']
            if a['id'] in replacements:
                directory,new,before=replacements[a['id']]
                assert a['sha256']==before['sha256']
                assert all(a[k]==new[k] for k in ('width','height','density','file'))
                source=directory/new['file'];a['sha256']=new['sha256'];count+=1;consumed.add(a['id'])
            restored=copy.deepcopy(a);restored['sha256']=original['sha256'];assert restored==original
            assert a['file'] not in leaves or leaves[a['file']]==a['sha256'], 'Shared-file conflict'
            leaves[a['file']]=a['sha256'];paths[a['file']]=source
        assert count==32 and len(m['assets'])==473
        assert all(m[key]==old[key] for key in ('version','density','bindings','player_catalog','enemy_catalog'))
        total=sum(a['width']*a['height']*density*density*4 for a in m['assets']);assert total<=64*1024*1024
        summaries[str(density)]=dict(changed_descriptors=count,assets=473,asset_bytes=total,unchanged_descriptors=441)
        plans.append((density,base,m,paths))
    assert consumed==replacements.keys()
    out.mkdir(parents=True)
    for density,base,m,paths in plans:
        target=out/f'{density}x';target.mkdir()
        for name,source in paths.items():shutil.copyfile(source,target/name)
        for name in ('native-evidence.json','missing-art.json'):shutil.copyfile(base/name,target/name)
        (target/'candidate-manifest.json').write_text(json.dumps(m,indent=2)+'\n')
        assert all(sha(target/a['file'])==a['sha256'] for a in m['assets'])
        summaries[str(density)]['manifest_sha256']=sha(target/'candidate-manifest.json')
    canvas=Image.new('RGB',(8*208,4*210),(78,86,66));draw=ImageDraw.Draw(canvas)
    for pose in registry['poses']:
        ally=pose['sheet']<0x40;direction=pose['sheet']-(0x18 if ally else 0x5a);row=(0 if ally else 2)+pose['frame']
        p=ROOT/pose['manifest'];m=json.loads(p.read_text());a=next(a for a in m['assets'] if a['density']==12)
        im=Image.frombytes('RGBA',(192,168),(p.parent/a['file']).read_bytes());x=direction*208;y=row*210
        draw.text((x+4,y+4),f"{'Aliado' if ally else 'Enemigo'} {pose['sheet']:02X}/F{pose['frame']}",fill='white');canvas.paste(im,(x+8,y+28),im)
    canvas.save(out/'all-swimming12x.png')
    result=dict(schema=1,status='Asset/master/native catalog/budget invariants PASS; composition/replay/review pending',
        poses=32,derivatives=64,masters=masters,densities=summaries,
        guarantee='Only32swimassetSHAs/pixels per density changed; all other descriptors/files and both catalogs unchanged',
        previous=str(previous),out=str(out))
    (out/'integration.json').write_text(json.dumps(result,indent=2)+'\n')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--previous',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();r=build(a.previous,a.out);print(json.dumps({k:v for k,v in r.items() if k!='masters'}))
