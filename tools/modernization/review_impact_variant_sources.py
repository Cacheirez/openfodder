"""One-shot explicit freshness review of presentation-only impact metadata."""
import hashlib
import json
import subprocess
from pathlib import Path
from inventory_player_states import inventory
from review_vehicle_blood_source import routine

ROOT=Path(__file__).resolve().parents[2]
PREVIOUS='9a607733'
def sha(b): return hashlib.sha256(b).hexdigest()
def old(path): return subprocess.check_output(['git','show',PREVIOUS+':'+path],cwd=ROOT).replace(b'\r\n',b'\n')

if __name__=='__main__':
    path=ROOT/'docs/modernization/evidence/cd32-vehicle-capabilities.json'
    manifest=json.loads(path.read_text(encoding='utf-8'));reviews=[]
    allowed={'Source/Sprites/Sprite_Core.cpp','Source/Sprites/Sprite_Projectiles.cpp','Source/Sprites.cpp','Source/Sprites.hpp'}
    for row in manifest['sources']:
        current=(ROOT/row['path']).read_bytes().replace(b'\r\n',b'\n')
        if sha(current)==row['sha256']: continue
        assert row['path'] in allowed
        previous=old(row['path']);assert sha(previous)==row['sha256']
        functions=[]
        for name in row['functions']:
            a,b=routine(previous.decode(),name),routine(current.decode(),name)
            assert a==b, name
            functions.append(dict(name=name,unchanged_sha256=sha(a)))
        stripped=current.decode()
        if row['path'].endswith('Sprite_Core.cpp'):
            stripped=stripped.replace('        state.impact = sprite->mImpactPresentation;\n','')
        elif row['path']=='Source/Sprites.cpp':
            stripped=stripped.replace('    openfodder::impact_variant::clear(mImpactPresentation);\n','')
        elif row['path']=='Source/Sprites.hpp':
            stripped=stripped.replace('    openfodder::impact_variant::Emission mImpactPresentation; // Presentation only; frozen logical impact choice.\n','')
        else:
            for h in ('cstdlib','cstring','cstdio'): stripped=stripped.replace('#include <'+h+'>\n','')
            start=stripped.index('    // Frozen presentation metadata only, captured at the successful native hit\n')
            end=stripped.index('\n    }\n    return;',start)+len('\n    }\n')
            stripped=stripped[:start]+stripped[end:]
        assert stripped.encode()==previous, 'Native content changed beyond reviewed metadata: '+row['path']
        reviews.append(dict(path=row['path'],before=row['sha256'],after=sha(current),functions=functions))
        row['sha256']=sha(current)
    assert len(reviews)==4
    pp=ROOT/'docs/modernization/evidence/player-state-catalog-v1.json'
    before=json.loads(pp.read_text(encoding='utf-8'));after=inventory()
    changed=[k for k in before['sources'] if before['sources'][k]!=after['sources'][k]]
    assert set(changed)==allowed-{'Source/Sprites/Sprite_Projectiles.cpp'}
    assert {k:v for k,v in before.items() if k!='sources'}=={k:v for k,v in after.items() if k!='sources'}
    for f in changed: assert sha(old(f))==before['sources'][f]
    evidence='docs/modernization/evidence/impact-variant-source-review-v1.json'
    result=dict(schema=1,status='PASS explicit static re-review; commercial vehicle runtime remains pending',
        previous=PREVIOUS,changes=reviews,player_catalog='Only three source hashes differ; every state/route/hash/table/reachability/art field identical',
        invariant='Removing only the explicitly reviewed metadata lines/block reproduces every preceding native source byte exactly. No named vehicle routine changed.',
        limits='This is freshness evidence, not H3, native runtime acceptance or visual approval')
    (ROOT/evidence).write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    manifest['impact_variant_source_review']=dict(previous=PREVIOUS,evidence=evidence,status='Presentation-only metadata; native fields and reviewed routines identical')
    path.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    pp.write_text(json.dumps(after,indent=2)+'\n',encoding='utf-8')
    print('PASS:4vehicle freshness hashes/3player hashes explicitly reviewed; native source bytes and strict gates preserved')
