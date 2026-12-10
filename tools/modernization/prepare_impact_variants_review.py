"""Prepare a separate private impact review; preserve all earlier pilots."""
import argparse
import hashlib
import json
import shutil
from pathlib import Path


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def prepare(workspace):
    old = workspace/'Probar-P1-Impactos.ps1'
    previous = json.loads((workspace/'bullet-impact-review-v1/review-evidence.json').read_text())
    out = workspace/'impact-variants-review-v1'
    target = workspace/'Probar-P1-ImpactosVariantes.ps1'
    cmd = workspace/'PROBAR_IMPACTOS_VARIANTES_P1.cmd'
    assert not out.exists() and not target.exists() and not cmd.exists(), 'Preserve prior pilots'
    out.mkdir()
    shutil.copytree(workspace/'impact-variants-integration-v1/12x', out/'candidate')
    shutil.copyfile(workspace/'impact-variants-probe-build/Release/native_probe.exe', out/'native_probe.exe')
    shutil.copyfile(workspace/'bullet-impact-review-v1/SDL3.dll', out/'SDL3.dll')
    manifest = out/'candidate/candidate-manifest.json'
    data = json.loads(manifest.read_text())
    assert len(data['assets']) == 489 and len(data['impact_catalog']['poses']) == 16
    assert data['impact_catalog']['schema'] == 2 and data['impact_catalog']['density'] == 12
    assert {(p['format'], p['type'], p['sheet'], p['frame'], p['variant']) for p in data['impact_catalog']['poses']} == {
        (fmt, 6, 150, f, v) for fmt in (0, 1) for f in range(4) for v in (0, 1)}
    script = old.read_text(encoding='utf-8-sig')
    substitutions = {
        previous['executable_sha256'].upper(): sha(out/'native_probe.exe').upper(),
        previous['manifest_sha256'].upper(): sha(manifest).upper(),
        'bullet-impact-review-v1': out.name,
        'assets.Count -ne 485': 'assets.Count -ne 489',
        '485 activos': '489 activos',
        '60633216': '60854400',
        'Impactos': 'ImpactosVariantes',
        'impactos-snapshots': 'impactos-variantes-snapshots',
    }
    for before, after in substitutions.items():
        assert before in script, f'Expected previous launcher contract: {before}'
        script = script.replace(before, after)
    marker = "$start.EnvironmentVariables['OPENFODDER_IMPACT_CATALOG'] = '1'"
    assert marker in script
    script = script.replace(marker, marker+"\n$start.EnvironmentVariables['OPENFODDER_IMPACT_VARIANTS'] = '1'\n$start.EnvironmentVariables['OPENFODDER_IMPACT_BIRTH_TRACE'] = '1'")
    script=script.replace('impact_catalog.schema -ne 1','impact_catalog.schema -ne 2').replace('impact_catalog.poses.Count -ne 8','impact_catalog.poses.Count -ne 16')
    target.write_text(script, encoding='utf-8-sig')
    cmd.write_text(f'@echo off\npwsh -NoLogo -NoProfile -File "%~dp0{target.name}" %*\nif errorlevel 1 pause\n')
    evidence = dict(executable_sha256=sha(out/'native_probe.exe'), manifest_sha256=sha(manifest),
        sdl_sha256=sha(out/'SDL3.dll'), launcher=str(target), launcher_sha256=sha(target),
        source_launcher_sha256=sha(old), candidate=str(out/'candidate'), assets=489, impact_slots=16,
        status='Prepared; release requires relevant H3/CI; gameplay acceptance pending')
    (out/'review-evidence.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(json.dumps(evidence))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, required=True)
    prepare(parser.parse_args().workspace)
