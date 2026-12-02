"""Independent finite-layer transfer matrices and a held-out commercial color comparison."""
import csv
import io
import json
import math
from pathlib import Path
import subprocess
import sys

# Figure 5 of Curtis et al. The triples are K, S for red, green and blue.
coefficients = {
    "rose": ((.22, 1.47, .57), (.05, .003, .03)),
    "blue": ((.86, .86, .06), (.005, .005, .09)),
    "yellow": ((.06, .21, 1.78), (.50, .88, .009)),
}
# DANIEL SMITH watercolor coordinates. These commercial samples did not supply the K/S fit.
observed_lab = {"rose": (61, 51.22, -2.88), "blue": (51, 8.65, -58.12),
                "yellow": (92, -11.78, 88.13)}
stacks = {k: [[k]] for k in coefficients}
stacks.update({"wet-mix": [["blue", "yellow"]], "blue-over-yellow": [["yellow"], ["blue"]],
               "yellow-over-blue": [["blue"], ["yellow"]], "blue-yellow-blue": [["blue"], ["yellow"], ["blue"]]})

def reflectance(layers, backing, ch):
    r = backing
    for mixture in layers:
        k = sum(coefficients[p][0][ch] for p in mixture)
        s = sum(coefficients[p][1][ch] for p in mixture)
        b = math.sqrt(k*(k+2*s))
        # Integrate the up/down two-flux transfer matrix from backing to surface.
        a = (k+s)*math.sinh(b)/b
        off = s*math.sinh(b)/b
        c = math.cosh(b)
        r = (off+(c-a)*r)/((c+a)-off*r)
    return r

def lab_d65(rgb):
    rows = ((.4124564,.3575761,.1804375),(.2126729,.7151522,.0721750),(.0193339,.1191920,.9503041))
    xyz = [sum(a*b for a,b in zip(row,rgb))/white for row,white in zip(rows,(.95047,1,1.08883))]
    x,y,z = [v**(1/3) if v>(6/29)**3 else (29/6)**2*v/3+4/29 for v in xyz]
    return (116*y-16,500*(x-y),200*(y-z))

def delta_e_2000(first, second):
    (l1,a1,b1),(l2,a2,b2)=first,second
    chroma=(math.hypot(a1,b1)+math.hypot(a2,b2))/2
    g=.5*(1-math.sqrt(chroma**7/(chroma**7+25**7)))
    aa,ab=(1+g)*a1,(1+g)*a2
    c1,c2=math.hypot(aa,b1),math.hypot(ab,b2)
    h1,h2=math.degrees(math.atan2(b1,aa))%360,math.degrees(math.atan2(b2,ab))%360
    delta=h2-h1
    if c1*c2==0: delta=0
    elif delta>180: delta-=360
    elif delta< -180: delta+=360
    hp=(h1+h2)/2
    if c1*c2==0: hp=h1+h2
    elif abs(h1-h2)>180: hp+=180 if h1+h2<360 else -180
    cos=lambda d: math.cos(math.radians(d))
    l,c=(l1+l2)/2,(c1+c2)/2
    t=1-.17*cos(hp-30)+.24*cos(2*hp)+.32*cos(3*hp+6)-.20*cos(4*hp-63)
    dl=(l2-l1)/(1+.015*(l-50)**2/math.sqrt(20+(l-50)**2))
    dc=(c2-c1)/(1+.045*c)
    dh=2*math.sqrt(c1*c2)*math.sin(math.radians(delta/2))/(1+.015*c*t)
    rot=-2*math.sqrt(c**7/(c**7+25**7))*math.sin(math.radians(60*math.exp(-((hp-275)/25)**2)))
    return math.sqrt(dl*dl+dc*dc+dh*dh+rot*dc*dh)

assert abs(delta_e_2000((50,2.6772,-79.7751),(50,0,-82.7485))-2.0425)<.0001
raw=subprocess.check_output([sys.argv[1], sys.argv[2]],text=True)
records=list(csv.reader(io.StringIO(raw)))
error=0
commercial={}
optical_cases=0
for row in records:
    if row[0]!="optics": continue
    name,backing=row[1],int(row[2])
    sample=tuple(map(float,row[3:]))
    error=max(error,max(abs(sample[ch]-reflectance(stacks[name],backing,ch)) for ch in range(3)))
    if backing and name in observed_lab:
        predicted=lab_d65(sample)
        commercial[name]={"simulated_lab":predicted,"published_lab":observed_lab[name],
                          "delta_e_2000":delta_e_2000(predicted,observed_lab[name])}
    optical_cases+=1
assert optical_cases==14 and error<0.000002
result={"optical_cases":optical_cases,"max_reflectance_error":error,"commercial_colors":commercial,
        "physical_scenes":[row for row in records if row[0]!="optics"]}
Path(sys.argv[3]).write_text(json.dumps(result,indent=2)+"\n")
print(json.dumps(result,indent=2))
