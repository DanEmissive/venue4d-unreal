# Pico: post-process recommendation for brand-accurate colour

Proposal for review, 2026-09-29. Measured on one machine only: the AMD laptop, UE 5.8.1, editor scene captures. It has not been checked in the game viewport or in Render Core's output.

## The problem

The Pico materials put the exact brand colour into the surface. Measured, the raw albedo equals the brand hex to within 0.2%, and only white and black move, into the physical range.

The post-process step after rendering is what bends it on screen. With this project's defaults, the lit face of each brand colour shifted hue as follows:

| Colour | Default post | Hue-neutral post |
|---|---|---|
| Gold `#FFB81C` | 15.7° (toward lemon) | 0.6° |
| Sun gold `#FFC20E` | 13.2° | 0.4° |
| Orange `#FB4F14` | 11.2° | 1.5° |
| Old gold `#D3BC8D` | 7.2° | 0.9° |
| Powder blue `#0080C6` | 17.3° | – |
| Navy `#002244` | 21.1° (more saturated) | – |

The "–" colours were too dark to read reliably in the neutral pass (see Limits).

The rendered lightness changes with the lighting, as it should. Hue is what makes a team colour read as off-brand.

## Current project defaults (`Config/DefaultEngine.ini`)

| Setting | Value | Effect on colour |
|---|---|---|
| `r.DefaultFeature.AutoExposure` | False, bias 1.0 | fixed exposure (good) |
| `r.DefaultFeature.LocalExposure.HighlightContrastScale` / `ShadowContrastScale` | 0.8 / 0.8 | changes contrast locally around every pixel; shifts colours |
| Tonemapper | default filmic curve (`r.Tonemapper.Quality=3`) | S-curve with blue correction and gamut expansion; the main hue shift |
| Bloom, AO, motion blur, lens flares | off | none |
| GI / reflections | None; several packs enable Lumen per level | a lighting question, not a colour one |

## Recommendation

### A. One show-level "brand" post-process volume (preferred)

Put a single post-process volume in `LV_Venue4D_Runtime`, set to **Infinite Extent (Unbound)**, with a priority above any pack's volume:

| Details panel | Setting | Value | Why |
|---|---|---|---|
| Lens ▸ Exposure | Metering Mode | Manual | the same exposure every frame |
| | Apply Physical Camera Exposure | Off | so Exposure Compensation alone sets exposure |
| | Exposure Compensation | calibrated (below) | white reads just under full |
| Color Grading ▸ Misc | Blue Correction | 0 | stops shifting saturated blues |
| | Expand Gamut | 0 | stops over-saturating brand colours |
| Film | Tone Curve Amount | 0 | removes the filmic hue and saturation shift |
| Color Grading ▸ Global/Shadows/Midtones/Highlights | Saturation, Contrast, Gamma, Gain, Offset | neutral (1, 1, 1, 1, 0) | no grade on brand colours |
| Color Grading ▸ Temperature | White Balance / Tint | 6500 K / 0 | neutral white |
| Local Exposure | Highlight Contrast, Shadow Contrast, Detail Strength | 1.0, 1.0, 1.0 | turns local exposure off |
| Bloom / Lens Flares / Vignette / Film Grain / Chromatic Aberration | Intensity | 0 | nothing layered over the colours |

**The trade-off:** with Tone Curve Amount at 0 there is no soft highlight roll-off. Anything lit above full value clips to white, and clipping shifts hue by itself (this happened in the tests until the light was lowered). So show lighting has to keep brand faces below clipping. The calibration below does that.

### B. Compromise, if 3D scenes need the filmic highlight roll-off

Tone Curve Amount at about 0.3–0.5, while keeping Blue Correction 0, Expand Gamut 0 and Local Exposure 1.0. **Not tested.** Expect the hue shift to shrink roughly in proportion; measure it before adopting.

### C. Not recommended

Pre-distorting each team colour in the materials to cancel the filmic shift. It only works at one light level and breaks as soon as the lighting changes.

## Related settings to decide

- **Project default local exposure.** Setting `r.DefaultFeature.LocalExposure.HighlightContrastScale` and `ShadowContrastScale` to 1.0 (Project Settings ▸ Rendering ▸ Default Settings) means packs without the show volume stop bending colours. This changes the look of every existing pack, so test the packs first.
- **Pack post-process volumes.** Several packs override GI and reflections per level (Arena, Awareness, MacroHoops, SpiritNight, Uniblock, ModsLI prompt_reveal). Check they don't also override tonemapping or colour, and make sure the show volume's priority wins.
- **Render Core.** Unreal hands Render Core the game viewport's frame *after* post-process, as 8-bit BGRA (see TECHNICAL.md, "Unreal output to Render Core"). Whatever this post does is baked into what Core composites. Calibrate on Unreal's output, and confirm Core doesn't re-grade Unreal sources.
- **Emissive.** With Tone Curve Amount 0 and exposure at 1, an emissive intensity of 1 reproduces the colour exactly. That makes the opt-in emissive on `M_Pico_LED` and `M_Pico_Graphic` brand-exact too.

## Calibration

1. Put Pico logo tiles in the show scene with the show lighting: `MI_Pico_Logo_White`, plus the team's colours.
2. With Manual exposure, adjust Exposure Compensation until the White tile's lit face reads about `#E6E6E6`, not 255.
3. Compare each lit face with its brand hex. Hue should be within about 2°; lightness will vary with the lighting, as intended.

The measurement scripts are in `_evidence-archive/2026-09-29/team-logo-proof/` (`proof_logo.py`, report JSON).

## Limits of these numbers

- They come from scene captures, not the game viewport or Render Core's output. Exposure compensation had no effect in the captures, so the neutral pass lowered the lights instead. Check the settings in the real viewport.
- Dark colours (navy, midnight green, near-black) were too dark to read reliably in the neutral pass.
- Lumen-lit pack scenes were not tested.
