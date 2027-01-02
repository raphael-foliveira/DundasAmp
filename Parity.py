"""Offline Windows REAPER regression test for DundasAmp 0.9.2. Requires numpy.
Call with the built DundasAmp.vst3 bundle as the first argument.
A separate instance works in its own temporary resource directory.
"""
import argparse
import base64
import shutil
import struct
import subprocess
import tempfile
import textwrap
from pathlib import Path
import numpy as np

TIGHT = [1, 0, 7, 4, 5, 5.5, -12, 1, 150, 8500, 105, 6800, 55, 10500,5,0,0,0]
CLEAN = [0, 0, 3, 5, 5, 5, -3, 1, 45, 12000, 30, 10500, 20, 13000,5,0,0,0]
CRUNCH = [2,0,5,4.5,6.5,5,-8,1,85,9500,55,7200,35,11000,4.5,0,0,0,70,8000]
BYPASS = CRUNCH + [1]
OLD_UNITY = [2] + TIGHT[1:]
FILTERS_OFF = TIGHT[:8] + [0]*6 + [5,0,0,0]
RANGES = [(0,2),(-24,24)] + [(0,10)]*4 + [(-36,6),(0,1)] + [(0,450),(0,18000)]*3 + [(0,10)] + [(-24,12)]*3
RANGES += [(0,450),(0,18000)]+[(0,1)]*9
RANGES += [(0,1),(-12,12),(-12,12),(250,2000),(-12,12),(0,10),(-12,18)]
PEDAL_OFF = [0,0,0,800,0,0,0]
IR = np.zeros((2050,2), dtype='<f4')
IR[0], IR[27], IR[511], IR[512], IR[1023], IR[2049] = (
    [.7,.55], [0,-.08], [-.12,.21], [.28,0], [0,.125], [.132,-.053])
NAME = 'fixture.wav'

def encode(b):
    return '\n        '.join(textwrap.wrap(base64.b64encode(b).decode(),128))

def graphic_cases():
    neutral=[0.]*4 + [x for _ in range(4) for hz in (70,200,600,1800,5000,12000)
                      for x in (0,0,hz,0,1,1)]
    result=[None,neutral]
    for stage in range(4):
        for kind,freq,db in [(0,710,6),(1,97,0),(2,150,-5),(3,4700,0),(4,3800,5)]:
            x=neutral.copy()
            b=4+stage*36+6*kind
            x[b:b+6]=[1,kind,freq,db,1.25 if kind==0 else .75,stage]
            result.append(x)
    x=neutral.copy()
    for stage in range(4):
        for j in range(6):
            b=4+36*stage+6*j
            x[b:b+6]=[1,0,150+350*j,(-1)**j*1.5,.875,1]
    result.append(x)
    result.append([1]*4+x[4:])
    return result

def effect(v, ir, vst, graph=None,power=None,post=None):
    # Serialization follows the private .rpp fixtures exported by REAPER 7.86.
    legacy = v is OLD_UNITY
    if not legacy:
        if len(v)<=29:
            v = v + [0]*(29-len(v)) + PEDAL_OFF
        assert len(v)==len(RANGES)
    if vst:
        normalized = [(a-lo)/(hi-lo) for a,(lo,hi) in zip(v,RANGES)]
        if legacy:
            core = struct.pack('<i19d',3,*normalized[:14],0,*normalized[14:])
        else:
            data=normalized[:14]+[normalized[20]]+normalized[14:20]+normalized[21:]
            if graph:
                bounds=[(0,1)]*4+[(0,1),(0,4),(20,20000),(-24,24),(.25,12),(0,3)]*24
                data += [(x-lo)/(hi-lo) for x,(lo,hi) in zip(graph,bounds)]
            if power:
                assert graph
                data += [x/10 for x in power[:3]]
                data += [(x+50)/100 for x in power[3:8]]
            if post:
                assert len(power)==14 and len(post)==37
                data += [power[8],post[0]]
                data += [(x-lo)/(hi-lo) for x,(lo,hi) in zip(post[1:],bounds[4:40])]
                data += [power[9]/10,(power[10]-1000)/7000,(power[11]-50)/150]
                data += [(power[12]-22)/98,(power[13]-180)/640]
                assert len(data)==235
            core=struct.pack(f'<i{len(data)}d',10 if post else 7 if power and len(power)>3 else 6 if power else 5 if graph else 4,*data)
        if ir:
            core += struct.pack('<5i',48000,2,len(IR),0,len(NAME)) + NAME.encode('utf-16le') + IR.tobytes()
        else:
            core += bytes(20)
        state = struct.pack('<II',len(core),1) + core + bytes(8)
        header = (
            struct.pack('<3I2QI2Q3I',120901810,0xfeed5eee,2,1,2,2,1,2,len(state),1,65535))
        return ('<VST "VST3: DundasAmp (DundasDSP)" DundasAmp.vst3 0 "" '
                '120901810{E13C779B8EE34413BC11E6DAA92655B7} ""\n        '
                + encode(header)+'\n        '+encode(state)+'\n        AAAAAAAA\n      >')
    if power:v=v+power
    fx = '<JS "DundasDSP/DundasAmp.jsfx" ""\n        '+' '.join(map(str,v))+' -'*(64-len(v))+'\n      >'
    if ir:
        state = struct.pack('<4fI',48000,2,len(IR),0,len(NAME))+NAME.encode()+b'\0'+IR.tobytes()
    else:
        state = struct.pack('<4fI',0,0,0,0,0)  # REAPER writes no terminator for an empty name
    if not legacy:
        if post:state += struct.pack('<186f',6,*graph,*post)
        elif graph:state += struct.pack('<149f',4,*graph)
        else:state += struct.pack('<f',3)
    if state:
        fx += '\n      <JS_SER\n        '+encode(state)+'\n      >'
    return fx

def render(root, reaper, sr, graphs=False, bias=False, presets=False):
    x = np.zeros((sr*2,2),dtype='<f4')
    x[100,0] = .5
    t = np.arange(sr//2)/sr
    x[sr//4:sr*3//4,0] = .20*np.sin(2*np.pi*440*t)
    x[sr//4:sr*3//4,1] = .15*np.sin(2*np.pi*7100*t)
    x[sr*3//4:sr*5//4] = np.random.default_rng(178).normal(0,.07,(len(t),2))
    x[sr*5//4:sr*3//2] = .15
    x[sr*3//2,1] = -2
    source = root/f'source{sr}.wav'
    source.write_bytes(struct.pack('<4sI4s4sIHHIIHH4sI',b'RIFF',36+x.nbytes,b'WAVE',b'fmt ',
                                   16,3,2,sr,sr*8,8,32,b'data',x.nbytes)+x.tobytes())
    off = TIGHT.copy()
    off[7] = 0
    cases = [(TIGHT,False),(CLEAN,False),(BYPASS,True),(TIGHT,True),(off,True),(FILTERS_OFF,False),
             (TIGHT[:14]+[0,0,0,0],False),(TIGHT[:14]+[10,0,0,0],True),
             (TIGHT[:15]+[-12,0,0],False),(TIGHT[:15]+[0,-12,0],False),
             (TIGHT[:15]+[0,0,-12],False),(CLEAN[:15]+[-6,3,2],True),
             (CRUNCH,True),(TIGHT+[170,0],False),(TIGHT+[0,4600],False),
             (OLD_UNITY,True),([2]+TIGHT[1:],False),(CRUNCH,False)]
    for slope in range(8):
        cases.append((CRUNCH+[0]+[int(i==slope) for i in range(8)],False))
    cases.append((CRUNCH+[0]+[1]*8,True))
    eq = CRUNCH+[0]*9
    cases += [(eq+[1,0,0,800,0,0,0],False),
              (eq+[1,-4,4,850,-1,0,5],False),
              (eq+[1,-4,4,850,-1,1.5,5],False),
              (eq+[1,-4,4,850,-1,10,5],False),
              (eq+[1,6,-6,1500,4,6,2],True)]
    configurations=graphic_cases() if graphs else [None]*len(cases)
    if graphs:
        cases=[(eq+[1,-4,4,850,-1,1.5,5],True)]*len(configurations)
    powers=[None]*len(cases)
    if graphs:
        for power in [[0,4,0],[3,4,0],[7,0,0],[7,10,0],[10,6,5],[8,6,3],[0,4,10],[10,10,10]]:
            cases.append((eq+[1,-4,4,850,-1,1.5,5],True))
            configurations.append(configurations[1] if len(cases)<32 else configurations[22])
            powers.append(power)
    if bias:
        # Same drive, same source. Compare state v6 to v7, then isolate each stage.
        original=[12,24,-16,7.5,0]
        power=[8,6,3]
        powers=[power,power+original,power+[0]*5]
        for stage in range(5):
            for sign in (-1,1):
                values=original.copy()
                values[stage]=sign*50
                powers.append(power+values)
        powers += [[0,4,0]+original,[0,4,0]+original[:4]+[50],power+[-50,50,-50,50,-50]]
        cases=[(CRUNCH,True)]*len(powers)
        configurations=[graphic_cases()[1]]*len(cases)
    if presets:
        from Presets import BANK, SLIDERS
        cases,powers=[],[]
        for name,label,values in BANK:
            sliders=CRUNCH+[0]*9+PEDAL_OFF+[0]*14
            for index,val in zip(SLIDERS,values):
                sliders[index-1]=val
            cases.append((sliders[:36],False))
            powers.append(sliders[36:])
        configurations=[graphic_cases()[1]]*len(cases)
        empty=[0]+configurations[0][4:40]
        posts=[empty]*len(cases)
        for network,r,cap in [(0,47,500),(1,47,570),(0,100,250),(0,27,470),
                              (1,22,180),(1,120,820),(0,82.5,330)]:
            cases.append(cases[0])
            powers.append(powers[0][:8]+[network]+powers[0][9:12]+[r,cap])
            posts.append(empty)
        for kind,hz,gain in [(0,630,5),(1,92,0),(2,130,-3),(3,4600,0),(4,3200,4)]:
            p=empty.copy()
            offset=1+6*kind
            p[offset:offset+6]=[1,kind,hz,gain,.75,kind%4]
            cases.append(cases[0])
            powers.append(powers[0])
            posts.append(p)
        # Isolate loop gain and both centers with audible band settings.
        tuned=cases[0][0].copy()
        tuned[14]=8
        for nfb,high,low in [(0,3600,105),(10,3600,105),(10,1000,105),
                            (10,8000,105),(10,3600,50),(10,3600,200)]:
            cases.append((tuned,False))
            powers.append([7,4,6]+powers[0][3:9]+[nfb,high,low]+powers[0][12:])
            posts.append(empty)
        # Exercise all 30 slots, with an embedded stereo IR and Master off.
        dense=graphic_cases()[-2]
        cases.append((cases[0][0],True))
        powers.append([0]+powers[0][1:])
        posts.append([0]+dense[4:40])
        # Independent bypass must recover the exact empty curve.
        cases.append(cases[0])
        powers.append(powers[0])
        posts.append([1]+p[1:])
        configurations=[configurations[0]]*len(cases)
        configurations[-2]=dense
    else:
        posts=[None]*len(cases)
    channels = 4*len(cases)
    output = root/f'check{sr}-{3 if presets else 2 if bias else int(graphs)}'
    proj = f"""<REAPER_PROJECT 0.1 "7.86/win64" 0
  SAMPLERATE {sr} 1 0
  MASTER_NCH {channels}
  RENDER_FILE "{output}"
  RENDER_PATTERN ""
  RENDER_RANGE 0 0 2 18 1000
  RENDER_STEMS 0
  RENDER_FMT 0 {channels} {sr}
  RENDER_DITHER 0
  <RENDER_CFG
    ZXZhdyAAAAAAAAAAAAA=
  >
"""
    for i,(v,ir) in enumerate(cases):
        for j in range(2):
            proj += f"""  <TRACK
    NAME "Amp test {i} {j}"
    MAINSEND 1 {4*i+2*j}
    <FXCHAIN
      SHOW 0
      BYPASS 0 0 0
      {effect(v,ir,j==0,configurations[i],powers[i],posts[i])}
      WAK 0 0
    >
    <ITEM
      POSITION 0
      LENGTH 2
      FADEIN 1 0 0 1 0 0 0
      FADEOUT 1 0 0 1 0 0 0
      <SOURCE WAVE
        FILE "{source}"
      >
    >
  >
"""
    path = output.with_suffix('.rpp')
    path.write_text(proj+'>\n',encoding='utf8')
    si = subprocess.STARTUPINFO()
    si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow = subprocess.SW_HIDE
    config = root/'reaper.ini'
    def launch(project):
        subprocess.run([reaper,'-newinst','-nosplash','-ignoreerrors','-cfgfile',config,
                        '-renderproject',project],cwd=root,check=True,timeout=180,startupinfo=si)
    # Initialize the scratch profile before opening a project with effects.
    # First startup can append the system VST3 paths to the search list.
    import re
    requested = b'vstpath64=' + str(root/'TestVST3').encode()
    warm = root/'initialize.rpp'
    if not warm.exists():
        empty = proj.split('  <TRACK',1)[0].replace(str(output),str(root/'initialize'))
        empty = empty.replace(f'NCH {channels}', 'NCH 2').replace(f'FMT 0 {channels}', 'FMT 0 2')
        warm.write_text(empty+'>\n',encoding='utf8')
        launch(warm)
        settings = config.read_bytes()
        if requested not in settings.splitlines():
            config.write_bytes(re.sub(rb'(?im)^vstpath64=[^\r\n]*',lambda _: requested,settings))
    launch(path)
    if requested not in config.read_bytes().splitlines():
        raise RuntimeError('Unable to isolate the VST3 path in the temporary REAPER profile')
    cache = root/'reaper-vstplugins64.ini'
    if not cache.exists() or b'120901810{E13C779B8EE34413BC11E6DAA92655B7' not in cache.read_bytes():
        raise RuntimeError('REAPER did not register DundasAmp in the scratch VST3 scan')
    data = output.with_suffix('.wav').read_bytes()
    pos = 12
    while pos+8<=len(data):
        tag,size = struct.unpack_from('<4sI',data,pos)
        pos += 8
        if tag == b'data': break
        pos += size+(size%2)
    if tag!=b'data' or size!=len(x)*channels*4:
        raise ValueError('Unexpected render format')
    y = np.frombuffer(data,dtype='<f4',count=size//4,offset=pos).reshape(-1,channels).astype(float)
    for i,fmt in [(0,'VST3'),(2,'JSFX')]:
        if np.array_equal(y[:,i:i+2],x):
            raise RuntimeError(f'REAPER returned dry input on the active {fmt} reference track')
    error = [np.max(np.abs(y[:,i:i+2]-y[:,i+2:i+4])) for i in range(0,channels,4)]
    if presets:
        assert np.isfinite(y).all() and max(error)<2.e-6, error
        np.testing.assert_array_equal(y[:,:4],y[:,-4:])
        for i in range(len(cases)-1):
            current=y[:,4*i:4*i+2]
            assert np.std(current)>.001
            for j in range(i):
                assert np.std(current-y[:,4*j:4*j+2])>(.001 if i<len(BANK) else .00001),(i,j)
        print(sr,"Hz preset, stack, Post EQ and power tuning max difference",max(error),flush=True)
        return
    if bias:
        if not np.isfinite(y).all() or max(error)>2.e-6:
            raise AssertionError(f"Bias parity errors {error}")
        np.testing.assert_array_equal(y[:,:4],y[:,4:8])
        np.testing.assert_array_equal(y[:,52:56],y[:,56:60])
        for i in [2,*range(3,13),15]:
            if np.std(y[:,4*i:4*i+2]-y[:,:2])<1.e-5:
                raise AssertionError(f"Inactive bias case {i}")
        print(sr,"Hz bias max difference",max(error),flush=True)
        return
    if graphs:
        if not np.isfinite(y).all() or max(error)>2.e-6:
            raise AssertionError(f"Graphic parity errors {error}")
        np.testing.assert_array_equal(y[:,:2],y[:,4:6])
        np.testing.assert_array_equal(y[:,0:2],y[:,92:94])
        np.testing.assert_array_equal(y[:,0:2],y[:,96:98])
        assert np.std(y[:,104:106]-y[:,108:110])>.0001, "Sag not active"
        for i in [*range(2,23),*range(25,32)]:
            if np.std(y[:,4*i:4*i+2]-y[:,:2])<1.e-6:
                raise AssertionError(f"Missing graphic effect {i}")
        print(sr,"Hz graphic EQ max difference",max(error),flush=True)
        return
    if not (np.isfinite(y).all() and max(error)<1e-6 and np.array_equal(y[:,8:10],x)
            and np.max(abs(y[:,16:18]-y[:,:2]))<1e-6 and np.std(y[:,:2])>.01
            and np.std(y[:,4:6]-y[:,:2])>.01 and np.std(y[:,12:14]-y[:,:2])>.01
            and np.std(y[:,20:22]-y[:,:2])>.01
            and np.std(y[:,24:26]-y[:,:2])>.001 and np.std(y[:,28:30]-y[:,12:14])>.001):
        raise AssertionError(f'{sr} render failed, peak errors {error}')
    for idx in [32,36,40]:
        if np.std(y[:,idx:idx+2]-y[:,:2])<.001:
            raise AssertionError(f'No audible change in test pair {idx}')
    for idx in [52,56,64]:
        if np.std(y[:,idx:idx+2]-y[:,:2])<.001:
            raise AssertionError(f'Inactive cut or voice in pair {idx}')
    np.testing.assert_array_equal(y[:,60:62],x)
    for offset in range(72,104,4):
        if np.std(y[:,offset:offset+2]-y[:,68:70])<1.e-5:
            raise AssertionError(f'Inactive slope at {offset}')
    np.testing.assert_array_equal(y[:,108:110],y[:,68:70])
    for offset in [112,116,120]:
        if np.std(y[:,offset:offset+2]-y[:,offset-4:offset-2])<1.e-4:
            raise AssertionError(f'Inactive pedal at {offset}')
    if sr==48000:
        ref = np.zeros_like(y[:,:2])
        for i in np.flatnonzero(np.any(IR!=0,axis=1)):
            ref[i:] += IR[i]*y[:len(y)-i,:2]
        np.testing.assert_allclose(ref,y[:,12:14],rtol=0,atol=1e-6)
    print(sr,'Hz   max difference',max(error),'   Power and legacy Unity exact')

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bundle',type=Path)
    parser.add_argument('--reaper',type=Path,default=Path(r'C:\Program Files\REAPER (x64)\reaper.exe'))
    parser.add_argument('--presets-only',action='store_true')
    args = parser.parse_args()
    from Presets import generate
    generate(check=True)
    if not (args.bundle/'Contents'/'x86_64-win'/'DundasAmp.vst3').is_file():
        parser.error('Expected the Windows x64 .vst3 bundle folder')
    with tempfile.TemporaryDirectory(prefix='DundasAmp-') as folder:
        root = Path(folder)
        dest = root/'Effects'/'DundasDSP'
        dest.mkdir(parents=True)
        shutil.copyfile(Path(__file__).with_name('DundasAmp.jsfx'),dest/'DundasAmp.jsfx')
        plugins = root/'TestVST3'
        shutil.copytree(args.bundle,plugins/'DundasAmp.vst3')
        # Use REAPER's own installation revision marker when available to
        # avoid unpacking the factory library into every new scratch profile.
        import os
        marker = Path(os.environ['APPDATA'])/'REAPER'/'reaper-install-rev.txt'
        if marker.is_file():
            shutil.copyfile(marker,root/marker.name)
        (root/'reaper.ini').write_text(f'[REAPER]\nvstpath64={plugins}\nvstfullstate=49989\nloadlastproj=19\n[audioconfig]\nmode=4\n', encoding='utf8')
        for sr in (44100,48000,96000):
            render(root,args.reaper,sr,presets=True)
            if args.presets_only:continue
            render(root,args.reaper,sr,bias=True)
            render(root,args.reaper,sr,True)
            render(root,args.reaper,sr)
