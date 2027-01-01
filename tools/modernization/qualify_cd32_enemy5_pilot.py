"""Prepare only the authorised 24 signatures and two CD32 type-5 bindings.

4B/0 deliberately repeats the current 4B/1 body and linked shadow. DC/0
reuses the current PC guard after exact native-raster equality. No new art.
"""
import argparse
import copy
import json
from pathlib import Path
import shutil

from audit_cd32_census import BANKS
from generate_enemy_pose_table import contracts
from prepare_ground_shadows import require_cd32_ground_shadows
from prepare_player_catalog import indices, signature
from qualify_cd32_player_pilot import sha

WANTED = {(s, 0) for s in range(0x10, 0x17)} | {(0x74, 2), (0xdc, 0)} | {
    (s, f) for s in range(0x75, 0x7a) for f in range(3)}
BASE = '645145b72b5d715535c8abaab7742981db9c5be51cbe84f851d34e37ff79bf9d'


def require_current_art(manifest):
    root = Path(__file__).resolve().parents[2] / 'assets/modernization'
    blue = json.loads((root / 'enemy-blue-pose-art.json').read_text(encoding='utf-8'))
    swim = json.loads((root / 'swimming-scale-art.json').read_text(encoding='utf-8'))
    current = {a['original_id']: a['sha256'] for p in blue['poses']
               for a in p['assets'] if a['density'] == 12}
    current.update({a['id']: a['sha256'] for p in swim['poses']
                    for a in p['assets'] if a['density'] == 12})
    assets = {a['id']: a for a in manifest['assets']}
    for p in manifest['enemy_catalog']['poses']:
        if p['format'] == 1 and p['type'] == 5:
            for identity in p['assets'].values():
                if current.get(identity) != assets[identity]['sha256']:
                    raise ValueError('Enemy body differs from the current blue/swimming registries')


def qualify(base, snapshots, out):
    if out.exists() or sha(base) != BASE:
        raise ValueError('Use the accepted player package and a new output directory')
    original = json.loads(base.read_text(encoding='utf-8'))
    require_cd32_ground_shadows(original)
    result = copy.deepcopy(original)
    poses = {(p['format'], p['type'], p['sheet'], p['frame']): p
             for p in result['enemy_catalog']['poses']}
    banks = {}
    for segment, (digest, size, height) in BANKS.items():
        bank = snapshots / (digest + '.bin')
        if bank.stat().st_size != size or sha(bank) != digest:
            raise ValueError('Approved bank changed')
        if not any(r == dict(format=1, segment=segment, sha256=digest)
                   for r in result['enemy_catalog']['native_resources']):
            raise ValueError('Unqualified native resource')
        banks[segment] = bank.read_bytes(), height
    added = set()
    for s in contracts():
        key = s['sheet'], s['frame']
        if s['format'] != 1 or s['type'] != 5 or key not in WANTED:
            continue
        if not s['produced'] or s['invisible'] or s['role'] != 2:
            raise ValueError('Visible type-5 contract changed')
        raw, height = banks[s['segment']]
        width = (s['columns'] - 1) * 16
        value = signature(indices(raw, s['offset'], width, s['rows'], 1, height), width, s['rows'])
        pose = poses[1, 5, *key]
        if value in pose['native_signatures'] or value not in poses[0, 5, *key]['native_signatures']:
            raise ValueError('Expected a new signature equal to the same PC source slot')
        pose['native_signatures'].append(value)
        added.add(key)
    if added != WANTED or len(added) != 24:
        raise ValueError('Exactly 24 authorised signatures required')
    for target, source in (((1, 5, 0x4b, 0), (1, 5, 0x4b, 1)),
                           ((1, 5, 0xdc, 0), (0, 5, 0xdc, 0))):
        if poses[target]['assets'] or not poses[source]['assets']:
            raise ValueError('Authorised association changed')
        poses[target]['assets'] = copy.deepcopy(poses[source]['assets'])
    check = copy.deepcopy(result)
    for before, after in zip(original['enemy_catalog']['poses'], check['enemy_catalog']['poses']):
        if after['format'] == 1 and after['type'] == 5:
            key = after['sheet'], after['frame']
            if key in WANTED:
                assert after['native_signatures'][:-1] == before['native_signatures']
                after['native_signatures'] = before['native_signatures']
            if key in ((0x4b, 0), (0xdc, 0)):
                after['assets'] = before['assets']
    if check != original:
        raise ValueError('Change outside authorised signatures and associations')
    require_cd32_ground_shadows(result)
    require_current_art(result)
    files = {}
    for a in result['assets']:
        name = Path(a['file'])
        if name.is_absolute() or name.drive or '..' in name.parts or ':' in str(name):
            raise ValueError('Unexpected asset path')
        source = base.parent / name
        if source.stat().st_size != a['width'] * a['height'] * a['density'] ** 2 * 4 or sha(source) != a['sha256']:
            raise ValueError('Accepted artwork changed')
        files[name] = a['sha256']
    out.mkdir(parents=True)
    for name, digest in files.items():
        target = out / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(base.parent / name, target)
        if sha(target) != digest:
            raise ValueError('Artwork copy mismatch')
    target = out / 'candidate-manifest.json'
    target.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    assert sha(base) == BASE
    print(f'PASS: 24 signatures, 2 associations; {len(files)} artwork files unchanged; '
          f'candidate={sha(target)}; all other fields and original unchanged')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base', 'snapshots', 'out'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    qualify(args.base, args.snapshots, args.out)
