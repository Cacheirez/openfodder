"""Host helpers for private SCR60 observers; existing toolchains only."""
import ctypes, os, shutil, subprocess, time
from pathlib import Path

def windows_probe(build,out,names):
    cache={}
    for line in (build/'CMakeCache.txt').read_text(encoding='utf-8').splitlines():
        if '=' in line and ':' in line and not line.startswith(('#','//')):
            k,v=line.split('=',1);cache[k.split(':')[0]]=v
    project=Path(cache['CMAKE_HOME_DIRECTORY']);text=(project/'CMakeLists.txt').read_text(encoding='utf-8')
    for name in names:
        old=(project/'WindowHD.cpp') if name=='WindowHD' else Path(__file__).resolve().parents[2]/'Source'/(name+'.cpp')
        assert text.count(old.as_posix())==1, 'private Windows project source changed: '+name
        text=text.replace(old.as_posix(),(out/(name+'.cpp')).as_posix())
    audio=(project/'Sound_Amiga.audio-observer.cpp').as_posix()
    if audio in text:
        text=text.replace(audio,(Path(__file__).resolve().parents[2]/'Source/Amiga/Sound_Amiga.cpp').as_posix())
    local=out/'project';local.mkdir();(local/'CMakeLists.txt').write_bytes(text.encode())
    cmake=cache['CMAKE_COMMAND']
    with (out/'build.log').open('w') as log:
        subprocess.run([cmake,'-S',str(local),'-B',str(out/'build'),'-DSDL3_DIR='+cache['SDL3_DIR']],check=True,stdout=log,stderr=subprocess.STDOUT)
        subprocess.run([cmake,'--build',str(out/'build'),'--config','Release','--parallel','2'],check=True,stdout=log,stderr=subprocess.STDOUT)
    exe=out/'build/Release/native_probe.exe'
    dll=Path(cache['SDL3_DIR']).parent/'lib/x64/SDL3.dll'
    shutil.copy2(dll,exe.parent/'SDL3.dll')
    return exe

def _memory(proc):
    if os.name=='nt':
        from ctypes import wintypes
        class Counters(ctypes.Structure):
            _fields_=[('cb',wintypes.DWORD),('PageFaultCount',wintypes.DWORD)]+[(n,ctypes.c_size_t) for n in ('PeakWorkingSetSize','WorkingSetSize','QuotaPeakPagedPoolUsage','QuotaPagedPoolUsage','QuotaPeakNonPagedPoolUsage','QuotaNonPagedPoolUsage','PagefileUsage','PeakPagefileUsage')]
        counters=Counters();counters.cb=ctypes.sizeof(counters)
        get=ctypes.windll.psapi.GetProcessMemoryInfo;get.argtypes=[wintypes.HANDLE,ctypes.c_void_p,wintypes.DWORD]
        if not get(int(proc._handle),ctypes.byref(counters),counters.cb):return 0,0
        return int(counters.PeakWorkingSetSize),int(counters.PeakPagefileUsage)
    try:
        values={r.split(':',1)[0]:int(r.split()[1])*1024 for r in Path('/proc/'+str(proc.pid)+'/status').read_text().splitlines() if r.startswith(('VmHWM:','VmPeak:'))}
        return values.get('VmHWM',0),values.get('VmPeak',0)
    except (OSError,ValueError):return 0,0

def run_measured(cmd,out,env,timeout=45):
    peak=0;address_peak=0;samples=0;begin=time.monotonic()
    with (out/'engine.log').open('w') as log:
        proc=subprocess.Popen(cmd,cwd=out,env=env,stdout=log,stderr=subprocess.STDOUT)
        while proc.poll() is None:
            rss,address=_memory(proc);peak=max(peak,rss);address_peak=max(address_peak,address);samples+=1
            if time.monotonic()-begin>timeout:
                proc.kill();proc.wait();raise subprocess.TimeoutExpired(cmd,timeout)
            time.sleep(.01)
    return subprocess.CompletedProcess(cmd,proc.returncode),dict(peak_rss_bytes=peak,peak_commit_bytes=address_peak if os.name=='nt' else None,peak_virtual_bytes=address_peak if os.name!='nt' else None,samples=samples,poll_ms=10,scope='whole private diagnostic process; GPU residency not measured')
