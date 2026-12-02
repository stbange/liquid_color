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
    { id="rigger", name="Rigger", paint=true, values={brushWidth=2.1, length=17, aspect=0.32, stiffness=0.52, splay=0.28, brushCapacity=9, release=1.08} }
  },
  inks = {
    { id="midnight", name="Midnight blue", color=0, values={viscosity=3.8, tension=63, concentration=40, stain=0.23} },
    { id="carbon", name="Carbon black", color=1, values={viscosity=4.2, tension=57, concentration=56, stain=0.08, activity=0.72} },
    { id="amber", name="Antique gold", color=2, values={viscosity=3.4, tension=59, concentration=51, stain=0.44} },
    { id="gold-flake", name="Gold shimmer", extra=true, color=2, values={viscosity=3.4, tension=59, concentration=51, stain=0.44, flakes=5.5, flakeSize=23, settling=0.055, flakeTilt=24, flakeSpread=10} },
    { id="rose", name="Rose", paint=true, color=0, values={concentration=9, viscosity=2.1, granulation=0.07, liftable=0.25, absorbR=0.22, absorbG=1.47, absorbB=0.57, scatterR=0.05, scatterG=0.003, scatterB=0.03} },
    { id="ultramarine", name="Ultramarine", paint=true, color=1, values={concentration=11, viscosity=2.3, granulation=0.91, liftable=0.75, absorbR=0.86, absorbG=0.86, absorbB=0.06, scatterR=0.005, scatterG=0.005, scatterB=0.09} },
    { id="hansa", name="Hansa yellow", paint=true, color=2, values={concentration=8, viscosity=1.9, granulation=0.08, liftable=0.60, absorbR=0.06, absorbG=0.21, absorbB=1.78, scatterR=0.50, scatterG=0.88, scatterB=0.009} }
  },
  papers = {
    { id="vellum", name="Smooth writing", values={uptake=0.027, wick=0.035, capacity=0.065, tooth=0.35} },
    { id="laid", name="Absorbent laid", values={uptake=0.15, wick=0.075, fibre=1.55, capacity=0.095, tooth=0.78} },
    { id="cold-cotton", name="Cold press", paint=true, tile={185,202,144,43,100,135,99,86,173,207,122,137,161,146,29,72,134,118,87,174,225,142,82,101,143,31,72,147,190,115,149,193,147,67,95,144,77,82,151,234,118,145,177,153,42,58,146,148,85,155,236,143,102,110,151,60,60,143,167,119,139,215,152,71}, values={uptake=0.14, wick=0.16, fibre=1.17, capacity=0.14, tooth=0.92} },
    { id="hot-cotton", name="Hot press", paint=true, tile={149,155,134,97,118,131,118,113,144,156,126,131,140,134,92,108,130,124,113,145,163,133,111,118,133,93,108,135,150,123,136,151,135,106,116,134,110,111,136,166,124,134,146,137,97,103,134,135,113,138,167,133,119,122,136,104,104,133,142,125,132,159,137,107}, values={uptake=0.078, wick=0.115, fibre=1.06, capacity=0.105, tooth=0.24} }
  },
  pressure = function(force, tilt)
    return math.max(0, math.min(1, force * (1 + 0.06 * math.abs(tilt) / 90)))
  end
}
