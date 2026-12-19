"""Private diagnostics for observed death continuity and swimming scale; no asset edits."""
import argparse
import collections
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw
from ordered_soldier_coverage import report


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def audit(log, snapshots, candidate, out):
    assert not out.exists(), 'Preserve prior diagnostic evidence'
    coverage = report([log])
    native = [json.loads(p.read_text()) for p in snapshots.glob('*.json')]
    manifest = json.loads((candidate/'candidate-manifest.json').read_text())
    assets = {a['id']: a for a in manifest['assets']}
    assert manifest['density'] == 12
    counts = collections.defaultdict(collections.Counter)
    scenes = collections.defaultdict(set)
    for row in coverage['entity_states']:
        key = row['type'], row['sheet'], row['frame']
        scenes[row['type']].add(row['scene'])
        for field in ('resolution_keep', 'resolution_missing', 'published_presentations'):
            counts[key][field] += row.get(field, 0)
    observed = lambda actor,lo,hi: [dict(type=t,sheet=s,frame=f,**v)
        for (t,s,f),v in sorted(counts.items()) if t==actor and lo<=s<=hi]
    data = dict(schema=1, scope='Miguel20261203 gameplay diagnostic; no acceptance or asset edits',
        log_sha256=sha(log), snapshot_count=len(native),
        snapshot_slots=sorted({(x['type'],x['sheet'],x['frame']) for x in native}),
        candidate_sha256=sha(candidate/'candidate-manifest.json'),
        outcomes=coverage['outcomes'], unresolved=coverage['unresolved_commands'],
        player_keeps_or_missing=[dict(type=t,sheet=s,frame=f,**v) for (t,s,f),v in sorted(counts.items())
                                if t==0 and (v['resolution_keep'] or v['resolution_missing'])],
        observed_player_damage=observed(0,0x20,0x2f), observed_player_fall=observed(0,0xb0,0xbf),
        floating_dead=observed(27,0,255), player_scenes=sorted(scenes[0]),floating_dead_scenes=sorted(scenes[27]),
        swimming=[])
    canvas = Image.new('RGB',(8*208,4*210),(78,86,66)); draw = ImageDraw.Draw(canvas)
    for group,(catalog,actor,start) in enumerate((('player_catalog',0,0x18),('enemy_catalog',5,0x5a))):
        for direction in range(8):
            for frame in (0,1):
                pose = next(p for p in manifest[catalog]['poses'] if p['format']==1 and p['type']==actor
                            and p['sheet']==start+direction and p['frame']==frame)
                asset = assets[pose['assets']['12']]; path = candidate/asset['file']
                assert sha(path)==asset['sha256']
                image = Image.frombytes('RGBA',(asset['width']*12,asset['height']*12),path.read_bytes())
                alpha=image.getchannel('A'); bbox=alpha.point(lambda x:255 if x>=128 else 0).getbbox()
                data['swimming'].append(dict(type=actor,sheet=start+direction,frame=frame,asset=asset['id'],
                    bbox_12=bbox,bbox_logical=[v/12 for v in bbox],
                    alpha_pixels=sum(v>=128 for v in alpha.tobytes()),
                    published_presentations=counts[actor,start+direction,frame]['published_presentations']))
                x=direction*208;y=(group*2+frame)*210
                draw.text((x+5,y+5),f"{'Player' if actor==0 else 'Enemy'} {start+direction:02X}/F{frame}",fill='white')
                canvas.paste(image,(x+8,y+28),image)
    out.mkdir(parents=True)
    canvas.save(out/'swimming-actual12x.png')
    (out/'coverage.json').write_text(json.dumps(coverage,indent=2)+'\n')
    (out/'diagnostic.json').write_text(json.dumps(data,indent=2)+'\n')
    return data


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('log','snapshots','candidate','out'):
        p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args();d=audit(a.log,a.snapshots,a.candidate,a.out)
    print(json.dumps({k:v for k,v in d.items() if k not in ('snapshot_slots','swimming','observed_player_damage','observed_player_fall')}))
