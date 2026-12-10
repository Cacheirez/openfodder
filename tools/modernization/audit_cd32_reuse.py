"""Read-only decoded CD32/demo comparison. Never grants HD eligibility or edits art."""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path
from audit_m1p3_scene import player_slots
from generate_enemy_pose_table import contracts as enemy_slots
from prepare_player_catalog import indices,signature


def sha(b):return hashlib.sha256(b).hexdigest()


def audit(decoded,cd32,candidate):
    metadata=json.loads((decoded/'decoded-metadata.json').read_text())
    assert len(metadata)==8
    resources={}
    for r in metadata:
        assert r['edition'] in ('cd32','demo') and r['file'] in ('junarmy.lbm','juncopt.lbm','junbase.blk','junsub0.blk')
        data=(decoded/(r['edition']+'-'+r['file']+'.bin')).read_bytes()
        assert sha(data)==r['sha256'] and len(data)==r['bytes']
        resources[r['edition'],r['file']]=(r,data)
    # Validate that the extracted decoder reproduces retained real demo banks.
    assert resources['demo','junarmy.lbm'][0]['sha256']=='7a44b4a6dafa1350da974825ea1e2028fd5d3d946f415781966ea1cadc9bb134'
    assert resources['demo','juncopt.lbm'][0]['sha256']=='3dd8d73e4700b42f081f25b25b547b5bd76c9124580ecbd5e01729527e9d8f11'
    m=json.loads((candidate/'candidate-manifest.json').read_text());catalogs={};details=[]
    for name,slots in [('player_catalog',player_slots()),('enemy_catalog',enemy_slots())]:
        poses={tuple(p[k] for k in ('format','type','sheet','frame')):p for p in m[name]['poses']}
        stats=Counter();hidden=[];empty_changes=[];walking=Counter()
        for s in slots:
            key=tuple(s[k] for k in ('format','type','sheet','frame'))
            if s['format']!=1 or key not in poses:continue
            r,data=resources['cd32','junarmy.lbm' if s['segment']==0 else 'juncopt.lbm']
            width=(s['columns']-1)*16
            try:raw=indices(data,s['offset'],width,s['rows'],1,r['height'])
            except AssertionError:stats['bounds_errors']+=1;continue
            pose=poses[key];sig=signature(raw,width,s['rows']);known=sig in pose['native_signatures']
            stats['slots']+=1;stats['signature_known' if known else 'new_signature']+=1
            if s.get('invisible') and any(raw):hidden.append(dict(type=s['type'],sheet=s['sheet'],frame=s['frame']))
            if name=='enemy_catalog' and (not any(raw))!=bool(pose['no_write_signatures']):
                empty_changes.append(dict(type=s['type'],sheet=s['sheet'],frame=s['frame'],cd32_empty=not any(raw),existing_art=bool(pose['assets'])))
            is_walk=(s['type']==0 and 0<=s['sheet']<=7 or s['type']==5 and 0x42<=s['sheet']<=0x49) and s['frame']<=2
            if is_walk:
                walking['slots']+=1;walking['known' if known else 'new_signature']+=1
                if width!=16 or s['rows']!=14:walking['unexpected_geometry']+=1
                if s['type']==0:
                    prior_r,prior_data=resources['demo','junarmy.lbm']
                    prior=indices(prior_data,s['offset'],width,s['rows'],1,prior_r['height'])
                    mask_delta=sum(bool(a)!=bool(b) for a,b in zip(raw,prior))
                    walking['same_transparency_mask' if not mask_delta else 'changed_transparency_mask']+=1
                    walking['maximum_mask_pixel_difference']=max(walking['maximum_mask_pixel_difference'],mask_delta)
            details.append(dict(catalog=name,type=s['type'],sheet=s['sheet'],frame=s['frame'],segment=s['segment'],
                width=width,height=s['rows'],signature=sig,signature_known=known,no_write=not any(raw)))
        catalogs[name]=dict(stats,walking=dict(walking),hidden_assumptions_nonempty=hidden,no_write_classification_changes=empty_changes)
    atlases={ed:b''.join(resources[ed,n][1] for n in ('junbase.blk','junsub0.blk')) for ed in ('cd32','demo')}
    assert len(atlases['cd32'])==len(atlases['demo'])==51072
    assert sha(atlases['demo'])=='93ee8e723700168f3093f480552e432b777769bf2df1f02d9abcedd4a093ad6d'
    equal={i for i in range(399) if atlases['cd32'][i*128:i*128+128]==atlases['demo'][i*128:i*128+128]}
    files={p.name.lower():p for p in cd32.iterdir() if p.is_file()};raw=files['mapm1.map'].read_bytes()
    w=int.from_bytes(raw[84:86],'big');h=int.from_bytes(raw[86:88],'big');assert len(raw)==96+w*h*2
    ids=[int.from_bytes(raw[i:i+2],'big')&511 for i in range(96,len(raw),2)]
    assert all(i<399 for i in ids)
    spawn=files['mapm1.spt'].read_bytes();assert spawn[:4]!=b'RNC\1' and len(spawn)%10==0
    actors=Counter()
    for i in range(0,len(spawn),10):
        x=int.from_bytes(spawn[i+4:i+6],'big',signed=True);y=int.from_bytes(spawn[i+6:i+8],'big',signed=True)
        if x not in (-32768,-1) and y not in (-32768,-1):actors[int.from_bytes(spawn[i+8:i+10],'big')]+=1
    return dict(schema=1,status='PASS bounded comparison; CD32 HD runtime NOT qualified',
        decoded_resources=metadata,decoder='Exact extracted DecodeIFF/fileDeRNC/rnc_crc source bodies and bounded RNC decoder; Linux ASan/UBSan/LSan on all eight resources',
        decoder_control='Two native demo bank hashes and retained terrain atlas hash reproduced exactly',catalogs=catalogs,
        terrain=dict(tile_logical_size=[16,16],atlas_tiles=399,tiles_identical_by_index=len(equal),map_size_tiles=[w,h],
            map_cells=len(ids),distinct_ids=len(set(ids)),cells_using_identical_tiles=sum(i in equal for i in ids),
            differing_used_ids=dict(sorted(Counter(i for i in ids if i not in equal).items())),
            grass_0_identical=0 in equal,grass_0_occurrences=ids.count(0),native_cd32_grass_sha256=sha(atlases['cd32'][:128])),
        initial_map_sprite_types=dict(sorted(actors.items())),
        limitations=['Finite existing catalog slots only; no live CD32 census or replay',
            'Identical geometry/signatures do not grant bank admission or visual acceptance',
            'Nonempty formerly-hidden poses and changed no-write slots prohibit blind whole-catalog reuse',
            'Only original first jungle map selected; no snow/campaign coverage claimed',
            'Original commercial data read only; native decoded files stay private; Source/art/launchers unchanged'],
        recommendation='Prepare a separately qualified bounded CD32 M1P1 diagnostic/pilot with existing art; retain classic scenery and all real-error protections before terrain integration'),details


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('decoded','cd32','candidate','out','details'):p.add_argument('--'+k,type=Path,required=True)
    a=p.parse_args()
    for target in (a.out,a.details):
        if target.resolve().is_relative_to(a.cd32.resolve()):p.error('Preserve original CD32 folder')
    result,details=audit(a.decoded,a.cd32,a.candidate)
    a.out.write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    a.details.write_text(json.dumps(details,indent=2)+'\n')
    print(result['status'],'terrain matches',result['terrain']['cells_using_identical_tiles'],'/',result['terrain']['map_cells'])
