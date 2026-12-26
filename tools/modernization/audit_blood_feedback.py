"""Summarize existing review evidence without exporting commercial raster data."""
import argparse
import collections
import hashlib
import json
from pathlib import Path
from ordered_soldier_coverage import report


def audit(log, snapshots):
    coverage = report([log])
    slots = collections.defaultdict(collections.Counter)
    for row in coverage['entity_states']:
        if row['type'] not in (6, 23):
            continue
        for field in ('published_presentations', 'resolution_keep', 'resolution_missing'):
            slots[row['type'], row['sheet'], row['frame']][field] += row.get(field, 0)
    rows = [dict(type=t, sheet=s, frame=f, **counts) for (t, s, f), counts in sorted(slots.items())]
    bleeding = [r for r in rows if r['type'] == 23 and r['sheet'] == 0x96]
    impact = [r for r in rows if r['type'] == 6 and r['sheet'] == 0x96]
    return dict(schema=1, runtime_commit='60680918', status='Read-only technical audit; artistic feedback requires new sample',
        log_sha256=hashlib.sha256(log.read_bytes()).hexdigest(),
        snapshots=dict(json_count=len(list(snapshots.glob('*.json'))),
                       bin_count=len(list(snapshots.glob('*.bin'))),
                       limit='Native resource metadata, not visual gameplay screenshots'),
        transactions=coverage['attempts'], outcomes=coverage['outcomes'], unresolved=coverage['unresolved_commands'],
        bleeding_hd=sum(r['published_presentations'] for r in bleeding),
        impact_classic=sum(r['resolution_keep'] for r in impact), slots=rows,
        source_contract=dict(bleeding='type23 sheet96; multiple troop damage/death paths, not only wounded stationary soldier',
            impact='type6 bullet changes to sheet96 F0..3 at collision; remains distinct native actor',
            sources=['Source/Sprites/Sprite_Troop.cpp:899', 'Source/Sprites/Sprite_Troop.cpp:926',
                     'Source/Sprites/Sprite_Troop.cpp:956', 'Source/Sprites/Sprite_Troop.cpp:1051',
                     'Source/Sprites/Sprite_Projectiles.cpp:574', 'Source/Sprites/Sprite_Core.cpp:278']),
        feedback=dict(date='2026-12-04', artistic='Exaggerated comic bleeding, almost spurts; previous beads too restrained',
                      acceptance='Not accepted globally; new F0 preview before remaining frames/integration'),
        next='One revised bleeding F0 sample; impact modernization remains identified and pending scope/plan')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('log', 'snapshots', 'evidence'):
        p.add_argument('--'+name, type=Path, required=True)
    a = p.parse_args()
    evidence = audit(a.log, a.snapshots)
    a.evidence.write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps({k: evidence[k] for k in ('transactions', 'outcomes', 'unresolved', 'bleeding_hd', 'impact_classic')}))
