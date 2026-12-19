"""One existing swim direction, immutable masters and an approved anatomy-width reference."""
import argparse
import json
import math
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw
from prepare_enemy_blue import ROOT, sha, polygon_mask
from reframe_swimming_pose import export,pose_manifest


def load(path): return json.loads(path.read_text(encoding='utf-8'))


def entry(sheet,frame):
    return next(p for p in load(ROOT/'assets/modernization/enemy-blue-pose-art.json')['poses']
                if p['pose']['sheet']==sheet and p['pose']['frame']==frame)


def helmet(source, polygons):
    image=Image.open(source).convert('RGBA')
    return ImageChops.multiply(polygon_mask(image.size,polygons),image.getchannel('A')).point(lambda v:255 if v>=128 else 0).getbbox()


def body_colour_bbox(source, crop):
    image=Image.open(source).convert('RGBA');h,s,v=image.convert('HSV').split()
    mask=h.point([255 if x<=32 or 120<=x<=190 else 0 for x in range(256)])
    for channel,limit in ((s,48),(v,40),(image.getchannel('A'),128)):
        mask=ImageChops.multiply(mask,channel.point([255 if x>=limit else 0 for x in range(256)]))
    region=Image.new('L',image.size);ImageDraw.Draw(region).rectangle((crop[0],crop[1],crop[2]-1,crop[3]-1),fill=255)
    return ImageChops.multiply(mask,region).getbbox()


def target_width():
    ref=load(ROOT/'assets/modernization/swim-scale-enemy-d2/f0/manifest.json')
    p=entry(0x5c,0);config=load(ROOT/p['config']);box=helmet(ROOT/p['directory']/'source.png',config['helmet'])
    return (box[2]-box[0])*ref['export']['placement']['width']/(ref['export']['crop'][2]-ref['export']['crop'][0])


def player_path(direction,frame):
    sheet=0x18+direction;prefix='pose' if direction in (3,4) else 'swim'
    return ROOT/f'assets/modernization/demo-a1-player-{prefix}-{sheet:x}-f{frame}/manifest.json'


def player_reference(direction,path):
    canvas=Image.new('RGB',(1240,500),(66,66,66));draw=ImageDraw.Draw(canvas);rows=[]
    for f in (0,1):
        original=player_path(direction,f);m=pose_manifest(original);src=(original.parent/m['source']['file']).resolve()
        im=Image.open(src).convert('RGBA').crop(m['export']['crop']);im.thumbnail((610,450))
        canvas.paste(im,(f*620,30),im);draw.text((f*620+5,5),f"{0x18+direction:02X}/F{f}",fill='white')
        rows.append(dict(frame=f,crop=m['export']['crop'],display_size=im.size))
    canvas.save(path);return rows


def display_rois(direction,rois):
    result=[]
    for f,roi in enumerate(rois):
        original=player_path(direction,f);m=pose_manifest(original);c=m['export']['crop'];im=Image.open((original.parent/m['source']['file']).resolve()).crop(c);im.thumbnail((610,450))
        result.append([round(c[0]+roi[0]*(c[2]-c[0])/im.width),round(c[1]+(roi[1]-30)*(c[3]-c[1])/im.height),
                       round(c[0]+roi[2]*(c[2]-c[0])/im.width),round(c[1]+(roi[3]-30)*(c[3]-c[1])/im.height)])
    return result


def review(out, actor, direction):
    canvas=Image.new('RGB',(5*208,430),(78,86,66));draw=ImageDraw.Draw(canvas)
    registry=load(out/'calibration.json')
    for i,(title,kind,frame) in enumerate([('Marcha propia','walk',0),('AntesF0','old',0),('CorregidoF0','new',0),('AntesF1','old',1),('CorregidoF1','new',1)]):
        draw.text((i*208+4,5),title,fill='white')
        for density,y in ((12,30),(8,250)):
            if kind=='new': path=out/f'f{frame}/manifest.json'
            elif kind=='old':path=ROOT/registry['frames'][frame]['original_manifest']
            else:
                if actor=='enemy':path=ROOT/entry(0x42+direction,0)['directory']/'export/manifest.json'
                else:
                    catalog=load(Path(registry['private_candidate'])/'candidate-manifest.json')
                    p=next(p for p in catalog['player_catalog']['poses'] if p['format']==1 and p['type']==0 and p['sheet']==direction and p['frame']==0)
                    base=Path(registry['private_candidate']) if density==12 else Path(registry['private_candidate']).parent.parent/'enemy-blue-technical-v1/8x'
                    catalog=load(base/'candidate-manifest.json');a=next(a for a in catalog['assets'] if a['id']==p['assets']['12'].replace('12x',f'{density}x').replace('-12',f'-{density}'))
                    image=Image.frombytes('RGBA',(16*density,14*density),(base/a['file']).read_bytes());canvas.paste(image,(i*208+8,y),image);continue
            manifest=pose_manifest(path);asset=next(a for a in manifest['assets'] if a['density']==density)
            image=Image.frombytes('RGBA',(16*density,14*density),(path.parent/asset['file']).read_bytes())
            canvas.paste(image,(i*208+8,y),image)
    canvas.save(out/'review.png')


def prepare(actor,direction,out,rois=None,preserve_head=False):
    assert not out.exists() and 0<=direction<=7
    target=target_width();frames=[]
    for f in (0,1):
        if actor=='enemy':
            p=entry(0x5a+direction,f);original=ROOT/p['directory']/'export/manifest.json';old=load(original)
            source=(original.parent/old['source']['file']).resolve();cap=helmet(source,load(ROOT/p['config'])['helmet'])
        else:
            original=player_path(direction,f);old=pose_manifest(original)
            source=(original.parent/old['source']['file']).resolve()
            assert rois is not None, 'Player helmet ROIs require explicit source inspection'
            l,t,r,b=rois[f];cap=helmet(source,[[[l,t],[r,t],[r,b],[l,b]]])
        assert cap
        oldcrop=old['export']['crop'];im=Image.open(source);scale=target/(cap[2]-cap[0])
        # Leave half a logical pixel beneath the former painted water envelope,
        # matching the approved D2 reference, while preserving all source masters.
        bottom=min(im.height,round(oldcrop[3]+.5/scale))
        height=math.ceil((bottom-oldcrop[1])*scale-1e-6)
        assert 1<=height<=14, 'Anatomy cannot fit native canvas; inspect this direction'
        top=round(bottom-height/scale)
        if top<0:
            top=0;bottom=min(im.height,round(height/scale))
        left=oldcrop[0]
        width=min(14,math.floor((im.width-left)*scale))
        assert width>=1
        right=round(left+width/scale)
        assert right<=im.width
        baseline=old['export']['placement']['y']+old['export']['placement']['height']
        assert height<=baseline, 'Scale cannot preserve the previous water anchor inside the native canvas'
        x=min(old['export']['placement']['x'],16-width);y=baseline-height
        if preserve_head or not left<=cap[0]<cap[2]<=right:
            # A right-facing master can place the long wake to the left.
            # Reframe that wake while retaining the former projected head centre;
            # never reflect the image or crop the helmet to force a target width.
            oldx=old['export']['placement']['x'];oldwidth=old['export']['placement']['width']
            centre=(cap[0]+cap[2])/2
            native_centre=oldx+(centre-oldcrop[0])*oldwidth/(oldcrop[2]-oldcrop[0])
            left=max(0,min(round(centre-(native_centre-x)/scale),im.width-round(width/scale)))
            right=round(left+width/scale)
        body=body_colour_bbox(source,oldcrop)
        if body:
            if body[0]<left:
                left=max(0,body[0]-round(.15/scale));right=round(left+width/scale)
            if body[2]>right:
                width=math.ceil((body[2]-left)*scale+.1)
                assert width<=16, 'Body cannot fit native canvas'
                x=min(x,16-width);right=round(left+width/scale)
            if body[1]<top:
                height=math.ceil((bottom-body[1])*scale+.1)
                assert height<=14, 'Body cannot fit native canvas'
                assert height<=baseline, 'Body cannot preserve native water anchor'
                y=baseline-height;top=max(0,round(bottom-height/scale))
            assert left<=body[0]<body[2]<=right and top<=body[1]<body[3]<=bottom, 'Body colour clipped'
        assert right<=im.width
        crop=[left,top,right,bottom];placement=[x,y,width,height]
        assert left<=cap[0]<cap[2]<=right and top<=cap[1]<cap[3]<=bottom, 'Helmet clipped'
        assert abs(width/(right-left)/(height/(bottom-top))-1)<.01, 'Anisotropic scale'
        frame=dict(frame=f,original_manifest=original.relative_to(ROOT).as_posix(),source_sha256=sha(source),
            helmet_source_bbox=cap,body_colour_bbox=body,water_anchor_baseline=baseline,target_helmet_width=target,scale=scale,crop=crop,placement=placement,
            actual_helmet_width=(cap[2]-cap[0])*width/(right-left))
        frames.append(frame)
    # One stroke may need a wider box to retain fingertips. Keep the pair's
    # canvas translation common so this safety margin cannot introduce jitter.
    common_x=min(frame['placement'][0] for frame in frames)
    for frame in frames:frame['placement'][0]=common_x
    out.mkdir()
    for frame in frames:
        export(ROOT/frame['original_manifest'],out/f"f{frame['frame']}",frame['crop'],frame['placement'])
    data=dict(actor=actor,direction=direction,preserve_previous_head_centre=preserve_head,target='Miguel approved enemyD2 helmet width at native scale',frames=frames,
        private_candidate='C:/Users/migue/.codex/visualizations/2026/11/19/01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3/enemy-blue-review-v1/candidate')
    (out/'calibration.json').write_text(json.dumps(data,indent=2)+'\n')
    review(out,actor,direction)
    return dict(actor=actor,direction=direction,target=target,frames=frames)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--actor',choices=('enemy','player'),required=True)
    p.add_argument('--direction',type=int,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--helmet-rois',help='Two inspected source-space rectangles, JSON')
    p.add_argument('--helmet-rois-display',help='Rectangles in each reference panel, including30px top label')
    p.add_argument('--reference-only',action='store_true')
    p.add_argument('--preserve-head-centre',action='store_true',help='Reduce oversized views about their previous projected head anchor')
    a=p.parse_args()
    if a.reference_only:print(json.dumps(player_reference(a.direction,a.out.resolve())))
    else:
        rois=json.loads(a.helmet_rois) if a.helmet_rois else display_rois(a.direction,json.loads(a.helmet_rois_display)) if a.helmet_rois_display else None
        print(json.dumps(prepare(a.actor,a.direction,a.out.resolve(),rois,a.preserve_head_centre)))
