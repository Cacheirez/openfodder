"""Validate only actually observed CD32 commands; never admit HD automatically."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
from audit_m1p3_scene import player_slots
from generate_enemy_pose_table import contracts as enemy_slots
from prepare_player_catalog import indices, signature

BANKS = {0: ('a719cea74bca20ceffe0f7eeac16a2bb24b08f97b689f7d157281477e85bf215', 53760, 336),
         1: ('5def56ebf92634cbc2472d4bce87000f48638e9a50d1261df807ec8f9ebe63bb', 53920, 337)}


def audit(snapshots, candidate):
    manifest = json.loads((candidate/'candidate-manifest.json').read_text())
    catalogs = {name: {tuple(p[k] for k in ('format','type','sheet','frame')):p
                       for p in manifest[name]['poses']}
                for name in ('player_catalog','enemy_catalog')}
    slots = {name: {tuple(p[k] for k in ('format','type','sheet','frame')):p for p in rows}
             for name,rows in [('player_catalog',player_slots()),('enemy_catalog',enemy_slots())]}
    counts = Counter()
    details = []
    banks = {}
    for path in sorted(snapshots.glob('*.json')):
        row = json.loads(path.read_text())
        digest, size, height = BANKS[row['segment']]
        assert row['resource_sha256'] == digest and row['resource_file'] == digest+'.bin'
        assert row['format'] == 1 and row['layout_width'] == 320
        assert row['layout_height'] == height and row['planes'] == 4
        if digest not in banks:
            data = (snapshots/(digest+'.bin')).read_bytes()
            assert len(data) == size and hashlib.sha256(data).hexdigest() == digest
            banks[digest] = data
        width = (row['columns']-1)*16
        raw = indices(banks[digest], row['offset'], width, row['rows'], 1, height)
        sig = signature(raw, width, row['rows'])
        name = 'enemy_catalog' if row['role'] in (2,4,6) else 'player_catalog'
        key = tuple(row[k] for k in ('format','type','sheet','frame'))
        pose = catalogs[name].get(key)
        if row['role']:
            slot = slots[name][key]
            fields = {'segment':'segment', 'frame_offset':'offset', 'columns':'columns',
                      'rows':'rows', 'mod_x':'modX', 'mod_y':'modY', 'palette':'palette', 'role':'role'}
            assert all(row[k] == slot[v] for k,v in fields.items()), key
            assert pose is not None, key
            if slot.get('invisible'):
                assert not any(raw), 'Observed CD32 drawing cannot be labelled invisible'
            if name == 'enemy_catalog':
                assert (not any(raw)) == bool(pose['no_write_signatures']), key
            if pose['assets']:
                assert any(raw), 'Visible existing artwork must not replace a blank command'
        counts['role_'+str(row['role'])] += 1
        counts['signature_known' if pose and sig in pose['native_signatures'] else 'new_or_associated_signature'] += 1
        details.append(dict(row, native_signature=sig, native_empty=not any(raw),
                            catalog=name if row['role'] else 'associated',
                            assets=pose['assets'] if row['role'] else {}))
    assert details and len(banks) == 2
    return dict(schema=1, status='PASS observed CD32 census contracts; HD qualification pending',
        metadata=len(details), counts=dict(counts),
        banks=[dict(segment=s, sha256=h, bytes=n, layout_height=height)
               for s,(h,n,height) in BANKS.items()],
        effective_types=sorted({r['type'] for r in details}),
        independent_shadow_commands=sum(r['role'] in (3,4) for r in details),
        limitations=['Only actually observed commands checked, not the entire static catalog',
                     'No independent shadow, water or airborne case observed in these inputs',
                     'Input-only bounded observation; no successful retail mission replay available',
                     'No bank/signature added to HD registry; Copt 337-row compatibility pending']), details


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('snapshots','candidate','out','details'):
        parser.add_argument('--'+key, type=Path, required=True)
    args = parser.parse_args()
    result, details = audit(args.snapshots, args.candidate)
    args.out.write_text(json.dumps(result, indent=2)+'\n')
    args.details.write_text(json.dumps(details, indent=2)+'\n')
    print(result['status'], 'metadata', result['metadata'], 'banks', len(result['banks']))
