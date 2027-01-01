"""Prepare a separate private impact review; preserve directional bleeding pilot."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def prepare(workspace):
    old = workspace/'Probar-P1-SangreDirecciones.ps1'
    previous = json.loads((workspace/'blood-direction-review-v1/review-evidence.json').read_text())
    out = workspace/'bullet-impact-review-v1'
    target = workspace/'Probar-P1-Impactos.ps1'
    cmd = workspace/'PROBAR_IMPACTOS_P1.cmd'
    assert not out.exists() and not target.exists() and not cmd.exists(), 'Preserve prior pilots'
    out.mkdir()
    shutil.copytree(workspace/'bullet-impact-integration-v1/12x', out/'candidate')
    shutil.copyfile(workspace/'bullet-impact-probe-build/Release/native_probe.exe', out/'native_probe.exe')
    shutil.copyfile(workspace/'blood-direction-review-v1/SDL3.dll', out/'SDL3.dll')
    manifest = out/'candidate/candidate-manifest.json'
    data = json.loads(manifest.read_text())
    assert len(data['assets']) == 485 and len(data['impact_catalog']['poses']) == 8
    assert data['impact_catalog']['schema'] == 1 and data['impact_catalog']['density'] == 12
    assert {(p['format'], p['type'], p['sheet'], p['frame']) for p in data['impact_catalog']['poses']} == {
        (fmt, 6, 150, f) for fmt in (0, 1) for f in range(4)}
    script = old.read_text(encoding='utf-8-sig')
    substitutions = {
        previous['executable_sha256'].upper(): sha(out/'native_probe.exe').upper(),
        previous['manifest_sha256'].upper(): sha(manifest).upper(),
        'blood-direction-review-v1': out.name,
        'assets.Count -ne 481': 'assets.Count -ne 485',
        '481 activos': '485 activos',
        '60412032': '60633216',
        'SangreDirecciones': 'Impactos',
        'sangre-direcciones-snapshots': 'impactos-snapshots',
    }
    for before, after in substitutions.items():
        assert before in script, f'Expected previous launcher contract: {before}'
        script = script.replace(before, after)
    marker = "$start.EnvironmentVariables['OPENFODDER_BLOOD_CATALOG'] = '1'"
    assert marker in script
    script = script.replace(marker, marker+"\n$start.EnvironmentVariables['OPENFODDER_IMPACT_CATALOG'] = '1'")
    marker = '$bytes = 0L'
    script = script.replace(marker, "if ($registry.impact_catalog.schema -ne 1 -or $registry.impact_catalog.density -ne 12 -or $registry.impact_catalog.poses.Count -ne 8) { throw 'Censo de impactos inesperado.' }\n"+marker)
    target.write_text(script, encoding='utf-8-sig')
    cmd.write_text(f'@echo off\npwsh -NoLogo -NoProfile -File "%~dp0{target.name}" %*\nif errorlevel 1 pause\n')
    evidence = dict(executable_sha256=sha(out/'native_probe.exe'), manifest_sha256=sha(manifest),
        sdl_sha256=sha(out/'SDL3.dll'), launcher=str(target), launcher_sha256=sha(target),
        source_launcher_sha256=sha(old), candidate=str(out/'candidate'), assets=485, impact_slots=8,
        status='Prepared; release requires relevant H3/CI; gameplay acceptance pending')
    (out/'review-evidence.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps(evidence))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, required=True)
    prepare(parser.parse_args().workspace)
