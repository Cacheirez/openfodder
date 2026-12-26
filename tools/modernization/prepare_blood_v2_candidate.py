"""Replace all four V1 blood assets in a preserved private candidate; runtime unchanged."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def build(base, out):
    assert not out.exists(), 'Preserve prior candidates'
    shutil.copytree(base, out)
    path = out/'candidate-manifest.json'
    manifest = json.loads(path.read_text())
    assert manifest['version'] == 4 and len(manifest['blood_catalog']['poses']) == 8
    before = json.loads(json.dumps(manifest))
    density = manifest['density']
    for frame in range(4):
        folder = ROOT/f'assets/modernization/blood-v2-animation-v1/f{frame}'
        package = json.loads((folder/'manifest.json').read_text())
        asset = next(a for a in package['assets'] if a['density'] == density)
        raw = (folder/asset['file']).read_bytes()
        assert hashlib.sha256(raw).hexdigest() == asset['sha256']
        assert (asset['width'], asset['height']) == (16, 6)
        old = f'effect-blood-96-f{frame}-{density}x'
        index = next(i for i, a in enumerate(manifest['assets']) if a['id'] == old)
        manifest['assets'][index] = asset
        shutil.copyfile(folder/asset['file'], out/asset['file'])
        for row in manifest['blood_catalog']['poses']:
            if row['frame'] == frame:
                assert row['assets'] == {str(density): old}
                row['assets'] = {str(density): asset['id']}
    assert manifest['player_catalog'] == before['player_catalog'] and manifest['enemy_catalog'] == before['enemy_catalog']
    unchanged = lambda m: [a for a in m['assets'] if not a['id'].startswith('effect-blood-')]
    # V2 IDs also share effect-blood- prefix; every non-blood descriptor remains exact.
    assert unchanged(manifest) == unchanged(before)
    total = sum(a['width']*a['height']*density*density*4 for a in manifest['assets'])
    assert len(manifest['assets']) == 477 and total <= 64*1024*1024
    path.write_text(json.dumps(manifest, indent=2)+'\n')
    print(json.dumps(dict(density=density, assets=477, blood_frames=4, blood_slots=8, bytes=total,
                          manifest_sha256=hashlib.sha256(path.read_bytes()).hexdigest())))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--base', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    a = p.parse_args()
    build(a.base, a.out)
