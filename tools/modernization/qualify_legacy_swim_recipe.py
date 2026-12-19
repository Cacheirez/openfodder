"""Recover one documented legacy direction only after byte-exact C++ re-export."""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image
from reframe_swimming_pose import ROOT,sha,raster
from prepare_swim_scale_direction import player_path


def qualify(direction,crop,placement,candidate):
    path=ROOT/'assets/modernization/swimming-legacy-contracts.json'
    data=json.loads(path.read_text()) if path.exists() else dict(schema=1,poses=[])
    catalog=json.loads((candidate/'candidate-manifest.json').read_text())
    entries=[]
    for frame in (0,1):
        original=player_path(direction,frame);m=json.loads(original.read_text());assert 'source' not in m
        assert not any(c['original_manifest']==original.relative_to(ROOT).as_posix() for c in data['poses'])
        source=original.parent/'source.png';dimensions=Image.open(source).size
        for a in m['assets']:
            expected=(original.parent/a['file']).read_bytes();assert sha(original.parent/a['file'])==a['sha256']
            actual=raster(source,crop,placement,a['density'])
            assert actual==expected, f"Legacy recipe does not reproduce {a['id']}; original preserved"
        native=[dict(format=p['format'],native_signatures=p['native_signatures']) for p in catalog['player_catalog']['poses']
                if p['type']==0 and p['sheet']==0x18+direction and p['frame']==frame]
        assert {p['format'] for p in native}=={0,1}
        entries.append(dict(original_manifest=original.relative_to(ROOT).as_posix(),original_manifest_sha256=sha(original),
            pose=dict(type=0,sheet=0x18+direction,frame=frame),
            source=dict(file='source.png',size=dimensions,mode='RGBA',sha256=sha(source),generator='Original legacy master preserved'),
            export=dict(builder='Existing C++ builders; byte-exact old8x/12x re-export verified',crop=crop,
                placement=dict(zip(('x','y','width','height'),placement)),logical_size=[16,14],native=native),
            native_provenance=dict(candidate_manifest_sha256=sha(candidate/'candidate-manifest.json'),
                note='Existing signed catalog contracts copied, no native bank or art signature altered'),
            old_rgba_byte_exact=True))
    data['poses'].extend(entries);path.write_text(json.dumps(data,indent=2)+'\n')
    return dict(direction=direction,poses=2,derivatives=4,byte_exact=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--direction',type=int,required=True)
    p.add_argument('--crop',type=int,nargs=4,required=True);p.add_argument('--placement',type=int,nargs=4,required=True)
    p.add_argument('--candidate',type=Path,required=True);a=p.parse_args()
    print(json.dumps(qualify(a.direction,a.crop,a.placement,a.candidate)))
