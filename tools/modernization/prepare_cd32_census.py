"""Private CD32 M1P1 staging and bounded input-only observation, not a victory test.

No commercial data or emitted native snapshots may be committed. The neutral
input fixture is created here, not borrowed from another campaign. Exhaustion
ends the phase normally as an unsuccessful replay; never report mission PASS.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

from build_walk_native_probe import build
from compare_gameplay_traces import compare

EXE = '181614177ad717f463d443d68a8272ec0effd1acfd5de9b993a5f8d3869f9f62'
PROBE = '84d5a8f05908d0d1df723ab182f52f42bd221e32f23651a1e9c7b8874ccafa23'
SDL = '167790565d69e62a3ba357a22299cb10a8480452a9f392524fefe127779143c8'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def save(path, value):
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')


def prepare(a):
    source, prior, out = a.source.resolve(), a.prior.resolve(), a.out.resolve()
    assert not out.exists() and not out.is_relative_to(source)
    review = prior/'m1p3-continuity-review-v1'
    probe = prior/'m1p3-scene-inventory-v1'
    assert sha(review/'native_probe.exe') == EXE
    assert sha(review/'SDL3.dll') == SDL
    assert sha(probe/'build/Release/native_probe.exe') == PROBE
    needle = 'if(!nonBlack)return classic("black-palette");'
    expected = '#include "scene_native_probe.hpp"\n'+build().replace(
        needle, needle+'\n        if(!paletteTransition)openfodder::ExportSceneNativeCensus(scene,current.indexed.colors);')
    assert (probe/'project/WindowHD.cpp').read_text() == expected
    campaign = json.loads((source/'Campaigns/Cannon Fodder.ofc').read_text())
    assert campaign['Missions'][0]['Phases'][0]['MapName'] == 'mapm1'
    out.mkdir(parents=True)
    data = out/'data'
    (data/'Data').mkdir(parents=True)
    shutil.copytree(source/'Data/Amiga_CD', data/'Data/Amiga_CD')
    # Shared frontend assets only; no competing retail/demo edition is staged.
    shutil.copytree(source/'Data/Plus', data/'Data/Plus')
    shutil.copytree(source/'Scripts', data/'Scripts')
    (data/'Campaigns').mkdir()
    shutil.copyfile(source/'Campaigns/Cannon Fodder.ofc', data/'Campaigns/Cannon Fodder.ofc')
    for mode, executable in [('classic', review/'native_probe.exe'),
                             ('census', probe/'build/Release/native_probe.exe')]:
        folder = out/mode
        folder.mkdir()
        shutil.copyfile(executable, folder/'native_probe.exe')
        shutil.copyfile(review/'SDL3.dll', folder/'SDL3.dll')
    params = dict(mSkipIntro=True, mSkipToMission=True, mSkipBriefing=True,
        mSkipService=True, mWindowMode=True, mIntegerScaling=True, mRandom=False,
        mDefaultPlatform=2, mCampaignName='Cannon Fodder', mMissionNumber=1,
        mPhaseNumber=1, mUnitTesting=True, mSinglePhase=True, mSpritesMax=45,
        mSpawnEnemyMax=10, mCheatsEnabled=False)
    states = [{'1': t, '2': 160, '3': 100, '4': 0} for t in range(1, 601)]
    if a.profile == 'sweep':
        # Input coordinates only, derived from actual CD32 initial actors.
        # No entities, weapons, aggression, logical clocks or RNG are patched.
        states = []
        for t in range(1, 1801):
            x, y, buttons = 160, 100, 0
            if 60 <= t < 66:
                x, y, buttons = 150, 165, 1
            elif 120 <= t < 550:
                x, y, buttons = 70, 78, 2
            elif 550 <= t < 1000:
                x, y, buttons = 97, 57, 2
            elif 1000 <= t < 1500:
                x, y, buttons = 228, 44, 2
            states.append({'1':t, '2':x, '3':y, '4':buttons})
    fixture = dict(SaveVersion=3, Seed1=24036, Seed2=-4914, Seed3=21845, Seed4=0,
        InputTicks=0, mEngineTicks=0, mPlatform=2, Timestamp=0,
        mParams=json.dumps(params), mEvents=[],
        mStates=states, mVideoTicks=list(range(1, len(states)+102)))
    tests = data/'Tests/Cannon Fodder'
    tests.mkdir(parents=True)
    save(tests/'m1p1.ofd', fixture)
    copied = {p.name: sha(p) for p in (data/'Data/Amiga_CD').iterdir() if p.is_file()}
    assert len(copied) == 277
    assert all(sha(source/'Data/Amiga_CD'/name) == digest for name,digest in copied.items())
    save(out/'copy-manifest-private.json', copied)
    save(out/'prepared.json', dict(schema=1, scope='CD32 M1P1 mapm1, input-only '+a.profile,
        input_ticks=len(states),
        cd32_files=len(copied), edition_directories=['Amiga_CD', 'Plus'],
        campaign_sha256=sha(data/'Campaigns/Cannon Fodder.ofc'),
        fixture_sha256=sha(tests/'m1p1.ofd'), classic_exe_sha256=EXE,
        census_exe_sha256=PROBE, diagnostic_source_matches=True,
        limitations=['New synthetic inputs, not a recorded successful playthrough',
                    'Input exhaustion is expected to report phase failure; not mission qualification',
                    'No new native banks/signatures admitted to HD catalogs']))
    print('Prepared private CD32 data:', len(copied), 'files;', a.profile, len(states), 'input ticks')


def run(a):
    out = a.out.resolve()
    data = out/'data'
    mode = a.mode
    target = out/(mode+'-observation')
    target.mkdir()
    (target/'traces').mkdir()
    (target/'snapshots').mkdir()
    (target/'profile').mkdir()
    env = {k:v for k,v in os.environ.items() if not k.startswith(('OPENFODDER_', 'SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', SDL_RENDER_DRIVER='software',
        USERPROFILE=str(target/'profile'), OPENFODDER_TEST_FIRST_PHASE='1',
        OPENFODDER_TRACE_DIR=str(target/'traces'),
        OPENFODDER_TRACE_REPLAY_SHA256=sha(data/'Tests/Cannon Fodder/m1p1.ofd'),
        OPENFODDER_TRACE_SETTINGS_SHA256=sha(out/'prepared.json'),
        OPENFODDER_TEST_MISSION_PRESENTATIONS='1')
    if mode == 'census':
        for key in ('PLAYER_CATALOG','ENEMY_CATALOG','BLOOD_CATALOG','IMPACT_CATALOG',
                    'BLOOD_DIRECTIONS','PRESENT_MISSION_LAYERS','CAPTURE_SOLDIER',
                    'SOLDIER_ORDERED_HYBRID','ORDERED_COVERAGE','ORDERED_KEYS','HD_DIAGNOSTICS'):
            env['OPENFODDER_'+key] = '1'
        env.update(OPENFODDER_SOLDIER_HD='12', OPENFODDER_NATIVE_SCENE_OUT=str(target/'snapshots'),
            OPENFODDER_SOLDIER_ORDERED_MANIFEST=str(a.candidate.resolve()/'candidate-manifest.json'))
    exe = out/mode/'native_probe.exe'
    command = [str(exe), '--appveyor', '--unit-test', '--nosound', '--window', '--amiga',
        '--campaign', 'Cannon Fodder', '--mission', '1', '--phase', '1', '--skipbriefing']
    with (target/'engine.log').open('w') as stream:
        proc = subprocess.run(command, cwd=data, env=env, stdout=stream,
            stderr=subprocess.STDOUT, timeout=120, check=False)
    traces = list((target/'traces').glob('*.jsonl'))
    assert len(traces) == 1, 'Expected one actual CD32 phase trace, not skipped tests'
    with traces[0].open() as stream:
        meta = json.loads(next(stream))
        records = [json.loads(line) for line in stream]
        count = len(records)
    assert meta['campaign'] == 'Cannon Fodder' and meta['mission'] == meta['phase'] == 1
    assert meta['resource_platform'] == 'Amiga' and count > 0
    snapshots = list((target/'snapshots').glob('*.json'))
    final = records[-1]['state']['game']
    qualified = proc.returncode == 0 and final['phase_won'] and not final['phase_aborted']
    mission = 'PASS replay completed' if qualified else 'PENDING: bounded observation without mission victory'
    save(target/'observation.json', dict(schema=1, mode=mode, exit_code=proc.returncode,
        samples=count, trace_metadata=meta, snapshots=len(snapshots),
        log_sha256=sha(target/'engine.log'), trace_sha256=sha(traces[0]),
        final_game=final, mission_qualification=mission))
    if mode == 'census':
        assert snapshots, 'Census must contain actual native commands'
        classic = out/'classic-observation/traces'/traces[0].name
        mismatch = compare(classic, traces[0])
        assert mismatch is None, mismatch
        save(target/'classic-equivalence.json', dict(status='PASS bounded classic/census equivalence',
            samples=count, mission_qualification=mission, snapshots=len(snapshots)))
    print(mode, 'samples', count, 'native metadata', len(snapshots), 'exit', proc.returncode,
          ';', mission)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, required=True)
    sub = parser.add_subparsers(dest='action', required=True)
    prep = sub.add_parser('prepare')
    prep.add_argument('--source', type=Path, required=True)
    prep.add_argument('--prior', type=Path, required=True)
    prep.add_argument('--profile', choices=('idle','sweep'), default='idle')
    execute = sub.add_parser('run')
    execute.add_argument('--mode', choices=('classic','census'), required=True)
    execute.add_argument('--candidate', type=Path)
    args = parser.parse_args()
    if args.action == 'prepare':
        prepare(args)
    else:
        if args.mode == 'census' and args.candidate is None:
            parser.error('census requires the unchanged prior candidate')
        run(args)
