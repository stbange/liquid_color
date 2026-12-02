# Looking at a fountain-pen drop from the side

The proposed study starts with a pen held in place over strongly sized writing paper. The artist watches a bead stand above the sheet, touches another bead to it, and follows the joined drop as it sinks or dries. The same pen on a more absorbent paper makes a useful second trial. The first release of this study measures how much taller the drop gets as more ink arrives, before its edge moves.

## The experiment

1. **Grow a bead.** Hold a loaded nib still. Record the volume delivered by the feed, the volume above the sheet, footprint width, apex height and time. Settle the free surface between increments. Compare a bead at the end of a stroke with an isolated bead made by the same nib.
2. **Look across the page.** Pause, pick the drop, and orbit down to a grazing view. Draw a section through its highest point with equal horizontal and vertical millimetres and a paper baseline. A ruler and optional enlarged vertical scale help with small features. Label the enlargement whenever it is on. Keep camera orientation independent of lamp direction and board slope.
3. **Move the lamp.** Sweep a broad reflection across the curved air–ink interface. Thickness controls the optical path through the dye. The silhouette, water volume, pore water and clock must remain the same. A dark line often looks flat overhead, even when its side profile is high. A colourless reference liquid makes a useful optical control.
4. **Let the contact line move.** Add a second bead nearby. Watch the bridge form and the shared footprint relax. Tilt the board separately and locate the first downhill movement. Return the board to level and compare footprints. On paper with strong fibre alignment the wet stain below the bead may extend farther in one direction.
5. **Leave the bead to dry.** Track height, contact width, water entering pores and water evaporated. Observe whether the edge stays pinned as the drop flattens. Compare the dry stain or deposited pigment with the largest wet footprint. Humidity changes evaporation and paper sizing changes uptake. Keep both adjustable in Advanced.

## Smallest useful physical model

Start with a level sheet and an isolated drop small enough that surface tension controls the profile. A spherical cap gives a check that has an independent solution. With contact radius *a*, height *h* and liquid volume *V*, use **V = πh(3a² + h²)/6** and **θ = 2 atan(h/a)**. Millimetres give V in µL. At a 1.00 mm contact radius and 1.00 µL the apex is about 0.57 mm above the sheet. Use this example to test scale, geometry and mass accounting.

Give each ink–surface pairing advancing and receding contact angles. Keep the existing contact radius while the calculated angle lies between those limits. Let the footprint advance or recede once the corresponding limit is reached. The two thresholds preserve the drop's history. Add local surface variation and direction-dependent uptake once an observation constrains them. The 25° and 75° thresholds in the accompanying concept demonstration illustrate the behavior and carry no claim of calibration for writing paper. [Measured advancing and receding behaviour](https://pubs.acs.org/doi/full/10.1021/acs.langmuir.6b01935)

Use the existing C liquid ledger. A nib transfers finite ink; neighbours exchange liquid conservatively; the paper and air remove water by their respective routes. Render and sample the same free surface. A cell-average thickness alone cannot resolve a small bead. Refine occupied regions or reconstruct volume-conserving local caps where the nib and contact line are smaller than a cell. Check the lateral and vertical scales against the deformable shape before selecting a renderer.

For joined beads, trails and inclined surfaces, add capillary pressure from curvature, viscous resistance and gravity. The Bond number **ρgL²/γ** gives a scale check for the spherical approximation. Compare larger drops or appreciable slopes to a gravity-aware Young–Laplace reference and measure where the cap approximation breaks down. A single-valued height field supports shallow sheets and ordinary ridges. Revisit explicit surface geometry if stable contact angles above 90° or unsupported filaments appear in the chosen specimen. Reserve the cost of detailed resolution for wet regions and profile on the phone. [Sessile droplet on an incline](https://www.nature.com/articles/s41598-019-55040-x)

## Evidence and acceptance

| Observation | Test and evidence |
| --- | --- |
| A bead grows vertically at a fixed footprint | Add and remove known volumes on a smooth reference. Within the hysteresis interval check constant radius, the analytical cap height and volume from numerical integration. After crossing each limit check the direction of contact-line travel. |
| Paper takes up the ink | Compare two documented sizing levels with identical ink, nib, volume and atmosphere. Use published side-view measurements to separate footprint growth from liquid entering the sheet. Record each source's liquid, paper, scale and times. Water, inkjet and rice-paper measurements support different mechanisms and have separate specimen records. [Microscopic side profiles on printing media](https://library.imaging.org/print4fab/articles/22/1/art00077_2) · [Measured fountain-pen blots](https://softmath.seas.harvard.edu/wp-content/uploads/2019/10/2011-23.pdf) |
| The joined bead and tilted bead behave physically | Check volume before and after two drops meet. Record bridge growth, downhill displacement, the critical tilt for motion and the final footprint. Fit only to measurements with compatible liquid–surface pairs. |
| Looking at the material leaves it intact | Orbit and relight a paused bead. Assert identical material state and matched projected silhouette at true scale. Undo a second dose, save midway through drying and exchange the file between native and web. |
| The feature stays approachable | A single **Inspect drop** action opens the view on desktop and touch. Put contact angles, paper uptake and diagnostic overlays in Advanced. Browser and native game tests create a drop through the same nib gesture the artist uses. |

A reference video without a ruler can help choose the wetting sequence and viewing angle. Absolute height, volume and drying time need scale and timing or an independent published specimen. The planned oil work can reuse the inspection view to measure brush ridges and slump, and acrylic can use it to inspect a drying skin above a wetter interior. [Studio milestones](implementation-plan.md)
