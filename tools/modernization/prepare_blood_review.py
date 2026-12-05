"""Prepare a new private blood review launcher; preserve all previous launchers."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def prepare(workspace, version=1):
    old = workspace/'Probar-P1-EnemigosAzulesNado.ps1'
    out = workspace/('blood-direction-review-v1' if version==3 else 'blood-v2-review-v1' if version == 2 else 'blood-review-v1')
    assert not out.exists(), 'Preserve prior review directories'
    out.mkdir()
    source_candidate = 'blood-direction-integration-v1/12x' if version==3 else 'blood-v2-integration-v1/12x' if version == 2 else 'blood-integration-v1/12x'
    source_exe = 'blood-direction-probe-build/Release/native_probe.exe' if version==3 else 'blood-review-v1/native_probe.exe' if version == 2 else 'blood-probe-build/Release/native_probe.exe'
    shutil.copytree(workspace/source_candidate, out/'candidate')
    shutil.copyfile(workspace/source_exe, out/'native_probe.exe')
    shutil.copyfile(workspace/'swim-scale-review-v1/SDL3.dll', out/'SDL3.dll')
    manifest = out/'candidate/candidate-manifest.json'
    data = json.loads(manifest.read_text())
    count,slots,schema=(481,16,2) if version==3 else (477,8,1)
    assert len(data['assets']) == count and len(data['blood_catalog']['poses']) == slots and data['blood_catalog']['schema']==schema
    assert {(p['format'], p['type'], p['sheet'], p['frame']) for p in data['blood_catalog']['poses']} == {
        (fmt, 23, 150, f) for fmt in (0, 1) for f in range(4)}
    script = old.read_text(encoding='utf-8-sig')
    substitutions = {
        'swim-scale-review-v1': out.name,
        'E3029320F31AAE51259E3ACD3709C63AC97EDF034D73753D6F42D1304B8B46AB': sha(out/'native_probe.exe').upper(),
        'F901DA823A7169C44DD3A1515C56AB981E13870E2152984C00FC5DC1C55309F8': sha(manifest).upper(),
        '473': str(count), '59969664': '60412032' if version==3 else '60190848',
        'EnemigosAzulesNado': 'SangreDirecciones' if version==3 else 'SangreV2' if version == 2 else 'Sangre',
        'enemigos-azules-nado-snapshots': 'sangre-direcciones-snapshots' if version==3 else 'sangre-v2-snapshots' if version == 2 else 'sangre-snapshots',
    }
    for before, after in substitutions.items():
        assert before in script, f'Expected launcher contract: {before}'
        script = script.replace(before, after)
    marker = "$start.EnvironmentVariables['OPENFODDER_ENEMY_CATALOG'] = '1'"
    assert marker in script
    script = script.replace(marker, marker+"\n$start.EnvironmentVariables['OPENFODDER_BLOOD_CATALOG'] = '1'")
    if version==3:
        script=script.replace(marker,marker+"\n$start.EnvironmentVariables['OPENFODDER_BLOOD_DIRECTIONS'] = '1'\n$start.EnvironmentVariables['OPENFODDER_BLOOD_BIRTH_TRACE'] = '1'")
    marker = '$bytes = 0L'
    script = script.replace(marker, f"if ($registry.blood_catalog.schema -ne {schema} -or $registry.blood_catalog.density -ne 12 -or $registry.blood_catalog.poses.Count -ne {slots}) {{ throw 'Censo de sangre inesperado.' }}\n"+marker)
    target = workspace/('Probar-P1-SangreDirecciones.ps1' if version==3 else 'Probar-P1-SangreV2.ps1' if version == 2 else 'Probar-P1-Sangre.ps1')
    cmd = workspace/('PROBAR_SANGRE_DIRECCIONES_P1.cmd' if version==3 else 'PROBAR_SANGRE_V2_P1.cmd' if version == 2 else 'PROBAR_SANGRE_P1.cmd')
    assert not target.exists() and not cmd.exists(), 'Preserve earlier launchers'
    target.write_text(script, encoding='utf-8-sig')
    cmd.write_text(f'@echo off\npwsh -NoLogo -NoProfile -File "%~dp0{target.name}" %*\nif errorlevel 1 pause\n')
    evidence = dict(executable_sha256=sha(out/'native_probe.exe'), manifest_sha256=sha(manifest),
        sdl_sha256=sha(out/'SDL3.dll'), launcher=str(target), launcher_sha256=sha(target),
        source_launcher_sha256=sha(old), candidate=str(out/'candidate'), assets=count, blood_slots=slots, version=version,
        status='Prepared; release requires relevant H3/CI; gameplay acceptance pending')
    (out/'review-evidence.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps(evidence))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, required=True)
    parser.add_argument('--version', type=int, choices=(1, 2, 3), default=1)
    args = parser.parse_args()
    prepare(args.workspace, args.version)
