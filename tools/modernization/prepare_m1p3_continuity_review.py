"""Prepare a separate local M1P3 review from the qualified unchanged executable."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path

EXE='181614177ad717f463d443d68a8272ec0effd1acfd5de9b993a5f8d3869f9f62'
SDL='167790565d69e62a3ba357a22299cb10a8480452a9f392524fefe127779143c8'
TEMPLATE='1cf0066f6fc8e257952873fcf03a6b4d0e1acec4b405b7895da3ace8f6796eb4'


def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def prepare(workspace):
    old=workspace/'impact-variants-review-v1';base=workspace/'m1p3-continuity-candidate-v1/12x'
    template=workspace/'Probar-P1-ImpactosVariantes.ps1';out=workspace/'m1p3-continuity-review-v1'
    assert not out.exists() and sha(old/'native_probe.exe')==EXE and sha(old/'SDL3.dll')==SDL
    assert sha(template)==TEMPLATE,'Preserve/inspect changed prior launcher'
    m=json.loads((base/'candidate-manifest.json').read_text());digest=sha(base/'candidate-manifest.json')
    assert m['density']==12 and len(m['assets'])==489
    script=template.read_text(encoding='utf-8-sig')
    needle='    [switch] $Comprobar\n';assert script.count(needle)==1
    script=script.replace(needle,'    [switch] $Comprobar,\n    [ValidateSet(2,3)]\n    [int] $Fase = 3\n')
    script=script.replace('impact-variants-review-v1','m1p3-continuity-review-v1')
    script=script.replace('B24034624AE0482286FB31CD60D1F83410C8366CCC7118017760CB6F98490AD1',digest.upper())
    script=script.replace('OpenFodder-P1-ImpactosVariantes-','OpenFodder-Continuidad-M1P3-')
    script=script.replace('impactos-variantes-snapshots-','continuidad-m1p3-snapshots-')
    needle='$start.Arguments = \'--appveyor --nosound --window --window-scale 3 --alternate-mouse --campaign "Amiga The One" --mission 1 --phase 2 --skipbriefing\''
    assert script.count(needle)==1
    script=script.replace(needle,'$start.Arguments = (\'--appveyor --nosound --window --window-scale 3 --alternate-mouse --campaign "Amiga The One" --mission 1 --phase {0} --skipbriefing\' -f $Fase)')
    needle='if ($Comprobar) {';assert script.count(needle)==1
    script=script.replace(needle,"""foreach ($catalog in $registry.player_catalog, $registry.enemy_catalog) {
    if ($catalog.native_resources.Count -ne 6) { throw 'Censo de bancos inesperado.' }
    foreach ($sha in '3e0bf6247b71ccbbf9ab4a48104a8d680db60b1ff001227a624a39f99166e7c9','8e20d6f4c1135341a8215fa7fbcb0709ab9a614d4673bd51033ea4d905f62476') {
        if (@($catalog.native_resources | Where-Object { $_.sha256 -eq $sha -and $_.format -eq 1 }).Count -ne 1) { throw 'Falta banco M1P3 cualificado.' }
    }
}
"""+needle)
    script=script.replace('Modo $Modo."','Modo $Modo; fase $Fase; bancos M1P2/M1P3 cualificados."')
    runner=workspace/'Probar-P1-ContinuidadM1P3.ps1';cmd=workspace/'PROBAR_CONTINUIDAD_M1P3_P1.cmd'
    assert not runner.exists() and not cmd.exists()
    (out/'candidate').mkdir(parents=True)
    for a in m['assets']:
        assert Path(a['file']).name==a['file'] and sha(base/a['file'])==a['sha256']
        shutil.copyfile(base/a['file'],out/'candidate'/a['file'])
    shutil.copyfile(base/'candidate-manifest.json',out/'candidate/candidate-manifest.json')
    for name in ('native_probe.exe','SDL3.dll'):shutil.copyfile(old/name,out/name)
    runner.write_text(script,encoding='utf-8')
    cmd.write_bytes(b'@echo off\r\npwsh -NoLogo -NoProfile -File "%~dp0Probar-P1-ContinuidadM1P3.ps1" %*\r\nif errorlevel 1 pause\r\n')
    result=dict(executable_sha256=EXE,sdl_sha256=SDL,manifest_sha256=digest,launcher_sha256=sha(runner),
        assets=489,phase_default=3,optional_phase=2,source_runtime='7c492c98a8cdced4b42625736d539f01776418b5',
        unchanged='Previous review/launchers, artwork, executable, classic data and Source intact')
    (out/'prepared-review.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Prepared separate review; run Probar-P1-ContinuidadM1P3.ps1 -Comprobar before delivery')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--workspace',type=Path,required=True)
    prepare(p.parse_args().workspace)
