"""Review directional-blood feasibility and current gameplay log without engine changes."""
import argparse
import json
from audit_blood_feedback import audit


if __name__ == '__main__':
    from pathlib import Path
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('log', 'snapshots', 'evidence'):
        p.add_argument('--'+key, type=Path, required=True)
    a = p.parse_args()
    result = audit(a.log, a.snapshots)
    result['status'] = 'Read-only V2 review and feasibility; directional prototype not implemented or authorized by this report'
    result['feedback'] = dict(date='2026-12-04', user='V2 blood is better; asks whether it can shoot from the body in different directions',
                              acceptance='Improvement reported; directional behavior and global gameplay acceptance remain pending')
    result['findings'] = [
        'Sprite_Create_BloodTrail copies position/fractions and height, then adds(3,-8); it does not retain parent facing or owner link',
        'Sprite_Handle_BloodTrail decrements height and advances native F0..3; it does not move XY or select visual direction',
        'NativeBloodCatalog selects one asset per format/frame; V2 therefore has one fixed painted orientation',
        'Current 16x6 body artwork must match native geometry; V2 root lies near left/bottom of its paint box, leaving insufficient room for an equally sized leftward/downward jet at the same origin',
        'Presentation generation is an identity only: NextPresentationSerial also serves recording intervals and coverage; do not use its value to choose orientation if cadence-independent selection is required',
        'Snapshot folder contains native resource metadata, not visual blood screenshots; origin correctness still needs a visual prototype review']
    result['source_contract']['direction_sources'] = ['Source/Sprites.cpp:786', 'Source/Sprites/Sprite_Core.cpp:2414',
        'Source/Utils/NativeBloodCatalog.hpp:48', 'Source/Utils/OrderedSoldierArt.hpp:169',
        'Source/Utils/SoldierSemantic.hpp:7', 'Source/Surface.hpp:66']
    result['proposal'] = dict(status='PROPOSED; scope/visual choice pending',
        first_prototype='Two painted directions: reuse current rightward stream; author leftward reference first, then its remaining frames',
        selection='Choose once per successful emission using presentation-only birth metadata derived from logical event data; keep direction for F0..3',
        anchor='Freeze native emission origin; add validated HD paint origin/extent so both directions emerge from the same point without squeezing or moving the command',
        guarantees='Native XY/height/timing/order/RNG and optional classic mode unchanged; no live owner pointer or nearest-soldier inference; no shadow-field repurposing',
        art='Dedicated painted direction with coherent lighting, not a reflected copy',
        tests='Direction stable across frames/repeated presentations/cadences; two effects, recycling, bounds, occlusion, Save/Restore, budget, fallback, H3/Windows-Linux/sanitizers after runtime changes',
        exclusions=['Real projectile/particle physics', 'Hit-dependent trajectory or wound location', 'Type6 bullet impacts', 'Other families and phaseB'])
    result['next'] = 'Miguel decision on bounded two-direction presentation prototype; preserve V2 pilot'
    a.evidence.write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps({k: result[k] for k in ('transactions', 'outcomes', 'unresolved', 'bleeding_hd', 'impact_classic')}))
