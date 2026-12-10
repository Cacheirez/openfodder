"""Append all four blood frames to a preserved finite candidate; private output only."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def build(base, out, workspace):
    assert not out.exists(), 'Preserve earlier candidates'
    shutil.copytree(base, out)
    path = out/'candidate-manifest.json'
    manifest = json.loads(path.read_text())
    assert manifest['version'] == 4 and 'blood_catalog' not in manifest
    density = manifest['density']
    folders = [ROOT/'assets/modernization/blood-f0-v1'] + [ROOT/f'assets/modernization/blood-f1-3-v1/f{f}' for f in (1, 2, 3)]
    ids = {}
    for frame, folder in enumerate(folders):
        package = json.loads((folder/'manifest.json').read_text())
        asset = next(a for a in package['assets'] if a['density'] == density)
        raw = (folder/asset['file']).read_bytes()
        assert hashlib.sha256(raw).hexdigest() == asset['sha256']
        assert all(a['id'] != asset['id'] and a['file'] != asset['file'] for a in manifest['assets'])
        shutil.copyfile(folder/asset['file'], out/asset['file'])
        manifest['assets'].append(asset)
        ids[frame] = asset['id']
    audit = json.loads((ROOT/'docs/modernization/evidence/blood-contract-v1.json').read_text())
    poses, evidence = [], []
    for row in audit['frames']:
        fmt, frame = row['format'], row['frame']
        poses.append(dict(format=fmt, type=23, sheet=150, frame=frame,
                          native_signatures=[row['signature']], assets={str(density): ids[frame]}))
        directory = workspace/f'player-harvest-{"amiga" if fmt else "pc"}'/'snapshots'
        meta = next(json.loads(p.read_text()) for p in directory.glob('*.json')
                    if json.loads(p.read_text()).get('resource_sha256') == row['resource_sha256'])
        assert dict(format=fmt, segment=1, sha256=row['resource_sha256']) in manifest['player_catalog']['native_resources']
        evidence.append(dict(row, resource_file=meta['resource_file'], layout_height=meta['layout_height']))
    assert len(poses) == 8
    manifest['blood_catalog'] = dict(schema=1, density=density, poses=poses)
    total = sum(a['width']*a['height']*density*density*4 for a in manifest['assets'])
    assert total <= 64*1024*1024
    path.write_text(json.dumps(manifest, indent=2)+'\n')
    (out/'blood-native-evidence.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps(dict(density=density, assets=len(manifest['assets']), bytes=total, blood_slots=len(poses))))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('base', 'out', 'workspace'):
        p.add_argument('--'+key, type=Path, required=True)
    a = p.parse_args()
    build(a.base, a.out, a.workspace)
