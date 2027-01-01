"""Extend only the two audited M1P3 banks, preserving artwork and all old contracts.

Private candidate only. A matching bank hash alone never supplies pose eligibility.
"""
import argparse
import copy
import hashlib
import json
import shutil
from pathlib import Path
from audit_m1p3_scene import player_slots
from generate_enemy_pose_table import contracts as enemy_slots
from prepare_player_catalog import indices, signature

AUDITED={
    0:('3e0bf6247b71ccbbf9ab4a48104a8d680db60b1ff001227a624a39f99166e7c9',53760,336),
    1:('8e20d6f4c1135341a8215fa7fbcb0709ab9a614d4673bd51033ea4d905f62476',40960,256),
}


def build(base,snapshots,out):
    assert not out.exists(),'Preserve earlier candidates'
    old=json.loads((base/'candidate-manifest.json').read_text());m=copy.deepcopy(old)
    assert m['version']==4 and m['density'] in (8,12) and len(m['assets'])==489
    assert m['blood_catalog']['schema']==m['impact_catalog']['schema']==2
    banks={}
    for path in sorted(snapshots.glob('*.json')):
        r=json.loads(path.read_text());segment=r['segment']
        if segment not in AUDITED:raise ValueError('Unexpected segment')
        digest,size,height=AUDITED[segment]
        assert r['resource_sha256']==digest and r['format']==1 and r['layout_width']==320
        assert r['layout_height']==height and r['planes']==4 and r['resource_file']==digest+'.bin'
        if segment not in banks:
            data=(snapshots/r['resource_file']).read_bytes()
            assert len(data)==size and hashlib.sha256(data).hexdigest()==digest
            banks[segment]=(r,data)
    assert set(banks)=={0,1}
    evidence=[]
    for name,slots in [('player_catalog',player_slots()),('enemy_catalog',enemy_slots())]:
        catalog=m[name];poses={tuple(p[k] for k in ('format','type','sheet','frame')):p for p in catalog['poses']}
        for segment,(r,data) in sorted(banks.items()):
            resource=dict(format=1,segment=segment,sha256=r['resource_sha256'])
            assert resource not in catalog['native_resources']
            catalog['native_resources'].append(resource)
            for slot in slots:
                key=tuple(slot[k] for k in ('format','type','sheet','frame'))
                if slot['format']!=1 or slot['segment']!=segment or key not in poses:continue
                pose=poses[key];width=(slot['columns']-1)*16
                raw=indices(data,slot['offset'],width,slot['rows'],1,r['layout_height'])
                sig=signature(raw,width,slot['rows']);empty=not any(raw)
                if name=='enemy_catalog':
                    # Preserve resource-specific no-write semantics; no blank frame gets HD.
                    assert empty==bool(pose['no_write_signatures'])
                    if empty and sig not in pose['no_write_signatures']:pose['no_write_signatures'].append(sig)
                elif slot.get('invisible'):
                    assert empty and not pose['assets']
                elif pose['assets']:
                    assert not empty,'New invisible body needs separate review'
                if sig not in pose['native_signatures']:pose['native_signatures'].append(sig)
                evidence.append(dict(catalog=name,**slot,resource_sha256=r['resource_sha256'],
                    resource_file=r['resource_file'],layout_height=r['layout_height'],
                    native_signature=sig,no_write=empty,assets=copy.deepcopy(pose['assets'])))
    for name in ('blood_catalog','impact_catalog'):
        r,data=banks[1]
        for p in m[name]['poses']:
            if p['format']!=1:continue
            raw=indices(data,2272+p['frame']*2,16,6,1,r['layout_height']);sig=signature(raw,16,6)
            assert any(raw),'Effect must not become an invisible native command'
            if sig not in p['native_signatures']:p['native_signatures'].append(sig)
            evidence.append(dict(catalog=name,format=1,type=p['type'],sheet=150,frame=p['frame'],
                segment=1,offset=2272+p['frame']*2,columns=2,rows=6,modX=0,modY=0,palette=0,role=0,
                resource_sha256=r['resource_sha256'],resource_file=r['resource_file'],layout_height=r['layout_height'],
                native_signature=sig,no_write=False,assets=copy.deepcopy(p['assets']),
                direction=p.get('direction',0),variant=p.get('variant',0)))
    # No artwork, old signature, source metadata or unrelated configuration changes.
    assert m['assets']==old['assets']
    for name in old:
        if name not in ('player_catalog','enemy_catalog','blood_catalog','impact_catalog'):assert m[name]==old[name]
    for name in ('player_catalog','enemy_catalog','blood_catalog','impact_catalog'):
        for before,after in zip(old[name]['poses'],m[name]['poses']):
            assert all(before[k]==after[k] for k in before if k not in ('native_signatures','no_write_signatures'))
            assert set(before['native_signatures'])<=set(after['native_signatures'])
    for a in m['assets']:
        assert Path(a['file']).name==a['file']
        assert hashlib.sha256((base/a['file']).read_bytes()).hexdigest()==a['sha256']
    total=sum(a['width']*a['height']*a['density']**2*4 for a in m['assets'])
    assert total<=64*1024*1024
    shutil.copytree(base,out)
    payload=(json.dumps(m,indent=2)+'\n').encode();(out/'candidate-manifest.json').write_bytes(payload)
    (out/'m1p3-native-evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
    summary=dict(status='Prepared private candidate; technical/runtime qualification pending',density=m['density'],
        assets=len(m['assets']),rgba_bytes=total,evidence_rows=len(evidence),
        manifest_sha256=hashlib.sha256(payload).hexdigest(),artwork_unchanged=True,
        new_resources=[dict(segment=s,sha256=r['resource_sha256']) for s,(r,b) in sorted(banks.items())])
    (out/'m1p3-preparation.json').write_text(json.dumps(summary,indent=2)+'\n')
    print(json.dumps(summary))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('base','snapshots','out'):p.add_argument('--'+k,type=Path,required=True)
    a=p.parse_args();build(a.base,a.snapshots,a.out)
