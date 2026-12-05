"""Create a distinct opt-in navy review launcher, preserving all prior launchers."""
import argparse
import json
import shutil
from pathlib import Path
from prepare_enemy_blue_candidate import ROOT, load, sha


def prepare(workspace):
    out = workspace/'enemy-blue-review-v1'
    script = workspace/'Probar-P1-EnemigosAzules.ps1'
    command = workspace/'PROBAR_ENEMIGOS_AZULES_P1.cmd'
    assert not any(p.exists() for p in (out, script, command)), 'Preserve previous review packages'
    old_evidence = load(ROOT/'docs/modernization/evidence/enemy-review-p1-ready-v1.json')
    frozen = {Path(p): digest for p,digest in old_evidence['previous_launchers'].items()}
    frozen[workspace/'PROBAR_ENEMIGOS_P1.cmd'] = old_evidence['files']['PROBAR_ENEMIGOS_P1.cmd']
    frozen[workspace/'Probar-P1-Enemigos.ps1'] = old_evidence['files']['Probar-P1-Enemigos.ps1']
    assert all(sha(p) == digest for p,digest in frozen.items())
    previous = workspace/'enemy-final-review'
    for name in ('native_probe.exe', 'SDL3.dll'):
        assert sha(previous/name) == old_evidence['files'][name]
    candidate = workspace/'enemy-blue-technical-v1/12x'
    manifest = load(candidate/'candidate-manifest.json')
    assert len(manifest['assets']) == 473 and manifest['density'] == 12
    assert all(sha(candidate/a['file']) == a['sha256'] for a in manifest['assets'])
    text = (workspace/'Probar-P1-Enemigos.ps1').read_text(encoding='utf-8')
    old_digest = old_evidence['files']['candidate-manifest.json'].upper()
    assert text.count(old_digest) == 1
    text = text.replace(old_digest, sha(candidate/'candidate-manifest.json').upper())
    text = text.replace('enemy-final-review/', 'enemy-blue-review-v1/')
    text = text.replace('OpenFodder-P1-Enemigos-', 'OpenFodder-P1-EnemigosAzules-')
    text = text.replace('enemigos-snapshots-', 'enemigos-azules-snapshots-')
    out.mkdir()
    shutil.copytree(candidate, out/'candidate')
    for name in ('native_probe.exe', 'SDL3.dll'):
        shutil.copyfile(previous/name, out/name)
    script.write_text(text, encoding='utf-8')
    cmd = (workspace/'PROBAR_ENEMIGOS_P1.cmd').read_text().replace('Probar-P1-Enemigos.ps1', script.name)
    command.write_text(cmd)
    assert all(sha(p) == digest for p,digest in frozen.items())
    result = dict(schema=1, status='Integrity checked; launcher -Comprobar and Miguel review pending',
        directory=str(out), launcher=str(command), frozen_previous_launchers=len(frozen),
        manifest_sha256=sha(out/'candidate/candidate-manifest.json'),
        executable_sha256=sha(out/'native_probe.exe'), sdl_sha256=sha(out/'SDL3.dll'),
        launcher_sha256=sha(command), script_sha256=sha(script))
    (out/'review-evidence.json').write_text(json.dumps(result, indent=2)+'\n')
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--workspace', type=Path, required=True)
    print(json.dumps(prepare(p.parse_args().workspace)))
