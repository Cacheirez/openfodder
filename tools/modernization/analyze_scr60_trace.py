"""Analyze bounded interactive SCR60 traces; no visual acceptance verdict.

No raw pixels, commercial data or absolute paths are emitted. Time is SDL
present-return time, not monitor scanout. Buffer loss is explicit coverage loss.
"""
import argparse
import bisect
import csv
import hashlib
import json
import math
from pathlib import Path
from analyze_scr60_scroll import distribution


def analyze(folder):
    summary=json.loads((folder/'trace-summary.json').read_text(encoding='utf-8'))
    if summary['schema']!=2:raise ValueError('Unsupported trace schema; preserve capture and use matching analyzer')
    if summary['files_closed_ok'] is not True:
        raise ValueError('Trace files incomplete; no complete-coverage claim')
    csv_path=folder/'scroll.csv'
    entries=[]
    integer=('kind','ns','duration_ns','epoch','scene','publication','producer','logic')
    decimal=('alpha','x','y','a','b')
    with csv_path.open(newline='',encoding='utf-8') as f:
        reader=csv.DictReader(f)
        if reader.fieldnames!=list(integer+decimal):raise ValueError('Unexpected trace schema')
        for raw in reader:
            if set(raw)!=set(integer+decimal) or any(v is None for v in raw.values()):raise ValueError('Malformed trace row')
            r={k:int(raw[k]) for k in integer}
            r.update({k:float(raw[k]) for k in decimal})
            if any(r[k]<0 for k in integer) or not all(math.isfinite(r[k]) for k in decimal):
                raise ValueError('Invalid trace values')
            if r['kind'] not in (1,2,3,4,5,7,9):raise ValueError('Unknown trace kind')
            entries.append(r)
    if len(entries)!=summary['records']:raise ValueError('Truncated CSV')
    entries.sort(key=lambda r:r['ns'])
    maps_path=folder/'maps.csv'
    with maps_path.open(newline='',encoding='utf-8') as f:
        reader=csv.DictReader(f)
        if reader.fieldnames!=['ns','scene','edition','map','decoded_map_sha256']:
            raise ValueError('Unexpected loaded-map schema')
        maps=list(reader)
    if len(maps)!=summary['maps']:raise ValueError('Truncated maps')
    for row in maps:
        row['ns']=int(row['ns']);row['scene']=int(row['scene'])
        if len(row['decoded_map_sha256'])!=64 or any(c not in '0123456789abcdef' for c in row['decoded_map_sha256']):
            raise ValueError('Invalid loaded-map identity')
    frames=[r for r in entries if r['kind']==1 and r['a']==1]
    # Schema2: kind1.b encodes inputScene*2 + visual-token bit. This records
    # pause/overview/GUI even when the temporal runtime has already been reset.
    for r in frames:
        if r['b']!=int(r['b']) or r['b']<0:raise ValueError('Invalid screen context')
        r['input_scene']=int(r['b'])//2
        r['visual_token']=bool(int(r['b'])&1)
    key=lambda r:(r['epoch'],r['scene'],r['publication'])
    confirmed={}
    for r in frames:
        if r['publication']:
            if key(r) in confirmed:raise ValueError('Duplicate confirmed publication')
            confirmed[key(r)]=r
    consumers={}
    for r in entries:
        if r['kind']==2:
            if key(r) not in confirmed:raise ValueError('Consumer has no confirmed SDL present')
            if key(r) in consumers:raise ValueError('Duplicate consumer publication')
            consumers[key(r)]=r
    resets=sorted(r['ns'] for r in entries if r['kind'] in (3,4))
    rejects=sorted(r['ns'] for r in entries if r['kind']==5 and r['a']==0)
    def between(series,a,b):return bisect.bisect_right(series,b)-bisect.bisect_right(series,a)
    intervals=[];unmarked=[];world=[];gaps=[];camera_speeds=[];equal_camera=0;camera_pairs=0
    for a,b in zip(frames,frames[1:]):
        if b['ns']<=a['ns']:raise ValueError('Non-increasing SDL present times')
        dt=(b['ns']-a['ns'])/1e6;intervals.append(dt)
        same=a['epoch']==b['epoch'] and a['scene']==b['scene']
        resets_here=between(resets,a['ns'],b['ns'])
        if same and not resets_here:unmarked.append(dt)
        if same and a['input_scene']==b['input_scene']==1:world.append(dt)
        ca,cb=consumers.get(key(a)),consumers.get(key(b))
        distance=None
        if same and ca and cb:
            camera_pairs+=1;distance=math.hypot(cb['x']-ca['x'],cb['y']-ca['y'])
            equal_camera+=int(distance==0);camera_speeds.append(distance*1000/dt)
        gaps.append(dict(end_ms=(b['ns']-frames[0]['ns'])/1e6,interval_ms=dt,scene=b['scene'],epoch=b['epoch'],
                         scene_or_epoch_changed=not same,resets=resets_here,
                         input_rejections=between(rejects,a['ns'],b['ns']),planned_camera_distance=distance,input_scene=b['input_scene']))
    inputs=[r for r in entries if r['kind']==5 and r['b']==2]
    stale=0;unknown_expiry=0
    for r in inputs:
        source=confirmed.get(key(r))
        if source and source['visual_token'] and source['alpha']>0:
            stale+=int(r['a']==0 and r['ns']>source['alpha'])
        else:unknown_expiry+=1
    scene_ids={r['scene'] for r in frames}
    per_scene=[]
    for scene in sorted(scene_ids):
        scoped=[r for r in frames if r['scene']==scene]
        ds=[(b['ns']-a['ns'])/1e6 for a,b in zip(scoped,scoped[1:]) if a['epoch']==b['epoch']]
        per_scene.append(dict(scene=scene,presents=len(scoped),same_epoch_intervals_ms=distribution(ds)))
    coverage='COMPLETE_BUFFER' if not summary['dropped'] and not summary['maps_dropped'] else 'TRUNCATED_BUFFER'
    return dict(schema=1,coverage=coverage,technical_observation_only=True,visual_acceptance='PENDING_MIGUEL',
        smoothness_pass=None,recorder=summary,
        successful_presents=len(frames),failed_present_calls=sum(r['kind']==1 and r['a']==0 for r in entries),
        temporal_consumer_presents=sum(r['a']==1 for r in consumers.values()),
        consumer_native_recovery_presents=sum(r['a']==0 for r in consumers.values()),
        all_present_intervals_ms=distribution(intervals),same_scene_epoch_unmarked_intervals_ms=distribution(unmarked),
        same_scene_epoch_world_intervals_ms=distribution(world),
        presents_gaps_over_33_334_ms=sum(v>1000/30 for v in intervals),presents_gaps_over_50_ms=sum(v>50 for v in intervals),
        largest_gaps=sorted(gaps,key=lambda r:r['interval_ms'],reverse=True)[:12],per_scene=per_scene,
        camera_comparable_intervals=camera_pairs,planned_camera_equal_intervals=equal_camera,
        planned_camera_speed_units_per_second=distribution(camera_speeds),
        resets=sum(r['kind']==3 for r in entries),native_input_reset_requests=sum(r['kind']==4 and r['a']==2 for r in entries),
        right_input=dict(checks=len(inputs),accepted=sum(r['a']==1 for r in inputs),rejected=sum(r['a']==0 for r in inputs),
            fresh_hold_samples=sum(r['alpha']==1 for r in inputs),expired_token_rejections=stale,expiry_unknown=unknown_expiry,
            scope='Input adapter admission only; not a shot count or gameplay acceptance'),
        costs_ms={name:distribution([r['duration_ns']/1e6 for r in entries if r['kind']==kind])
            for kind,name in [(1,'sdl_present'),(2,'consumer_total'),(5,'world_input_adapter'),(7,'stage'),(9,'visual_age')]},
        loaded_maps=maps,loaded_maps_cd32_only=all(m['edition']=='Amiga_CD' for m in maps) if maps else None,
        scroll_sha256=hashlib.sha256(csv_path.read_bytes()).hexdigest(),maps_sha256=hashlib.sha256(maps_path.read_bytes()).hexdigest(),
        limitations=['SDL return timestamps are not display scanout or click-to-photon measurements',
            'Camera coordinates are compositor parameters, not readback proof of distinct pixels',
            'Input rejection/reset correlation does not by itself establish causality',
            'Buffer loss or abnormal exit leaves uncovered intervals; never infer missing samples',
            'Recorder closes once; any shutdown tail after close may be unobserved',
            'Diagnostic code and existing engine diagnostics add overhead; compare equal configurations',
            'Map marker follows native resource-loader return; not proof of mission/scene acceptance',
            'Decoded-map SHA identifies loaded memory, not the compressed map file hash',
            'Global and per-scene distributions include user pauses; inspect lifecycle markers and the timeline'])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--trace',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();result=analyze(a.trace)
    with a.out.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2,allow_nan=False);f.write('\n')
    print('Interactive trace analyzed; human smoothness acceptance remains pending.')
