"""Independent private terrain review; require completed runtime and CI evidence.

Preserve the accepted actor/classic-terrain pilot and all launchers. No commercial
data, machine paths or executable bytes enter the repository.
"""
import argparse
import json
from pathlib import Path
import shutil
from prepare_cd32_review import SCRIPT, launcher_bytes, sha


def prepare(root, ci):
    proof=json.loads(ci.read_text())
    assert proof['status']=='PASS' and len(proof['runs'])==5
    assert all(r['conclusion']=='success' for r in proof['runs'])
    out=root/'private/cd32-terrain-review-v1'
    assert not out.exists(), 'Preserve every previous review'
    exe=root/'build/windows-terrain/Release/native_probe.exe'
    dll=exe.parent/'SDL3.dll'
    results=[]
    for platform in ('windows','linux'):
        for density,n in ((8,1),(12,1),(12,0),(12,5)):
            suffix='-rgb-fixed' if platform=='linux' and density==12 and n==1 else ''
            p=root/f'build/cd32-terrain-runtime-v1/{platform}-{density}x-n{n}{suffix}/result.json'
            r=json.loads(p.read_text());assert r['status'].startswith('PASS') and r['terrain_fragment']
            assert r['samples']==1899 and r['body_classic']==r['body_missing']==r['unresolved']==0
            assert r['terrain_applied']==1897*n
            if platform=='windows':assert r['executable_sha256']==sha(exe)
            results.append(r)
    (out/'bin').mkdir(parents=True)
    shutil.copyfile(exe,out/'bin/native_probe.exe');shutil.copyfile(dll,out/'bin/SDL3.dll')
    old=root/'private/cd32-review-v1'
    shutil.copytree(old/'data',out/'data')
    shutil.copyfile(old/'private-data-hashes.json',out/'private-data-hashes.json')
    (out/'empty-input.txt').write_bytes(b'')
    densities={}
    for d in (8,12):
        src=root/f'private/cd32-terrain-candidate-v1/{d}x';target=out/f'candidate/{d}x'
        manifest=json.loads((src/'candidate-manifest.json').read_text())
        assert len(manifest['assets'])==487 and manifest['terrain_fragment']==dict(version=1,asset=f'grass-000-{d}x')
        total=0
        for asset in manifest['assets']:
            name=asset['file']
            assert Path(name).name==name or name==f'terrain/grass-000-{d}x.rgba'
            assert sha(src/name)==asset['sha256']
            dest=target/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src/name,dest)
            total+=asset['width']*asset['height']*d*d*4
        assert total<64*1024*1024
        shutil.copyfile(src/'candidate-manifest.json',target/'candidate-manifest.json')
        qualified=next(r for r in results if r['platform']=='Windows-x64' and r['density']==d and r['presentations']==1)
        assert qualified['manifest_sha256']==sha(target/'candidate-manifest.json')
        densities[str(d)]=dict(manifest_sha256=qualified['manifest_sha256'],rgba_bytes=total)
    meta=dict(schema=1,scope='Original CD32 M1P1/mapm1, one grass cell (10,2)',
        executable_sha256=sha(exe),sdl_sha256=sha(dll),densities=densities,
        campaign_sha256=sha(out/'data/Campaigns/Cannon Fodder.ofc'),
        source_tree=proof['source_tree'],ci_commit=proof['commit'],
        limitations=['No visual acceptance inferred','No sound','Close after M1P1; later phases outside scope',
                     'Native partially cropped first row of the selected cell remains classic'])
    (out/'prepared-review.json').write_text(json.dumps(meta,indent=2)+'\n')
    script=SCRIPT.replace('private/cd32-review-v1','private/cd32-terrain-review-v1')
    script=script.replace('$registry.assets.Count -ne 486','$registry.assets.Count -ne 487')
    old_check="if ([IO.Path]::GetFileName($asset.file) -ne $asset.file)"
    new_check='if ([IO.Path]::GetFileName($asset.file) -ne $asset.file -and $asset.file -ne "terrain/grass-000-${Densidad}x.rgba")'
    assert old_check in script;script=script.replace(old_check,new_check)
    hook="    $env:OPENFODDER_SOLDIER_HD = [string]$Densidad"
    script=script.replace(hook,hook+"\n    $env:OPENFODDER_CD32_TERRAIN_FRAGMENT = '1'")
    message="Write-Output 'Piloto local CD32 M1P1: terreno clasico, sonido desactivado. Cierra al terminar esta primera fase.'"
    assert script.count(message)==1
    script=script.replace(message,"if ($Modo -eq 'hibrido') { Write-Output 'CD32 M1P1: una casilla de hierba HD (10,2). Cierra al terminar esta primera fase.' } else { "+message+" }")
    script=script.replace("scope='Original CD32 M1P1/mapm1'","scope='Original CD32 M1P1/mapm1; grass cell (10,2)'")
    name='Probar-CD32-Terreno-M1P1.ps1';cmd='PROBAR_CD32_TERRENO_M1P1.cmd'
    assert not (root/name).exists() and not (root/cmd).exists()
    (root/name).write_text(script,encoding='utf-8')
    (root/cmd).write_bytes(launcher_bytes().replace(b'Probar-CD32-M1P1.ps1',name.encode('ascii')))
    print('Prepared independent one-cell terrain review; hybrid 8x/12x and classic preflight required')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--dev-root',type=Path,required=True);p.add_argument('--ci-evidence',type=Path,required=True)
    a=p.parse_args();prepare(a.dev_root.resolve(),a.ci_evidence)
