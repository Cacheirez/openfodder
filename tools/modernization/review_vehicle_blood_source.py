"""Re-review the static vehicle manifest after presentation-only blood additions.

No gameplay/commercial reference is changed. Old hashes must match the preceding
source revision; all named reviewed routines must remain byte-identical (LF).
"""
import hashlib
import json
import re
import subprocess
from pathlib import Path
from check_cd32_vehicle_capabilities import ROOT, MANIFEST


def sha(data):
    return hashlib.sha256(data).hexdigest()


def routine(text, name):
    scrub=re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                 lambda m:' '*len(m[0]), text)
    match=re.search(r'\b'+re.escape(name)+r'\s*\([^;{}]*\)\s*\{',scrub)
    assert match, 'Missing definition '+name
    depth=1;end=match.end()
    while depth:
        depth+=(scrub[end]=='{')-(scrub[end]=='}');end+=1
    return text[match.start():end].encode()


if __name__=='__main__':
    path=ROOT/MANIFEST;m=json.loads(path.read_text());evidence=[]
    allowed={'Source/Sprites/Sprite_Core.cpp','Source/Sprites/Sprite_Effects.cpp','Source/Sprites.cpp','Source/Sprites.hpp'}
    for row in m['sources']:
        current=(ROOT/row['path']).read_bytes().replace(b'\r\n',b'\n')
        if sha(current)==row['sha256']:continue
        assert row['path'] in allowed, 'Unreviewed source changed'
        old=subprocess.check_output(['git','show','e453278d:'+row['path']],cwd=ROOT).replace(b'\r\n',b'\n')
        assert sha(old)==row['sha256'], 'Preceding revision does not match previous review'
        functions=[]
        for name in row['functions']:
            a,b=routine(old.decode(),name),routine(current.decode(),name)
            assert a==b, 'Reviewed vehicle routine changed: '+name
            functions.append(dict(name=name,unchanged_sha256=sha(a)))
        if row['path']=='Source/Sprites.hpp':
            added='    openfodder::blood_direction::Emission mBloodPresentation; // Presentation only; never native direction/owner state.\n'
            assert current.decode().replace(added,'')==old.decode(), 'Native sprite declarations changed'
        evidence.append(dict(path=row['path'],old_sha256=row['sha256'],new_sha256=sha(current),functions=functions))
        row['sha256']=sha(current)
    assert len(evidence)==4, 'Expected exactly four presentation-touched sources'
    out='docs/modernization/evidence/vehicle-blood-source-review-v1.json'
    (ROOT/out).write_text(json.dumps(dict(date='2026-12-05',runtime_commit='056d280e',status='PASS static re-review only; original runtime vehicle coverage remains pending',
        preceding_source='e453278d',changes=evidence,scope='Only presentation birth/capture/clear metadata and separate appended sprite member; named vehicle routines unchanged',
        unchanged_references=['reference-gameplay-v1.json','reference-completion.json','cd32-sprite-census.json'],
        guarantees='Full-file hash gate remains enabled. No scenario, capability, graphical component or execution claim changed. H3 new executable separately PASS11phases/11361states.'),indent=2)+'\n')
    m['directional_blood_source_review']=dict(runtime_commit='056d280e',evidence=out,
        status='Static routines unchanged; source hashes refreshed only after explicit re-review; commercial runtime still pending')
    path.write_text(json.dumps(m,indent=2)+'\n')
    print('PASS static re-review:4 changed files, all named vehicle routines/native fields preserved; full-file guard retained')
