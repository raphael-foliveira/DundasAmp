"""Offline Windows REAPER regression test for DundasAmp 0.2.0. Requires numpy.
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
UNITY = [2] + TIGHT[1:]
FILTERS_OFF = TIGHT[:8] + [0]*6 + [5,0,0,0]
RANGES = [(0,2),(-24,24)] + [(0,10)]*4 + [(-36,6),(0,1)] + [(0,450),(0,18000)]*3 + [(0,10)] + [(-24,12)]*3
IR = np.zeros((2050,2), dtype='<f4')
IR[0], IR[27], IR[511], IR[512], IR[1023], IR[2049] = (
    [.7,.55], [0,-.08], [-.12,.21], [.28,0], [0,.125], [.132,-.053])
NAME = 'fixture.wav'

def encode(b):
    return '\n        '.join(textwrap.wrap(base64.b64encode(b).decode(),128))

def effect(v, ir, vst):
    # Serialization follows the private .rpp fixtures exported by REAPER 7.86.
    if vst:
        normalized = [(a-lo)/(hi-lo) for a,(lo,hi) in zip(v,RANGES)]
        core = struct.pack('<i19d', 3, *normalized[:14], 0, *normalized[14:])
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
    fx = '<JS "DundasDSP/DundasAmp.jsfx" ""\n        '+' '.join(map(str,v))+' -'*46+'\n      >'
    if ir:
        state = struct.pack('<4fI',48000,2,len(IR),0,len(NAME))+NAME.encode()+b'\0'+IR.tobytes()
        fx += '\n      <JS_SER\n        '+encode(state)+'\n      >'
    return fx

def render(root, reaper, sr):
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
    cases = [(TIGHT,False),(CLEAN,False),(UNITY,False),(TIGHT,True),(off,True),(FILTERS_OFF,False),
             (TIGHT[:14]+[0,0,0,0],False),(TIGHT[:14]+[10,0,0,0],True),
             (TIGHT[:15]+[-12,0,0],False),(TIGHT[:15]+[0,-12,0],False),
             (TIGHT[:15]+[0,0,-12],False),(CLEAN[:15]+[-6,3,2],True)]
    channels = 4*len(cases)
    output = root/f'check{sr}'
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
      {effect(v,ir,j==0)}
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
    def launch():
        subprocess.run([reaper,'-newinst','-nosplash','-ignoreerrors','-cfgfile',config,
                        '-renderproject',path],cwd=root,check=True,timeout=180,startupinfo=si)
    launch()
    # Some builds append the system VST3 paths on first startup. A user may
    # already have another DundasAmp version there. Re-render from this bundle
    # alone if REAPER changed the scratch profile's search path.
    import re
    settings = config.read_bytes()
    requested = b'vstpath64=' + str(root/'TestVST3').encode()
    if requested not in settings.splitlines():
        config.write_bytes(re.sub(rb'(?im)^vstpath64=[^\r\n]*',lambda _: requested,settings))
        launch()
        if requested not in config.read_bytes().splitlines():
            raise RuntimeError('Unable to isolate the VST3 path in the temporary REAPER profile')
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
    error = [np.max(np.abs(y[:,i:i+2]-y[:,i+2:i+4])) for i in range(0,channels,4)]
    if not (np.isfinite(y).all() and max(error)<1e-6 and np.array_equal(y[:,8:10],x)
            and np.max(abs(y[:,16:18]-y[:,:2]))<1e-6 and np.std(y[:,:2])>.01
            and np.std(y[:,4:6]-y[:,:2])>.01 and np.std(y[:,12:14]-y[:,:2])>.01
            and np.std(y[:,20:22]-y[:,:2])>.01
            and np.std(y[:,24:26]-y[:,:2])>.001 and np.std(y[:,28:30]-y[:,12:14])>.001):
        raise AssertionError(f'{sr} render failed, peak errors {error}')
    for idx in [32,36,40]:
        if np.std(y[:,idx:idx+2]-y[:,:2])<.001:
            raise AssertionError(f'No audible change in test pair {idx}')
    if sr==48000:
        ref = np.zeros_like(y[:,:2])
        for i in np.flatnonzero(np.any(IR!=0,axis=1)):
            ref[i:] += IR[i]*y[:len(y)-i,:2]
        np.testing.assert_allclose(ref,y[:,12:14],rtol=0,atol=1e-6)
    print(sr,'Hz   max difference',max(error),'   Unity exact')

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bundle',type=Path)
    parser.add_argument('--reaper',type=Path,default=Path(r'C:\Program Files\REAPER (x64)\reaper.exe'))
    args = parser.parse_args()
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
            render(root,args.reaper,sr)
