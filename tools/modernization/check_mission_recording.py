"""Actual producer adapters and coordinator hooks under shadow recording.
Synthetic resources, simulation and SDL. Not a real-video engine replay.
"""
import argparse, os, re, subprocess, tempfile
from pathlib import Path
from audit_contract import without_audit, without_soldier_hook, HOOKS
from native_viewer_contract import without_native_viewer
from check_final_timer_equivalence import function
from check_pause_presentation import build_code
BASELINE='fb44314e6baedd17691e7ac9c9ac9fedab495994'

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--emit',type=Path,help='Emit the real C++ fixture for another compiler')
 parser.add_argument('--exe',type=Path,help='Run an already-built fixture with the complete mode matrix')
 args=parser.parse_args()
 root=Path(__file__).resolve().parents[2]
 paths=['Source/Graphics.cpp','Source/PC/Graphics_PC.cpp','Source/Amiga/Graphics_Amiga.cpp','Source/Surface.cpp','Source/Fodder.cpp']
 current={p:(root/p).read_text() for p in paths}
 for p,s in current.items():
  s=without_native_viewer(s)
  original=subprocess.check_output(['git','show',BASELINE+':'+p],cwd=root,text=True)
  if p=='Source/Graphics.cpp':
   # Only the two reviewed presentation hooks differ; functional cursor tests
   # verify pixels are suppressed without changing legacy register effects.
   for hook in ('    if (prepared.isCursor && prepared.suppressCursorPixels) return;\n',
                '    prepared.suppressCursorPixels = mFodder->mWindow->IsMissionCursorInBand();\n'):
    assert s.count(hook)==1, 'Cursor band hook changed; review HUD tests'
    s=s.replace(hook,'')
  assert without_audit(s)==original, 'Non-diagnostic producer change: '+p
 for hook in HOOKS: assert any(hook in without_soldier_hook(without_native_viewer(s)) for s in current.values()), 'Unused canonical hook'
 raw=lambda p,sig:function(current[p],sig,preserve_audit=True)
 code='#include "Utils/NativeSceneRecorder.hpp"\n#include "Utils/NativePlaySource.hpp"\n'+build_code(root).split('struct Window{')[0]
 for name in ('Save','Restore'):
  sig='void cSurface::'+name+'('
  code=code.replace(function(current['Source/Surface.cpp'],sig),raw('Source/Surface.cpp',sig))
 code+=raw('Source/Surface.cpp','void cSurface::clearBuffer(')+'\n'
 code+=raw('Source/Surface.cpp','void cSurface::CopyEffectivePalette(')+'\n'
 code+=(root/'tools/modernization/mission_recording_fixture.inc').read_text()
 for sig in ('void cGraphics::Video_Draw_8_Prepared(', 'void cGraphics::Video_Draw_8_Resolved(', 'openfodder::SidebarDraw cGraphics::CaptureSidebarDraw(', 'void cGraphics::Sidebar_Copy_To_Surface_Common('):
  code+=raw('Source/Graphics.cpp',sig)+'\n'
 for backend in ('PC','Amiga'):
  p=f'Source/{backend}/Graphics_{backend}.cpp'
  for sig in (f'openfodder::TerrainDraw cGraphics_{backend}::CaptureVisibleTerrain(',f'void cGraphics_{backend}::MapTiles_Draw('): code+=raw(p,sig)+'\n'
 for name in ('Interrupt_Redraw','Video_SurfaceRender','Phase_Paused'):
  code+=raw('Source/Fodder.cpp','void cFodder::'+name+'(')+'\n'
 code+=(root/'tools/modernization/mission_recording_cases.inc').read_text()
 if args.emit:
  args.emit.write_text(code);return
 with tempfile.TemporaryDirectory(prefix='mission-recording-') as td:
  src=Path(td)/'test.cpp';exe=Path(td)/'test';src.write_text(code)
  if args.exe: exe=args.exe.resolve()
  else: subprocess.run(['g++','-std=c++14','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-pthread','-I',str(root/'Source'),str(src),'-o',str(exe)],check=True)
  digests=[]
  for pose, publication, schedule in [(pose,pub,n) for pose in ('0','1') for pub,n in [('0','5'),('1','0'),('1','1'),('1','5')]]:
   result=subprocess.run([str(exe)],check=True,text=True,stdout=subprocess.PIPE,env={**os.environ,'OPENFODDER_SCR60_RETAIN':'0','OPENFODDER_AUDIT_MISSION_LAYERS':'1' if publication=='0' else '0','OPENFODDER_PRESENT_MISSION_LAYERS':publication,'OPENFODDER_REPLACE_SOLDIER_POSE':pose,'OPENFODDER_TEST_MISSION_PRESENTATIONS':schedule,'ASAN_OPTIONS':os.environ.get('ASAN_OPTIONS','detect_leaks=0')})
   print(result.stdout,end='')
   matches=re.findall(r'^TRANSITIONS: 48 digest=(\d+)$',result.stdout,re.M)
   assert len(matches)==1,'Missing joined mission/pause evidence'
   digests.append(matches[0])
  assert len(set(digests))==1,'Mission/pause logical state depends on presentation count'
if __name__=='__main__':main()
