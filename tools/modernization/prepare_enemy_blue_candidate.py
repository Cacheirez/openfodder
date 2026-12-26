"""Overlay qualified navy RGB on a preserved private candidate; never alter contracts."""
import argparse
import copy
import hashlib
import json
import shutil
from pathlib import Path
from prepare_enemy_blue import ROOT
from qualify_enemy_ground_contact import picture, qualifies


def load(path):
    return json.loads(path.read_text(encoding='utf-8'))


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def replacement_for_descriptor(asset, by_id, replacements, enemy_ids):
    identity = asset['id']
    if identity in replacements:
        return replacements[identity]
    if identity.startswith('owner36-'):
        canonical = identity[len('owner36-'):]
        assert canonical in replacements and identity in enemy_ids
        original = by_id[canonical]
        assert all(asset[k] == original[k] for k in ('file', 'sha256', 'width', 'height', 'density'))
        assert asset['ground_shadow']['owner_type'] == 36
        assert original['ground_shadow']['owner_type'] == 5
        return replacements[canonical]
    return None


def build(previous, out):
    assert not out.exists(), 'Preserve every previous candidate'
    blue = load(ROOT/'assets/modernization/enemy-blue-pose-art.json')
    original = load(ROOT/'assets/modernization/enemy-v2-pose-art.json')
    assert blue['counts'] == dict(poses=267, derivatives=560)
    assert {p['original_manifest'] for p in blue['poses']} == {p['manifest'] for p in original['poses']}
    replacements = {}
    for pose in blue['poses']:
        assert sha(ROOT/pose['directory']/'source.png') == pose['source_sha256']
        for asset in pose['assets']:
            assert asset['original_id'] not in replacements
            assert asset['alpha_identical'] and sha(ROOT/asset['file']) == asset['sha256']
            replacements[asset['original_id']] = asset
    assert len(replacements) == 560
    results = {}; consumed = set()
    # Validate everything before creating the destination.
    plans = []
    for density in (8, 12):
        base = previous/f'{density}x'; manifest = load(base/'candidate-manifest.json')
        revised = copy.deepcopy(manifest); changed = []; contacts = 0
        by_id = {a['id']: a for a in manifest['assets']}
        enemy_ids = {v for p in manifest['enemy_catalog']['poses'] for v in p['assets'].values()}
        player_ids = {v for p in manifest['player_catalog']['poses'] for v in p['assets'].values()}
        assert not (player_ids & replacements.keys()), 'Frozen player must not be recoloured'
        paths = {}; files = {}
        for asset in revised['assets']:
            identity = asset['id']; old = by_id[identity]; path = base/old['file']
            assert Path(old['file']).name == old['file']
            assert sha(path) == old['sha256']
            replacement = replacement_for_descriptor(asset, by_id, replacements, enemy_ids)
            if replacement:
                assert old['sha256'] == replacement['original_sha256']
                assert all(old[k] == replacement[k] for k in ('width', 'height', 'density'))
                assert density == replacement['density']
                new_path = ROOT/replacement['file']
                assert path.read_bytes()[3::4] == new_path.read_bytes()[3::4]
                assert len(path.read_bytes()) == len(new_path.read_bytes())
                asset['sha256'] = replacement['sha256']; path = new_path
                changed.append(identity); consumed.add(replacement['original_id'])
                if 'ground_shadow' in old:
                    config = old['ground_shadow']; plate = by_id[config['asset']]
                    raw = (base/plate['file']).read_bytes()[3::4]
                    d = plate['density']; width = plate['width']; mass = sum(raw)
                    shadow = dict(alpha=raw,
                        cx=sum((i % (width*d)+.5)*v for i,v in enumerate(raw))/mass/d,
                        cy=sum((i // (width*d)+.5)*v for i,v in enumerate(raw))/mass/d)
                    assert qualifies(picture(asset, path), shadow, width,
                        config['x_quarters'], config['y_quarters']), 'Ground contact changed'
                    contacts += 1
            elif identity.startswith('enemy-'):
                assert identity not in enemy_ids and identity not in player_ids, 'Uncorrected active enemy body'
            assert asset['file'] not in files or files[asset['file']] == asset['sha256'], 'Conflicting shared file'
            paths[asset['file']] = path; files[asset['file']] = asset['sha256']
            check = copy.deepcopy(asset); check['sha256'] = old['sha256']
            assert check == old, 'Only RGB digest may change in a descriptor'
        assert len(changed) == 296 and sum(x.startswith('owner36-') for x in changed) == 16
        assert revised['bindings'] == manifest['bindings']
        assert revised['player_catalog'] == manifest['player_catalog']
        assert revised['enemy_catalog'] == manifest['enemy_catalog']
        total = sum(a['width']*a['height']*density*density*4 for a in revised['assets'])
        assert len(revised['assets']) == 473 and total <= 64*1024*1024
        results[str(density)] = dict(assets=473, unique_files=len(files), asset_bytes=total,
            replaced_body_descriptors=len(changed), qualified_derivatives=280, owner36_shared_descriptors=16,
            ground_contacts_rechecked=contacts,
            unchanged_descriptors=473-len(changed), source_manifest_sha256=sha(base/'candidate-manifest.json'))
        plans.append((density, base, revised, paths))
    assert consumed == replacements.keys()
    out.mkdir(parents=True)
    for density, base, revised, paths in plans:
        target = out/f'{density}x'; target.mkdir()
        for name, path in paths.items():
            shutil.copyfile(path, target/name)
        for name in ('native-evidence.json', 'missing-art.json'):
            shutil.copyfile(base/name, target/name)
        (target/'candidate-manifest.json').write_text(json.dumps(revised, indent=2)+'\n')
        results[str(density)]['manifest_sha256'] = sha(target/'candidate-manifest.json')
        assert all(sha(target/a['file']) == a['sha256'] for a in revised['assets'])
    result = dict(schema=1, block='E3.BLUE.I', status='Candidate integrity/contact PASS; native composition/replay/review pending',
        inventory=blue['counts'], registry_sha256=sha(ROOT/'assets/modernization/enemy-blue-pose-art.json'),
        previous=str(previous), candidate=str(out), densities=results,
        guarantees=['Only 560 qualified enemy RGB files replaced, including 32 owner36 shared descriptors', 'All alpha and geometry exact',
            'Player catalog, enemy catalog, signatures, empty Amiga commands and bindings unchanged',
            'Independent/ground shadows, ground attachments and all other bytes unchanged',
            'Four legacy enemy descriptors remain unreachable and frozen; no active old body retained',
            '4B/F0 missing-art exception remains explicit; no runtime source changed'])
    (out/'integration.json').write_text(json.dumps(result, indent=2)+'\n')
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--previous', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    a = p.parse_args()
    print(json.dumps(build(a.previous, a.out)))
