"""Offline small-signal estimates for the four amp presets. See CIRCUITS.md.
Impedances in ohms, capacitance in farads. This script is not part of the audio path.
"""
import numpy as np

F = np.geomspace(70, 6500, 96)
S = 2j*np.pi*F
def db(h):
    return 20*np.log10(np.abs(h))

def par(*z):
    return 1/sum(1/x for x in z)

def bypass(ra, rk, ck=1e-6):
    # Relative to fully bypassed. Nominal 12AX7 constants, ignoring grid current.
    return (62500+ra)/(62500+ra+101*rk/(1+S*rk*ck))

def divider(series, load, coupling, rp=49000):
    return load/(rp+1/(S*coupling)+series+load)

def pot_feed(series, coupling, position, bright, leak, stopper, grid):
    # Wiper fraction is electrical travel. Solve the loaded pot with the grid branch.
    zgrid=1/(S*grid)
    lower=par(1e6*position,stopper+zgrid)
    upper=1/(1/(1e6*(1-position))+S*bright)
    top=par(leak,upper+lower)
    return divider(series,top,coupling)*lower/(upper+lower)*zgrid/(stopper+zgrid)

def stages(pv, variant):
    # A and B cathode bypass shelves are referred back to the stage inputs.
    rk=1820 if pv else 1800
    a=bypass(220e3,rk)
    b=bypass(100e3,rk)
    if not pv:
        # RP-1F overdrive path. R110/C9 with R322/C10 and R321.
        z=par(680e3,2.2e6,1/(S*(2e-9+82e-12)))
        b*=pot_feed(z,20e-9,.29 if variant else .46,1e-9,2.2e6,470e3,20e-12+90e-12)
        a/=1+S*34e3*120e-12
    else:
        a/=1+S*68e3*120e-12
        # Lead R29/C17, VR2 with C19. Rhythm crunch approximates the
        # R19/C51 branch with the additional channel attenuation bypassed.
        if variant:
            b*=pot_feed(par(470e3,1/(S*2.2e-9)),22e-9,.42,1e-9,1e6,0,90e-12)
        else:
            b*=pot_feed(par(470e3,1/(S*270e-12)),22e-9,.62,0,1e6,0,90e-12)
    cc=22e-9 if pv else 20e-9
    c=divider(470e3,par(1e6,1/(S*15e-12)),cc,39e3)
    # Cold stage plate, coupling cap, grid leak and 220k grid stopper.
    # C6 shunts Mesa's plate. Peavey's 1nF shunts the 330k load.
    zgrid=1/(S*120e-12)
    load=par(330e3,220e3+zgrid)
    plate=par(100e3,62500+101*39000)
    if pv: load=par(load,1/(S*1e-9))
    else: plate=par(plate,1/(S*1e-9))
    d=par(plate,load+1/(S*cc))*load/(load+1/(S*cc))*zgrid/(220e3+zgrid)
    d*=bypass(220e3,rk)
    return a,b,c,d

def cuts(h):
    # Least-squares magnitude fit with an independent constant gain, one
    # 6 dB/octave cut of each kind. Include the actual off positions.
    hp=np.arange(0,451,5)
    lp=np.r_[np.arange(1000,18001,100),0]
    a=-10*np.log10(1+(hp[:,None]/F)**2)
    b=-10*np.log10(1+(F/np.where(lp[:,None],lp[:,None],1e20))**2)
    diff=db(h)-a[:,None,:]-b
    loss=np.std(diff,axis=-1)
    i,j=np.unravel_index(loss.argmin(),loss.shape)
    return int(hp[i]),int(lp[j]),round(float(loss[i,j]),2)

def stack(pv,orange,bass,mid,treble):
    # Reduced passive tone stack, driven from a low impedance. Node numbers:
    # 0 slope, 1 treble top, 2 output, 3 bass tap, 4 mid top, 5 mid tap.
    mat=np.zeros((len(F),6,6),complex)
    rhs=np.zeros((len(F),6),complex)
    def link(a,b,y):
        mat[:,a,a]+=y
        if b==-1:rhs[:,a]+=y
        elif b>=0:
            mat[:,b,b]+=y
            mat[:,a,b]-=y
            mat[:,b,a]-=y
    link(0,-1,1/47000)
    link(1,-1,S*(570 if pv else 500 if orange else 680)*1e-12)
    link(1,2,1/(250e3*(1-treble)))
    link(2,3,1/(250e3*treble))
    link(2,-2,1/1e6)
    link(0,3,S*(22e-9 if pv else 20e-9))
    link(0,5,S*(22e-9 if pv else 20e-9))
    link(3,4,1/(1e6*bass))
    if pv:link(4,-2,1/47000)
    rmid=50e3 if pv else 25e3
    link(4,5,1/(rmid*(1-mid)))
    link(5,-2,1/(rmid*mid))
    return np.linalg.solve(mat,rhs[:,:,None])[:,2,0]

# Electrical fractions, not front-panel numbers.
REFS=[("Red",False,False,(.22,.39,.63)),("Orange",False,True,(.18,.66,.47)),
      ("Rhythm",True,False,(.18,.65,.52)),("Lead",True,True,(.16,.53,.58))]

def verify():
    from Presets import BANK, SLIDERS
    # Only the Mesa and Peavey settings are fitted by stages() below.
    # Check the other four against their documented voicing targets.
    targets = {
        "Powerball": (1,68,390,0,4300,95),
        "VH4 Ch 3": (1,39,560,0,4000,90),
        "JCM800 2203": (2,33,470,0,3300,105),
        "Twin Normal": (0,100,250,0,3600,105),
    }
    for name,label,values in BANK[8:]:
        params=dict(zip(SLIDERS,values))
        actual=tuple(params[i] for i in (1,49,50,45,47,48))
        assert actual==targets.pop(label),(name,actual)
        print(label,"voice, stack and power centers",actual)
    assert not targets
    for (name,pv,variant,positions),(_,_,values) in zip(REFS,BANK[4:8]):
        params=dict(zip(SLIDERS,values))
        links=[cuts(h) for h in stages(pv,variant)]
        b,m,t=positions
        tone=tuple(round(x,2) for x in (50*b/(1+4*b),10*m,10*t))
        assert (params[45],params[49],params[50])==(int(pv),47,570 if pv else 500 if variant else 680)
        actual=params[4]/(50-4*params[4]),params[5]/10,params[6]/10
        error=np.max(abs(db(stack(pv,variant,*positions))-db(stack(pv,variant,*actual))))
        assert error<.01
        # The 20/22 nF capacitor and 39k + 470k + 1M path need a DC block
        # even below the fit band. Round to the nearest 5 Hz on the panel.
        fc=1/(2*np.pi*(22e-9 if pv else 20e-9)*1.509e6)
        links[2]=(round(fc/5)*5,links[2][1],links[2][2])
        for (lo,hi,_),idx in zip(links,(19,9,11,13)):
            assert (lo,hi)==(params[idx],params[idx+1]),(name,idx,lo,hi)
        assert tone==(params[4],params[5],params[6]),(name,tone)
        assert all(params[i]==0 for i in range(22,30))
        print(name,"cuts (low, high, fit error)",links,"tone",tone,"peak rounding error",round(error,5))

if __name__=="__main__":
    verify()
