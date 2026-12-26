"""Qualify the 31 explicitly authorised CD32 M2P1 player poses, preserving art.

Creates a separate local input package. It neither edits the source package nor
admits CC markers, enemies, new banks, new poses or new artwork.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import shutil

from audit_cd32_census import BANKS
from generate_player_pose_table import contracts
from prepare_ground_shadows import require_cd32_ground_shadows
from prepare_player_catalog import indices, signature


WANTED = {(sheet, frame) for sheet in range(0x08, 0x10) for frame in range(3)} | {
    (sheet, 0) for sheet in range(0x10, 0x17)}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def qualify(base, snapshots, out):
    if out.exists():
        raise ValueError('Preserve every previous candidate; use a new output directory')
    original_bytes = base.read_bytes()
    original = json.loads(original_bytes)
    if original['version'] != 4 or original['density'] != 12:
        raise ValueError('This pilot is the accepted 12x package only')
    require_cd32_ground_shadows(original)
    digest, size, height = BANKS[0]
    sources = original['player_catalog']['native_resources']
    if not any(r['format'] == 1 and r['segment'] == 0 and r['sha256'] == digest for r in sources):
        raise ValueError('The CD32 bank must already be approved in the input package')
    bank = snapshots / (digest + '.bin')
    if bank.stat().st_size != size or sha(bank) != digest:
        raise ValueError('Approved native bank changed')
    data = bank.read_bytes()
    manifest = copy.deepcopy(original)
    poses = {(p['format'], p['type'], p['sheet'], p['frame']): p
             for p in manifest['player_catalog']['poses']}
    added = set()
    for fmt, actor, sheet, frame, row, hidden, role in contracts():
        if fmt != 1 or actor != 0 or (sheet, frame) not in WANTED:
            continue
        if hidden or role != 1 or row[1] != 'eGFX_IN_GAME':
            raise ValueError('Authorised visible player slot changed')
        pose = poses[fmt, actor, sheet, frame]
        width, rows = (int(row[4], 0) - 1) * 16, int(row[5], 0)
        raw = indices(data, int(row[0], 0), width, rows, 1, height)
        value = signature(raw, width, rows)
        if value in pose['native_signatures']:
            raise ValueError('Input already qualified; inspect instead of admitting other slots')
        pose['native_signatures'].append(value)
        added.add((sheet, frame))
    if added != WANTED or len(added) != 31:
        raise ValueError('Expected exactly the 31 authorised additions')
    # Compare every other field, including banks, artwork, counters, hidden
    # markers and all other catalogs. Keep existing signature order intact.
    check = copy.deepcopy(manifest)
    for before, after in zip(original['player_catalog']['poses'], check['player_catalog']['poses']):
        key = (after['sheet'], after['frame'])
        if after['format'] == 1 and after['type'] == 0 and key in WANTED:
            if after['native_signatures'][:-1] != before['native_signatures']:
                raise ValueError('An original signature changed')
            after['native_signatures'] = before['native_signatures']
    if check != original:
        raise ValueError('Change outside authorised signatures')
    require_cd32_ground_shadows(manifest)
    files = set()
    for asset in manifest['assets']:
        name = asset['file']
        relative = Path(name)
        if relative.is_absolute() or relative.drive or '..' in relative.parts or ':' in name:
            raise ValueError('Unexpected asset filename')
        files.add(name)
        path = base.parent / name
        expected = asset['width'] * asset['height'] * asset['density'] ** 2 * 4
        if path.stat().st_size != expected or sha(path) != asset['sha256']:
            raise ValueError('Accepted artwork changed')
    out.mkdir(parents=True)
    copied = set()
    for asset in manifest['assets']:
        if asset['file'] in copied:
            continue  # Existing identity aliases can share identical artwork.
        target = out / asset['file']
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(base.parent / asset['file'], target)
        if sha(target) != asset['sha256']:
            raise ValueError('Artwork copy mismatch')
        copied.add(asset['file'])
    target = out / 'candidate-manifest.json'
    target.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    if base.read_bytes() != original_bytes:
        raise ValueError('Original manifest changed')
    print(f'PASS: 31 authorised signatures; {len(files)} artwork files unchanged; '
          f'original={hashlib.sha256(original_bytes).hexdigest()} candidate={sha(target)}; '
          'CC, banks, counts and other catalogs unchanged')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base', 'snapshots', 'out'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    qualify(args.base, args.snapshots, args.out)
