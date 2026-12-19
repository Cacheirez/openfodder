"""Append four bullet-impact assets to a preserved directional-blood candidate."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def build(base, out):
    assert not out.exists(), 'Preserve previous candidates'
    old = json.loads((base/'candidate-manifest.json').read_text())
    assert old['version'] == 4 and len(old['assets']) == 481 and 'impact_catalog' not in old
    assert old['blood_catalog']['schema'] == 2 and len(old['blood_catalog']['poses']) == 16
    shutil.copytree(base, out)
    manifest = json.loads(json.dumps(old))
    density = manifest['density']
    ids = {}
    for frame in range(4):
        folder = ROOT/f'assets/modernization/bullet-impact-animation-v1/f{frame}'
        package = json.loads((folder/'manifest.json').read_text())
        assert package['pose'] == dict(type=6, sheet=150, frame=frame)
        asset = next(a for a in package['assets'] if a['density'] == density)
        assert hashlib.sha256((folder/asset['file']).read_bytes()).hexdigest() == asset['sha256']
        assert all(a['id'] != asset['id'] and a['file'] != asset['file'] for a in manifest['assets'])
        shutil.copyfile(folder/asset['file'], out/asset['file'])
        manifest['assets'].append(asset)
        ids[frame] = asset['id']
    rows = json.loads((base/'blood-native-evidence.json').read_text())
    assert len(rows) == 8
    manifest['impact_catalog'] = dict(schema=1, density=density, poses=[
        dict(format=r['format'], type=6, sheet=150, frame=r['frame'],
             native_signatures=[r['signature']], assets={str(density): ids[r['frame']]}) for r in rows])
    assert all(manifest[key] == old[key] for key in old if key != 'assets')
    assert manifest['assets'][:481] == old['assets']
    total = sum(a['width']*a['height']*density*density*4 for a in manifest['assets'])
    assert total <= 64*1024*1024 and len(manifest['assets']) == 485
    path = out/'candidate-manifest.json'
    path.write_text(json.dumps(manifest, indent=2)+'\n')
    (out/'impact-native-evidence.json').write_text(json.dumps(rows, indent=2)+'\n')
    print(json.dumps(dict(density=density, assets=485, bytes=total, slots=8,
                         sha256=hashlib.sha256(path.read_bytes()).hexdigest())))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    build(args.base, args.out)
