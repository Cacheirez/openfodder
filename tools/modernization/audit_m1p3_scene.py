"""Read-only all-command census and finite-slot audit. No automatic HD admission.

Original snapshots, banks and raster references must remain private.
"""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path
from prepare_player_catalog import contracts as player_contracts, indices, signature
from generate_enemy_pose_table import contracts as enemy_contracts


def sha(data):
    return hashlib.sha256(data).hexdigest()


def player_slots():
    result=[]
    for fmt,actor,sheet,frame,m,hidden,role in player_contracts():
        result.append(dict(format=fmt,type=actor,sheet=sheet,frame=frame,
            segment={'eGFX_IN_GAME':0,'eGFX_IN_GAME2':1}[m[1]], offset=int(m[0],0),
            columns=int(m[4],0),rows=int(m[5],0),modX=int(m[7],0),modY=int(m[8],0),
            palette=int(m[6],0) if fmt==0 else 0,role=role,invisible=hidden))
    return result


def audit(snapshots, reference, candidate):
    manifest=json.loads((candidate/'candidate-manifest.json').read_text())
    rows=[json.loads(p.read_text()) for p in sorted(snapshots.glob('*.json'))]
    assert rows and len(rows)<=4096
    resources={}
    for r in rows:
        assert Path(r['resource_file']).name==r['resource_file']
        data=(snapshots/r['resource_file']).read_bytes()
        assert len(data)<=1024*1024 and sha(data)==r['resource_sha256']
        key=r['resource_sha256']
        if key in resources:
            prior=resources[key][0]
            assert all(prior[k]==r[k] for k in ('format','segment','layout_width','layout_height','planes'))
        resources[key]=(r,data)
    catalogs={name:{(p['format'],p['type'],p['sheet'],p['frame']):p
                    for p in manifest[name]['poses']} for name in ('player_catalog','enemy_catalog')}
    slots={'player_catalog':player_slots(),'enemy_catalog':enemy_contracts()}
    lookup={name:{tuple(s[k] for k in ('format','type','sheet','frame')):s for s in ss} for name,ss in slots.items()}
    observations=Counter();errors=[];details=[]
    for row in rows:
        name='enemy_catalog' if row['role'] in (2,4,6) else 'player_catalog'
        key=tuple(row[k] for k in ('format','type','sheet','frame'))
        slot=lookup[name].get(key)
        width=row['columns'] if row['format']==0 else (row['columns']-1)*16
        raw=indices(resources[row['resource_sha256']][1],row['offset'],width,row['rows'],row['format'],row['layout_height'])
        sig=signature(raw,width,row['rows'])
        if slot and row['role']:
            fields={'segment':'segment','frame_offset':'offset','columns':'columns','rows':'rows',
                    'mod_x':'modX','mod_y':'modY','palette':'palette','role':'role'}
            wrong=[k for k,v in fields.items() if row[k]!=slot[v]]
            if wrong:errors.append(dict(kind='source_metadata',key=key,fields=wrong))
        elif row['role']:
            errors.append(dict(kind='missing_source_slot',key=key,role=row['role']))
        pose=catalogs[name].get(key)
        resources_allowed=manifest[name]['native_resources']
        admitted=any(r['format']==row['format'] and r['segment']==row['segment'] and r['sha256']==row['resource_sha256'] for r in resources_allowed)
        signature_known=bool(pose and sig in pose['native_signatures'])
        observations['resource_admitted' if admitted else 'resource_not_admitted']+=1
        observations['pose_signature_known' if signature_known else 'pose_signature_not_catalogued']+=1
        observations['role_'+str(row['role'])]+=1
        if row['role'] and pose is None:errors.append(dict(kind='missing_catalog_pose',key=key))
        details.append(dict(resource_sha256=row['resource_sha256'],format=row['format'],type=row['type'],
                            sheet=row['sheet'],frame=row['frame'],role=row['role'],signature=sig,
                            resource_admitted=admitted,signature_known=signature_known))
    bank_reports=[]
    for digest,(r,data) in sorted(resources.items()):
        report=dict(sha256=digest,bytes=len(data),format=r['format'],segment=r['segment'],layout_height=r['layout_height'],catalogs={})
        for name,ss in slots.items():
            counter=Counter();examples=[]
            old=next((x for x in manifest[name]['native_resources'] if x['format']==r['format'] and x['segment']==r['segment']),None)
            old_data=(reference/(old['sha256']+'.bin')).read_bytes() if old and (reference/(old['sha256']+'.bin')).exists() else None
            if old_data is not None:assert sha(old_data)==old['sha256']
            for slot in ss:
                key=tuple(slot[k] for k in ('format','type','sheet','frame'))
                if slot['format']!=r['format'] or slot['segment']!=r['segment'] or key not in catalogs[name]:continue
                width=slot['columns'] if r['format']==0 else (slot['columns']-1)*16
                raw=indices(data,slot['offset'],width,slot['rows'],r['format'],r['layout_height'])
                sig=signature(raw,width,slot['rows']);pose=catalogs[name][key]
                counter['slots']+=1;counter['signature_known' if sig in pose['native_signatures'] else 'new_signature']+=1
                if slot.get('invisible') and any(raw):errors.append(dict(kind='hidden_nonzero',bank=digest,key=key))
                if not any(raw):counter['no_write']+=1
                if old_data is not None:
                    prior=indices(old_data,slot['offset'],width,slot['rows'],r['format'],r['layout_height'])
                    changed=sum(a!=b for a,b in zip(raw,prior));mask=sum(bool(a)!=bool(b) for a,b in zip(raw,prior))
                    counter['same_mask' if not mask else 'changed_mask']+=1
                    if changed and len(examples)<6:examples.append(dict(type=slot['type'],sheet=slot['sheet'],frame=slot['frame'],changed_pixels=changed,changed_mask_pixels=mask,total_pixels=len(raw)))
            report['catalogs'][name]=dict(counter,comparison_examples=examples)
        bank_reports.append(report)
    return dict(schema=1,status='PASS census/provenance checks; HD eligibility NOT approved by this audit' if not errors else 'FAIL source-contract checks',
        scope='Stable-palette commands retained before early resolver rejection; replay coverage, not all campaign possibilities',
        metadata=len(rows),observations=dict(observations),banks=bank_reports,errors=errors,
        limitations=['Non-identical native poses require semantic/art correspondence review before candidate extension',
                     'Unknown bank hashes and unknown pose signatures remain rejected','No Source or catalog mutation']),details


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('snapshots','reference','candidate','out','details'):
        p.add_argument('--'+k,type=Path,required=True)
    a=p.parse_args();result,details=audit(a.snapshots,a.reference,a.candidate)
    a.out.write_text(json.dumps(result,indent=2)+'\n')
    a.details.write_text(json.dumps(details,indent=2)+'\n')
    print(result['status'],'metadata',result['metadata'],'banks',len(result['banks']),'errors',len(result['errors']))
    if result['errors']:raise SystemExit(1)
