"""Read-only validation of two user-supplied CD32 copies against known versions.

Report metadata only. Never copy/publish commercial resources or unrelated files.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]


def hashes(path):
    md5=hashlib.md5();sha=hashlib.sha256()
    with path.open('rb') as stream:
        for data in iter(lambda:stream.read(65536),b''):
            md5.update(data);sha.update(data)
    return md5.hexdigest().upper(),sha.hexdigest()


def verify(primary,secondary):
    source=ROOT/'Source/Versions_Files.hpp';text=source.read_text()
    body=re.search(r'const std::vector<sFile> mAmigaCD32Files\s*=\s*\{([\s\S]*?)\n\};',text).group(1)
    expected={n.lower():h.upper().zfill(32) for n,h in re.findall(r'\{\s*"([^"]+)"\s*,\s*"([0-9A-Fa-f]+)"',body)}
    assert len(expected)==266
    copies=[];sets=[];fingerprints=[]
    for folder in (primary,secondary):
        files={p.name.lower():p for p in folder.iterdir() if p.is_file()}
        assert len(files)<=1024
        content={n:(p.stat().st_size,*hashes(p)) for n,p in files.items()}
        missing=sorted(set(expected)-set(files));different=[n for n in expected if n in content and content[n][1]!=expected[n]]
        copies.append(dict(files=len(files),expected=len(expected),verified=len(expected)-len(missing)-len(different),
                           missing=missing,different=different,extra_count=len(set(files)-set(expected))))
        sets.append(content)
        fingerprints.append(hashlib.sha256(json.dumps({n:content[n] for n in sorted(expected) if n in content},sort_keys=True).encode()).hexdigest())
    campaign=primary.parent.parent/'Campaigns/Cannon Fodder.ofc'
    data=json.loads(campaign.read_text());phase=data['Missions'][0]['Phases'][0]
    mapfile=next(p for p in primary.iterdir() if p.name.lower()==phase['MapName'].lower()+'.map')
    raw=mapfile.read_bytes();width=int.from_bytes(raw[84:86],'big');height=int.from_bytes(raw[86:88],'big')
    assert len(raw)==96+width*height*2 and width and height
    valid=sets[0]==sets[1] and all(not c['missing'] and not c['different'] for c in copies)
    return dict(schema=1,status='PASS verified identical CD32 reference copies' if valid else 'FAIL CD32 reference checks',
        source_manifest_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),copies=copies,
        complete_name_content_sets_identical=sets[0]==sets[1],expected_resource_fingerprints=fingerprints,
        selection=dict(edition='CF1 Amiga_CD retail',campaign='Cannon Fodder',mission=1,phase=1,
            mission_name=data['Missions'][0]['Name'],phase_name=phase['Name'],map_name=phase['MapName'],
            map_size_tiles=[width,height],map_size_logical_pixels=[width*16,height*16],
            base=raw[:16].split(b'\0')[0].decode('ascii'),sub=raw[16:32].split(b'\0')[0].decode('ascii'),
            map_sha256=hashlib.sha256(raw).hexdigest(),campaign_sha256=hashlib.sha256(campaign.read_bytes()).hexdigest(),
            reason='Small first original jungle map; direct CD32 data reference, not inferred demo equivalence'),
        limitations=['File identity and phase selection only; no decoded raster/HD/visual acceptance yet',
                     'Extra files counted for copy identity, not treated as required CD32 data',
                     'Original folders read only; no resources published or launchers changed'])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('primary','secondary','out'):p.add_argument('--'+k,type=Path,required=True)
    a=p.parse_args()
    if any(a.out.resolve().is_relative_to(folder.resolve()) for folder in (a.primary,a.secondary)):
        p.error('Report output must remain outside the original resource folders')
    result=verify(a.primary,a.secondary)
    a.out.write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(result['status'],'selected',result['selection']['phase_name'],result['selection']['map_size_tiles'])
    if not result['status'].startswith('PASS'):raise SystemExit(1)
