-- Original studio definitions. Values use the units in the Advanced inspector.
-- Return the same API shape from a local .lua pack to add tools and papers.
return {
  api = 1, id = "studio",
  nibs = {
    { id="medium", name="Round medium", values={tip=0.48, aspect=1, feed=0.55} },
    { id="fine", name="Round fine", values={tip=0.32, aspect=0.94, feed=0.32} },
    { id="stub", name="Stub 1.1", values={tip=1.1, aspect=0.20, angle=35, feed=0.70} },
    { id="flex", name="Flex nib", values={tip=0.30, aspect=0.65, flex=1.05, feed=0.45} }
  },
  inks = {
    { id="midnight", name="Midnight blue", color=0, values={viscosity=3.8, tension=63, concentration=40, stain=0.23} },
    { id="carbon", name="Carbon black", color=1, values={viscosity=4.2, tension=57, concentration=56, stain=0.08, activity=0.72} },
    { id="amber", name="Antique gold", color=2, values={viscosity=3.4, tension=59, concentration=51, stain=0.44} }
  },
  papers = {
    { id="vellum", name="Smooth writing", values={uptake=0.027, wick=0.035, capacity=0.065, tooth=0.35} },
    { id="laid", name="Absorbent laid", values={uptake=0.15, wick=0.075, fibre=1.55, capacity=0.095, tooth=0.78} }
  },
  pressure = function(force, tilt)
    return math.max(0, math.min(1, force * (1 + 0.06 * math.abs(tilt) / 90)))
  end
}
