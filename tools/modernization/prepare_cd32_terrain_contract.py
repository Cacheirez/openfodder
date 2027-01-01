"""Pin one real CD32 M1P1 grass cell. Native pixels remain in private input.

This is a binding contract, not HD rendering or visual acceptance. Byte offsets
refer to the retained native map (0x60-byte header, two bytes per map tile).
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct


def sha(b):
    return hashlib.sha256(b).hexdigest()


def prepare(snapshot, output):
    assert not output.exists(), 'Preserve previous contracts'
    s=json.loads(snapshot.read_text())
    c=s['context']
    assert s['format']==1 and c['map_width']==19 and c['map_bytes']==666
    assert c['map_sha256']=='beaa98ceb501a08a0cb710dde361b9d7a7be16c08a411c229b15d7f18d27b13f'
    assert Path(s['base_file']).name==s['base_file']
    bank=(snapshot.parent/s['base_file']).read_bytes()
    assert len(bank)==s['base_bytes']==51072 and sha(bank)==s['base_sha256']
    rows={y:i for i,y in enumerate(sorted({t['y'] for t in s['tiles']}))}
    columns={}
    matches=[]
    for order,t in enumerate(s['tiles']):
        row=rows[t['y']]
        col=columns.get(row,0)
        columns[row]=col+1
        offset=c['map_offset_bytes']+row*19*2+col*2
        if offset==192:
            matches.append(dict(t,order=order,map_offset_bytes=offset))
    assert len(matches)==1
    t=matches[0]
    assert t['id']==t['start_x']==t['start_y']==0 and (t['x'],t['y'])==(208,48)
    indices=bytes(sum(((bank[p*32+y*2+x//8]>>(7-x%8))&1)<<p for p in range(4))
                  for y in range(16) for x in range(16))
    palette=b''.join(struct.pack('<I',v) for v in s['colors'][:16])
    result=dict(schema=1,status='PASS native contract only; HD runtime and Miguel review pending',
        scope=dict(edition='Cannon Fodder CD32 original',campaign='Cannon Fodder',mission=1,phase=1,
                   map='mapm1',map_width=19,map_height=15,map_sha256=c['map_sha256']),
        fragment=dict(tile_id=0,map_offset_bytes=192,map_x=10,map_y=2,logical_size=[16,16],
                      first_observed=t,selection='One fixed original grass cell; never all tile-0 instances'),
        native=dict(atlas_sha256=sha(bank),atlas_bytes=len(bank),atlas_full_tiles=len(bank)//128,
                    tile_planar_sha256=sha(bank[:128]),tile_indices_sha256=sha(indices),
                    palette16_le32_sha256=sha(palette),draws=len(s['tiles']),
                    distinct_ids=len({v['id'] for v in s['tiles']}),layer_order=s['layer_order'],
                    surface_size=[s['surface_width'],s['surface_height']]),
        art=dict(manifest='assets/modernization/terrain-grass-000-v1/manifest.json',
                 reuse=True,new_art=False,source_sha256='980726284e08c95ad200896703a7f783c207f776618d5825a615642c7e3bf5bb',
                 rgba8_sha256='42389e17e46513ea9c46ecb20211973587643032a1120e88cfdc49276c54fd56',
                 rgba12_sha256='d55fc0cc310f62c4367d19a8927ad4ac3644ad178307caae43f1abc4d1b3cb44',
                 added_bytes8=65536,added_bytes12=147456,total_bytes8=26939904,total_bytes12=60614784),
        rules=['Opt-in; original classic route independent',
               'Native map byte identity plus edition/campaign/phase guard',
               'Retain map byte offset in presentation commands; no simulation change',
               'Native clear and every tile in original order; no final-image overlay',
               'Later writes erase HD cells even for equal color/zero; Save/Restore retains them',
               'No invented shadow; native actor/object shadow turns unchanged',
               'Partially cropped first native row remains verified classic: its planar stepping differs from full canonical tile',
               'Invalid resource/geometry/budget/SDL failure rejects to full classic scene',
               'No increased memory cap; measure CPU-cell and resident-art costs',
               'Compare 0/1/N presentation state traces and targeted composition/rejection sanitizers before review'])
    output.write_text(json.dumps(result,indent=2)+'\n')
    print('PASS: one grass cell, map (10,2), byte offset192; native atlas',sha(bank),'; private contract',output.name)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--snapshot',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    a=p.parse_args()
    prepare(a.snapshot,a.out)
