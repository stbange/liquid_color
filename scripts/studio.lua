-- Original studio definitions. Values use the units in the Advanced inspector.
-- Return the same API shape from a local .lua pack to add tools and papers.
return {
  api = 1, id = "studio",
  nibs = {
    { id="medium", name="Round medium", values={tip=0.48, aspect=1, feed=0.55} },
    { id="fine", name="Round fine", values={tip=0.32, aspect=0.94, feed=0.32} },
    { id="stub", name="Stub 1.1", values={tip=1.1, aspect=0.20, angle=35, feed=0.70} },
    { id="flex", name="Flex nib", values={tip=0.30, aspect=0.65, flex=1.05, feed=0.45} },
    { id="extra-fine", name="Extra fine", extra=true, values={tip=0.22, aspect=0.95, feed=0.25} },
    { id="broad", name="Broad", extra=true, values={tip=0.77, aspect=0.94, feed=0.72} },
    { id="round-brush", name="Round brush", paint=true, values={brushWidth=4, length=18, aspect=0.78, stiffness=0.42, splay=0.70, brushCapacity=36, release=0.83} },
    { id="flat-brush", name="Flat brush", paint=true, values={brushWidth=6, length=9.5, aspect=0.23, stiffness=0.65, splay=0.34, brushCapacity=28, release=0.75} },
    { id="mop", name="Mop", paint=true, values={brushWidth=5.4, length=19, aspect=0.93, stiffness=0.22, splay=0.92, brushCapacity=72, release=0.54} },
    { id="rigger", name="Rigger", paint=true, values={brushWidth=2.1, length=17, aspect=0.32, stiffness=0.52, splay=0.28, brushCapacity=9, release=1.08} },
    { id="filbert", name="Filbert", medium="acrylic", values={brushWidth=6, length=14, aspect=0.46, stiffness=0.85, splay=0.38, brushCapacity=55, release=0.98} },
    { id="acrylic-flat", name="Flat brush", medium="acrylic", values={brushWidth=6, length=9.5, aspect=0.24, stiffness=0.78, splay=0.26, brushCapacity=48, release=0.92} },
    { id="hog-bristle", name="Hog bristle", medium="oil", values={brushWidth=7, length=17, aspect=0.30, stiffness=1.2, splay=.32, brushCapacity=95, release=.85, bristleDrag=.62, bristlePitch=.75} },
    { id="oil-filbert", name="Oil filbert", medium="oil", values={brushWidth=6, length=14, aspect=.48, stiffness=.82, splay=.42, brushCapacity=70, release=.72, bristleDrag=.38, bristlePitch=.58} }
  },
  inks = {
    { id="midnight", name="Midnight blue", color=0, values={viscosity=3.8, tension=63, concentration=40, stain=0.23} },
    { id="carbon", name="Carbon black", color=1, values={viscosity=4.2, tension=57, concentration=56, stain=0.08, activity=0.72} },
    { id="amber", name="Antique gold", color=2, values={viscosity=3.4, tension=59, concentration=51, stain=0.44} },
    { id="gold-flake", name="Gold shimmer", extra=true, color=2, values={viscosity=3.4, tension=59, concentration=51, stain=0.44, flakes=5.5, flakeSize=23, settling=0.055, flakeTilt=24, flakeSpread=10} },
    { id="rose", name="Rose", paint=true, color=0, values={concentration=9, viscosity=2.1, granulation=0.07, liftable=0.25, absorbR=0.22, absorbG=1.47, absorbB=0.57, scatterR=0.05, scatterG=0.003, scatterB=0.03} },
    { id="ultramarine", name="Ultramarine", paint=true, color=1, values={concentration=11, viscosity=2.3, granulation=0.91, liftable=0.75, absorbR=0.86, absorbG=0.86, absorbB=0.06, scatterR=0.005, scatterG=0.005, scatterB=0.09} },
    { id="hansa", name="Hansa yellow", paint=true, color=2, values={concentration=8, viscosity=1.9, granulation=0.08, liftable=0.60, absorbR=0.06, absorbG=0.21, absorbB=1.78, scatterR=0.50, scatterG=0.88, scatterB=0.009} },
    { id="oxide-red", name="Oxide red", medium="acrylic", color=0, values={solids=0.50, binder=0.76, paintViscosity=20, dryScale=0.32, filmTemperature=10, formationTime=11, finish=0.34, absorbR=0.12, absorbG=1.45, absorbB=1.80, scatterR=0.55, scatterG=0.19, scatterB=0.14} },
    { id="acrylic-blue", name="Blue", medium="acrylic", color=1, values={solids=0.50, binder=0.76, paintViscosity=20, dryScale=0.32, filmTemperature=10, formationTime=11, finish=0.34, absorbR=1.60, absorbG=0.84, absorbB=0.11, scatterR=0.10, scatterG=0.21, scatterB=0.46} },
    { id="ochre", name="Ochre", medium="acrylic", color=2, values={solids=0.50, binder=0.76, paintViscosity=20, dryScale=0.32, filmTemperature=10, formationTime=11, finish=0.34, absorbR=0.07, absorbG=0.32, absorbB=1.75, scatterR=0.58, scatterG=0.41, scatterB=0.12} },
    { id="oil-ultramarine", name="Ultramarine", medium="oil", color=0, values={oilBinder=.68, oilYield=10, oilDays=22, oxygenGain=.108, absorbR=1.35, absorbG=1.05, absorbB=.07, scatterR=.08, scatterG=.09, scatterB=.53} },
    { id="oil-earth", name="Red earth", medium="oil", color=1, values={oilBinder=.63, oilYield=48, oilDays=8, absorbR=.14, absorbG=1.2, absorbB=1.55, scatterR=.52, scatterG=.14, scatterB=.09} },
    { id="oil-white", name="Titanium white", medium="oil", color=2, values={oilBinder=.60, oilYield=70, oilDays=14, absorbR=.007, absorbG=.008, absorbB=.01, scatterR=1.77, scatterG=1.8, scatterB=1.84} }
  },
  papers = {
    { id="vellum", name="Smooth writing", values={uptake=0.027, wick=0.035, capacity=0.065, tooth=0.35} },
    { id="laid", name="Absorbent laid", values={uptake=0.15, wick=0.075, fibre=1.55, capacity=0.095, tooth=0.78} },
    { id="cold-cotton", name="Cold press", paint=true, tile={185,202,144,43,100,135,99,86,173,207,122,137,161,146,29,72,134,118,87,174,225,142,82,101,143,31,72,147,190,115,149,193,147,67,95,144,77,82,151,234,118,145,177,153,42,58,146,148,85,155,236,143,102,110,151,60,60,143,167,119,139,215,152,71}, values={uptake=0.14, wick=0.16, fibre=1.17, capacity=0.14, tooth=0.92} },
    { id="hot-cotton", name="Hot press", paint=true, tile={149,155,134,97,118,131,118,113,144,156,126,131,140,134,92,108,130,124,113,145,163,133,111,118,133,93,108,135,150,123,136,151,135,106,116,134,110,111,136,166,124,134,146,137,97,103,134,135,113,138,167,133,119,122,136,104,104,133,142,125,132,159,137,107}, values={uptake=0.078, wick=0.115, fibre=1.06, capacity=0.105, tooth=0.24} },
    { id="gesso-board", name="Gesso board", medium="acrylic", tile={126,132,142,135,125,120,128,134,124,134,139,133,126,122,128,131,125,131,135,129,124,125,130,135,125,127,132,130,125,128,133,136,127,126,131,133,128,128,133,137,129,125,128,133,129,126,131,139,132,126,127,134,130,126,129,139,131,127,130,136,130,125,128,137}, values={uptake=0.012, wick=0.008, capacity=0.012, fibre=1.04, tooth=0.19, backing=0.0002, groundR=0.979, groundG=0.977, groundB=0.969} },
    { id="primed-canvas", name="Primed canvas", medium="oil", tile={210,158,78,157,211,157,78,156,163,171,140,165,161,170,139,166,81,143,214,143,80,143,213,142,163,173,140,166,163,172,140,166,209,156,79,156,210,157,78,156,162,171,140,165,161,170,139,166,81,143,214,143,81,144,214,142,162,173,140,166,163,172,140,166}, values={weaveHeight=.12,tooth=.55,uptake=.008,wick=.004,groundR=.966,groundG=.955,groundB=.923} },
    { id="sized-writing", name="Hard-sized paper", extra=true, values={advancingAngle=75,recedingAngle=25,uptake=.011,wick=.022,capacity=.035,tooth=.20} }
  },
  pressure = function(force, tilt)
    return math.max(0, math.min(1, force * (1 + 0.06 * math.abs(tilt) / 90)))
  end
}
