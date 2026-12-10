"""Read-only continuity audit: retained banks and prior/current control logs.

No pixels, palettes, traces or full manifests are written to the public report.
This never updates a runtime whitelist or infers HD eligibility from a bank hash.
"""
import argparse
import hashlib
import json
import re
from collections import Counter
from pathlib import Path
from ordered_soldier_coverage import report
from prepare_player_catalog import contracts, indices, signature

ROOT=Path(__file__).resolve().parents[2]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()

def audit(snapshots, candidate, controls):
    manifest=json.loads((candidate/'candidate-manifest.json').read_text(encoding='utf-8'))
    allowed={(r['format'],r['segment'],r['sha256']) for r in manifest['player_catalog']['native_resources']}
    poses={(r['format'],r['type'],r['sheet'],r['frame']):r for r in manifest['player_catalog']['poses']}
    metadata=[json.loads(p.read_text(encoding='utf-8')) for p in snapshots.glob('*.json')]
    grouped={}
    for row in metadata: grouped.setdefault(row['resource_sha256'],[]).append(row)
    historical=json.loads((ROOT/'assets/modernization/soldier-walk24/manifest.json').read_text(encoding='utf-8'))
    banks=[]
    for digest, rows in sorted(grouped.items()):
        assert re.fullmatch('[0-9a-f]{64}',digest)
        path=snapshots/(digest+'.bin');assert sha(path)==digest
        data=path.read_bytes();assert len(data)<=1024*1024
        fmt,segment,layout=rows[0]['format'],rows[0]['segment'],rows[0]['layout_height']
        assert all((r['format'],r['segment'],r['layout_height'])==(fmt,segment,layout) for r in rows)
        stats=Counter();examples=[]
        for f,actor,sheet,frame,native,hidden,role in contracts():
            key=(f,actor,sheet,frame)
            if f!=fmt or {'eGFX_IN_GAME':0,'eGFX_IN_GAME2':1}[native[1]]!=segment or key not in poses:continue
            width=int(native[4],0) if fmt==0 else (int(native[4],0)-1)*16
            height=int(native[5],0)
            try:raw=indices(data,int(native[0],0),width,height,fmt,layout)
            except AssertionError:stats['out_of_bounds']+=1;continue
            same=signature(raw,width,height) in poses[key]['native_signatures']
            stats['same' if same else 'different']+=1
            if not same and len(examples)<8:examples.append(dict(type=actor,sheet=sheet,frame=frame,role=role))
            if hidden and any(raw):stats['hidden_nonzero']+=1
        observed=Counter()
        for row in rows:
            key=(row['format'],row['type'],row['sheet'],row['frame'])
            width=row['columns'] if fmt==0 else (row['columns']-1)*16
            raw=indices(data,row['offset'],width,row['rows'],fmt,layout)
            same=key in poses and signature(raw,width,row['rows']) in poses[key]['native_signatures']
            observed['same' if same else 'different_or_not_catalogued']+=1
        old={(r['sheet'],r['frame']) for r in historical['bindings'] if r.get('resource_sha256')==digest}
        banks.append(dict(sha256=digest,bytes=len(data),format=fmt,segment=segment,layout_height=layout,
            metadata_count=len(rows),admitted=(fmt,segment,digest) in allowed,
            finite_player_segment_comparison=dict(stats),different_examples=examples,
            observed_comparison=dict(observed),historical_walk_binding_slots=len(old)))
    results={};normalized=[]
    pattern=re.compile(r'SOLDIER_ORDERED_RESULT: attempt=\d+ (.*)')
    for name in ('current','previous'):
        log=controls/name/'engine.log';coverage=report([log])
        normalized.append([pattern.search(l).group(1).strip() for l in log.open() if 'outcome=interrupted' in l])
        results[name]=dict(outcomes=coverage['outcomes'],unresolved=coverage['unresolved_commands'],
            log_sha256=sha(log),native_banks=sorted(p.stem for p in (controls/name/'snapshots').glob('*.bin')),
            traces=[dict(file=p.name,sha256=sha(p)) for p in (controls/name/'traces').glob('*.jsonl')])
    assert normalized[0] and normalized[0]==normalized[1], 'Control interruption sequence differs'
    return dict(schema=1,status='PASS diagnostic audit; HD continuity remains incomplete, no production fix applied',
        scope='Observed post-scene-change resource and bounded M1P3 control; not new family/art',
        snapshot_metadata_count=len(metadata),banks=banks,controls=results,
        interrupted_sequence=dict(count=len(normalized[0]),equal=True,
            normalization='Remove run-local attempt counter only',
            sha256=hashlib.sha256(json.dumps(normalized[0]).encode()).hexdigest()),
        interpretation='M1P3 graphical rejection is reproduced with prior A-only pilot and current A/B pilot. Unknown bank and different pose signatures cannot be admitted by appending only a hash.',
        context_limit='Interactive log does not label its new phase; matching the M1P3 bank is evidence for that transition, not an explicit logged phase label.',
        next_proposal='Qualify complete M1P3 bank provenance, native commands/signatures and existing-art semantics before a separate candidate/pilot; preserve all rejection/fallback gates',
        unchanged='No runtime/catalog whitelist/art/reference/launcher changes; native commercial bytes remain private')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('snapshots','candidate','controls','out'):p.add_argument('--'+key,type=Path,required=True)
    a=p.parse_args();result=audit(a.snapshots,a.candidate,a.controls)
    a.out.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print('PASS diagnostic:bank hashes, finite native signatures and prior/current interruption sequence verified; NO HD continuity PASS')
