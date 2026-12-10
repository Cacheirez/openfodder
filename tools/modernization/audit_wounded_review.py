"""Read an existing review log: modern wounded bodies and separate native blood."""
import argparse
import collections
import json
from pathlib import Path
from PIL import Image,ImageDraw
from prepare_enemy_blue import sha
from ordered_soldier_coverage import report


def audit(log,snapshots,candidate,out):
    assert not out.exists(), 'Preserve previous audit evidence'
    coverage=report([log]);counts=collections.defaultdict(collections.Counter)
    for row in coverage['entity_states']:
        if row['type'] not in (0,5,23):continue
        for field in ('resolution_keep','resolution_missing','published_presentations'):
            counts[row['type'],row['sheet'],row['frame']][field]+=row.get(field,0)
    rows=lambda actor,lo,hi:[dict(type=t,sheet=s,frame=f,**v) for (t,s,f),v in sorted(counts.items()) if t==actor and lo<=s<=hi]
    ally=rows(0,0x20,0x2f);enemy=rows(5,0x62,0x71);blood=rows(23,0,255)
    catalog=json.loads((candidate/'candidate-manifest.json').read_text());assets={a['id']:a for a in catalog['assets']}
    checked=[];canvas=Image.new('RGB',(4*208,220),(78,86,66));draw=ImageDraw.Draw(canvas)
    for i,(actor,sheet,frame) in enumerate(((0,0x21,0),(0,0x21,1),(5,0x63,0),(5,0x63,1))):
        name='player_catalog' if actor==0 else 'enemy_catalog'
        pose=next(p for p in catalog[name]['poses'] if p['type']==actor and p['format']==1 and p['sheet']==sheet and p['frame']==frame)
        a=assets[pose['assets']['12']];path=candidate/a['file'];assert sha(path)==a['sha256']
        count=counts[actor,sheet,frame]['published_presentations']
        image=Image.frombytes('RGBA',(a['width']*12,a['height']*12),path.read_bytes())
        canvas.paste(image,(i*208+8,28),image)
        draw.text((i*208+4,4),f"{'Aliado' if actor==0 else 'Enemigo'} {sheet:02X}/F{frame} {'HDx'+str(count) if count else 'catalogo,no observado'}",fill='white')
        checked.append(dict(type=actor,sheet=sheet,frame=frame,asset=a['id'],sha256=a['sha256'],observed_presentations=count))
    native=[json.loads(p.read_text()) for p in snapshots.glob('*.json')]
    result=dict(schema=1,status='Read-only technical audit; no visual acceptance or new art',
        log_sha256=sha(log),snapshot_count=len(native),snapshot_slots=sorted({(p['type'],p['sheet'],p['frame']) for p in native}),
        snapshot_limit='Saved native walk metadata only; not screenshots of wounded frames',
        candidate_sha256=sha(candidate/'candidate-manifest.json'),transactions=coverage['attempts'],outcomes=coverage['outcomes'],
        unresolved=coverage['unresolved_commands'],ally_damage=ally,enemy_damage=enemy,blood=blood,
        ally_damage_hd=sum(p['published_presentations'] for p in ally),enemy_damage_hd=sum(p['published_presentations'] for p in enemy),
        blood_kept_classic=sum(p['resolution_keep'] for p in blood),
        player_keeps_or_missing=[dict(type=t,sheet=s,frame=f,**v) for (t,s,f),v in sorted(counts.items())
                                if t==0 and (v['resolution_keep'] or v['resolution_missing'])],
        checked_assets=checked,blood_asset_ids=[a['id'] for a in catalog['assets'] if any(s in a['id'].lower() for s in ('blood','bleed'))])
    out.mkdir(parents=True);canvas.save(out/'wounded-bodies12x.png')
    (out/'coverage.json').write_text(json.dumps(coverage,indent=2)+'\n')
    (out/'audit.json').write_text(json.dumps(result,indent=2)+'\n')
    return {k:result[k] for k in ('transactions','outcomes','unresolved','ally_damage_hd','enemy_damage_hd','blood_kept_classic','checked_assets')}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('log','snapshots','candidate','out'):p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args();print(json.dumps(audit(a.log,a.snapshots,a.candidate,a.out)))
