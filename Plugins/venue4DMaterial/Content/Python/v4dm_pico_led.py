"""Pico set — LED screen master (M_Pico_LED) + reference instance (MI_Pico_LED_Blue).

A lit PBR "soft matte LED screen" (a blue broadcast LED wall). The colour
chain runs left to right in the graph:

    01 Gradient   top/bottom colour over UV V, or over world Z (continuous across panels)
    02 Overlay    optional graphic (alpha = coverage), own UVs + pan         [Use Overlay]
    03 Detail     optional tileable noise (default: soft blotches, like LED module
                  variation), divided by its own average so it doesn't shift the
                  overall brightness; the texture needs mips                 [Use Detail]
    04 LED Ribs   procedural vertical lines + matching normal; widens/fades with
                  the pixel footprint so distant screens don't shimmer
    05 Angle      subtle off-axis darkening (Fresnel)
    06 Surface    Roughness / Specular
    07 Emissive   OFF by default. The switch compiles the emissive pin out, so
                  the screen adds no Lumen bounce or bloom until you opt in  [Use Emissive]
    08 Mask       optional two-colour screen: a mask image picks Color A (black, 0)
                  or Color B (white, 1), and they replace the gradient as the screen
                  colour ahead of the overlay, detail and ribs. Same chain and
                  parameter names as M_Pico_Graphic: sharp footprint-AA edge, red
                  channel or alpha, invert                                   [Use Mask]
    09 Mask Colors  Color A / Color B. With UseDataDrivenColor True they come from the
                  house team colours instead: the house dropdowns in the venue4D Data
                  group (UseDataDrivenColor, TeamIndex, ColorIndex A on black = Primary,
                  ColorIndex B on white = Secondary). 08 and 09 come after 07 so the
                  existing groups keep their names

Brand colour sits on the rib face: Top/Bottom Color are the colours of the bright
ribs; grooves are darker (Groove Brightness), so the screen's average is a little
below the face colour. With Use Emissive off, what reaches the screen is Base Color
x scene light, so exact brand match needs controlled light and exposure.

Every UV-driven layer goes through the house MF_4D_UVs (Tile U/V, Offset U/V,
Rotation in turns 0-1).

Re-running rebuilds the master's graph in place (instances keep their parent and
overrides); the reference instance is only filled in when first created.

Run: editor Python console  py "<this file>"
     headless  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<this file>"
"""

import gc
import importlib
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import v4dm_graph as vg  # noqa: E402
import v4dm_pico_team as pt  # noqa: E402

# An editor session keeps a module's first import; reload so a run from the editor's Python
# console always builds with the current team helpers.
importlib.reload(pt)

MASTER_FOLDER = "/venue4DMaterial/Pico/Masters"
MASTER_NAME = "M_Pico_LED"
MI_FOLDER = "/venue4DMaterial/Pico/Instances"
MI_NAME = "MI_Pico_LED_Blue"
OVERLAY_DEFAULT = "/Engine/EngineResources/WhiteSquareTexture"
MASK_DEFAULT = "/Engine/EngineMaterials/DefaultWhiteGrid"
# Soft blotchy noise (reads as LED module-to-module brightness variation). It must
# have mips: the smallest mip is the average the detail layer divides out.
DETAIL_DEFAULT = "/Engine/Functions/Engine_MaterialFunctions02/ExampleContent/Textures/LowResBlurredNoise"

# Rib-face colours sampled from the reference frame, sRGB #12BDF5 (top) and
# #0B87ED (bottom), stored linear as the parameters expect.
TOP_COLOR = (0.0060, 0.5089, 0.9131)
BOTTOM_COLOR = (0.0033, 0.2423, 0.8469)
# Mask colours when not data-driven: the screen blue and a golden yellow (linear).
MASK_COLOR_A = BOTTOM_COLOR
MASK_COLOR_B = (0.888, 0.462, 0.036)

G_GRADIENT, G_OVERLAY, G_DETAIL = "01 Gradient", "02 Overlay", "03 Detail"
G_RIBS, G_ANGLE, G_SURFACE, G_EMISSIVE = "04 LED Ribs", "05 Angle", "06 Surface", "07 Emissive"
G_MASK, G_MASK_COLORS = "08 Mask", "09 Mask Colors"


def _mask_colors(g, x, y):
    """08 Mask + 09 Mask Colors: Color A where the mask is 0, Color B where it is 1, or with
    UseDataDrivenColor the team colours picked by ColorIndex A / B (venue4D Data group).
    The same chain (and parameter names) as M_Pico_Graphic's 01 Colors + 02 Mask."""
    data_driven, team_index = pt.data_controls(g, x, y + 500)
    color_a = pt.team_color(
        g,
        g.color("Color A", MASK_COLOR_A, G_MASK_COLORS, 1, x, y,
                "Rib-face colour where the mask is 0 (black), while UseDataDrivenColor is False."),
        pt.color_index(g, "ColorIndex A", 0.0, 2, x, y + 660, "Team colour where the mask is black."),
        team_index, data_driven, x + 350, y + 80)
    color_b = pt.team_color(
        g,
        g.color("Color B", MASK_COLOR_B, G_MASK_COLORS, 2, x, y + 240,
                "Rib-face colour where the mask is 1 (white), while UseDataDrivenColor is False."),
        pt.color_index(g, "ColorIndex B", 1.0, 3, x, y + 740, "Team colour where the mask is white."),
        team_index, data_driven, x + 350, y + 320)

    y1 = y + 1000
    mask_uv = g.uvs("Mask", G_MASK, 20, x, y1, (1.0, 1.0))
    mask_tex = g.texture("Mask Texture", MASK_DEFAULT, G_MASK, 1, x + 700, y1,
                         "Black/white image (red channel) or a PNG's alpha (Mask Uses Alpha). Edges "
                         "are re-thresholded, so a low-res mask still cuts sharp.")
    g.link(mask_uv, mask_tex, "UVs")
    raw = g.switch("Mask Uses Alpha", G_MASK, 2, x + 950, y1, (mask_tex, "A"), (mask_tex, "R"),
                   "On: alpha (PNG graphics). Off: red channel (black/white masks).")
    raw = g.switch("Invert Mask", G_MASK, 3, x + 1150, y1, g.unary("OneMinus", x + 1150, y1 + 120, raw),
                   raw, "Swap which side is Color A and Color B.")
    footprint = g.op("Add", x + 1550, y1 + 200,
                     g.unary("Abs", x + 1400, y1 + 160, g.unary("DDX", x + 1250, y1 + 160, raw)),
                     g.unary("Abs", x + 1400, y1 + 260, g.unary("DDY", x + 1250, y1 + 260, raw)))
    half = g.op("Max", x + 1900, y1 + 220,
                g.op("Multiply", x + 1700, y1 + 220, footprint,
                     g.scalar("Mask Edge Softness", 1.0, G_MASK, 5, x + 1550, y1 + 320,
                              "1 = about one pixel of anti-aliasing (sharp). Higher blurs the edge.",
                              0.0, 20.0)),
                None, const_b=0.0005)
    thresh = g.scalar("Mask Threshold", 0.5, G_MASK, 4, x + 1700, y1 + 60,
                      "Where the edge sits. Moves the edge in or out (grows or shrinks the shapes).",
                      0.0, 1.0)
    mask = g.node("SmoothStep", x + 2100, y1)
    g.link(g.op("Subtract", x + 1900, y1 + 20, thresh, half), mask, "Min")
    g.link(g.op("Add", x + 1900, y1 + 120, thresh, half), mask, "Max")
    g.link(raw, mask, "Value")
    g.label(mask, "08 MASK: sharp, footprint-AA edge")
    mixed = g.node("LinearInterpolate", x + 2400, y + 200)
    g.link(color_a, mixed, "A")
    g.link(color_b, mixed, "B")
    g.link(mask, mixed, "Alpha")
    return g.label(mixed, "09 MASK COLORS: A/B by mask")


def _build_graph(g):

    # -- 01 Gradient ------------------------------------------------------
    x0 = -9900
    v = g.unary("ComponentMask", x0 + 200, 0, g.node("TextureCoordinate", x0, 0),
                r=False, g=True, b=False, a=False)
    grad_top = g.scalar("Gradient Top", 0.0, G_GRADIENT, 10, x0, 120,
                        "UV V where Top Color is pure (V runs 0 at the top to 1 at the bottom).")
    grad_bottom = g.scalar("Gradient Bottom", 1.0, G_GRADIENT, 11, x0, 200,
                           "UV V where Bottom Color is pure.")
    t_uv = g.op("Divide", x0 + 600, 40, g.op("Subtract", x0 + 400, 0, v, grad_top),
                g.op("Subtract", x0 + 400, 160, grad_bottom, grad_top))
    z = g.unary("ComponentMask", x0 + 200, 360, g.node("WorldPosition", x0, 360),
                r=False, g=False, b=True, a=False)
    top_z = g.scalar("Gradient World Top Z", 500.0, G_GRADIENT, 21, x0, 460,
                     "World height (cm) where Top Color is pure. Used with Gradient Uses World Z.")
    bottom_z = g.scalar("Gradient World Bottom Z", 0.0, G_GRADIENT, 22, x0, 540,
                        "World height (cm) where Bottom Color is pure.")
    t_world = g.op("Divide", x0 + 600, 420, g.op("Subtract", x0 + 400, 380, top_z, z),
                   g.op("Subtract", x0 + 400, 520, top_z, bottom_z))
    t = g.switch("Gradient Uses World Z", G_GRADIENT, 20, x0 + 800, 200, t_world, t_uv,
                 "On: the gradient follows world height, so separate panels share one "
                 "continuous gradient. Off: each mesh's own UV V.")
    t = g.unary("Saturate", x0 + 1000, 200, t)
    power = g.node("Power", x0 + 1200, 200)
    g.link(t, power, "Base")
    g.link(g.scalar("Gradient Falloff", 1.0, G_GRADIENT, 12, x0 + 1000, 320,
                    "1 = linear. Above 1 holds the top colour longer; below 1 reaches the bottom "
                    "colour sooner.", 0.1, 4.0), power, "Exp")
    c0 = g.node("LinearInterpolate", x0 + 1450, 0)
    g.link(g.color("Top Color", TOP_COLOR, G_GRADIENT, 1, x0 + 1200, -300,
                   "Brand colour of the rib face at the top."), c0, "A")
    g.link(g.color("Bottom Color", BOTTOM_COLOR, G_GRADIENT, 2, x0 + 1200, -120,
                   "Brand colour of the rib face at the bottom."), c0, "B")
    g.link(power, c0, "Alpha")
    g.label(c0, "01 GRADIENT: screen colour")
    c0 = g.switch("Use Mask", G_MASK, 0, x0 + 1700, 0, _mask_colors(g, x0, 1800), c0,
                  "On: Color A / Color B, picked by the mask image, replace the gradient as the "
                  "screen colour. Off: the mask is not sampled.")

    # -- 02 Overlay -------------------------------------------------------
    x1 = -8100
    time = g.node("Time", x1, 960)
    pan_u = g.op("Multiply", x1 + 250, 1000, time,
                 g.scalar("Overlay Pan U", 0.0, G_OVERLAY, 16, x1, 1040, "UV per second."))
    pan_v = g.op("Multiply", x1 + 250, 1100, time,
                 g.scalar("Overlay Pan V", 0.0, G_OVERLAY, 17, x1, 1120, "UV per second."))
    off_u = g.op("Add", x1 + 250, 820,
                 g.scalar("Overlay Offset U", 0.0, G_OVERLAY, 12, x1 - 20, 800), pan_u)
    off_v = g.op("Add", x1 + 250, 900,
                 g.scalar("Overlay Offset V", 0.0, G_OVERLAY, 13, x1 - 20, 880), pan_v)
    ov_uv = g.uvs("Overlay", G_OVERLAY, 10, x1, 460, (1.0, 1.0), off_u, off_v)
    ov_tex = g.texture("Overlay Texture", OVERLAY_DEFAULT, G_OVERLAY, 1, x1 + 900, 400,
                       "RGB is the graphic, alpha is where it covers the screen.")
    g.link(ov_uv, ov_tex, "UVs")
    ov_rgb = g.op("Multiply", x1 + 1150, 450, (ov_tex, "RGB"),
                  g.color("Overlay Color", (1.0, 1.0, 1.0), G_OVERLAY, 2, x1 + 900, 700,
                          "Multiplies the texture. Black here gives black type from a white mask."))
    ov_alpha = g.op("Multiply", x1 + 1150, 650, (ov_tex, "A"),
                    g.scalar("Overlay Opacity", 1.0, G_OVERLAY, 3, x1 + 900, 860, "", 0.0, 1.0))
    ov_on = g.node("LinearInterpolate", x1 + 1350, 200)
    g.link(c0, ov_on, "A")
    g.link(ov_rgb, ov_on, "B")
    g.link(ov_alpha, ov_on, "Alpha")
    g.label(ov_on, "02 OVERLAY: graphic over the colour")
    c1 = g.switch("Use Overlay", G_OVERLAY, 0, x1 + 1580, 0, ov_on, c0,
                  "Off: the overlay texture is not sampled.")

    # -- 03 Detail --------------------------------------------------------
    x2 = -6200
    det_uv = g.uvs("Detail", G_DETAIL, 10, x2, 460, (8.0, 8.0))
    det_tex = g.texture("Detail Texture", DETAIL_DEFAULT, G_DETAIL, 1, x2 + 700, 400,
                        "Any tileable grey texture WITH MIPS. Its smallest mip (its average) is "
                        "divided out, so it adds variation without changing the overall "
                        "brightness. Without mips the average is wrong and the screen brightens.")
    g.link(det_uv, det_tex, "UVs")
    det_avg = g.texture_average("Detail Texture", DETAIL_DEFAULT, G_DETAIL, 1, x2 + 700, 700)
    ratio = g.op("Divide", x2 + 1150, 450, (det_tex, "R"),
                 g.op("Max", x2 + 950, 700, (det_avg, "R"), None, const_b=0.001))
    det_mul = g.node("LinearInterpolate", x2 + 1350, 450, const_a=1.0)
    g.link(ratio, det_mul, "B")
    g.link(g.scalar("Detail Strength", 0.15, G_DETAIL, 2, x2 + 1150, 620, "", 0.0, 1.0),
           det_mul, "Alpha")
    g.label(det_mul, "03 DETAIL: grain / its own average")
    c2 = g.switch("Use Detail", G_DETAIL, 0, x2 + 1580, 0,
                  g.op("Multiply", x2 + 1350, 200, c1, det_mul), c1,
                  "Off: the detail texture is not sampled.")

    # -- 04 LED Ribs ------------------------------------------------------
    # Per period: x = frac(u); s = 2x-1 (signed, 0 at the rib centre); d = |s| (1 in the groove).
    x3 = -4300
    rib_uv = g.uvs("Rib", G_RIBS, 20, x3, 460, (140.0, 1.0))
    u = g.unary("ComponentMask", x3 + 700, 520, rib_uv, r=True, g=False, b=False, a=False)
    frac = g.unary("Frac", x3 + 880, 420, u)
    s = g.op("Multiply", x3 + 1240, 420, g.op("Subtract", x3 + 1060, 420, frac, None, const_b=0.5),
             None, const_b=2.0)
    d = g.unary("Abs", x3 + 1420, 420, s)
    footprint = g.op("Add", x3 + 1240, 720, g.unary("Abs", x3 + 1060, 680, g.unary("DDX", x3 + 880, 680, u)),
                     g.unary("Abs", x3 + 1060, 780, g.unary("DDY", x3 + 880, 780, u)))
    w = g.op("Multiply", x3 + 1420, 740, footprint,
             g.scalar("Rib AA", 1.0, G_RIBS, 10, x3 + 1240, 860,
                      "Softens then flattens the ribs as they approach pixel size, so they don't "
                      "shimmer. 0 = off.", 0.0, 4.0))
    soft = g.op("Max", x3 + 1780, 760, g.op("Multiply", x3 + 1600, 700, w, None, const_b=2.0),
                g.scalar("Groove Softness", 0.3, G_RIBS, 3, x3 + 1600, 800,
                         "Edge blur of the groove, as a fraction of one rib period.", 0.0, 1.0))
    half = g.op("Multiply", x3 + 1960, 760, soft, None, const_b=0.5)
    groove_width = g.scalar("Groove Width", 0.3, G_RIBS, 1, x3 + 1600, 960,
                            "Fraction of each rib period that is groove.", 0.0, 1.0)
    thresh = g.unary("OneMinus", x3 + 1780, 960, groove_width)
    groove = g.node("SmoothStep", x3 + 2150, 560)
    g.link(g.op("Subtract", x3 + 1960, 860, thresh, half), groove, "Min")
    g.link(g.op("Add", x3 + 1960, 960, thresh, half), groove, "Max")
    g.link(d, groove, "Value")
    # Footprint w is rib periods per pixel: fade from 4 px per line (0.25) to gone at
    # 2.5 px (0.4), before the pattern can alias into moire even without TAA.
    fade_ss = g.node("SmoothStep", x3 + 1600, 1120, const_min=0.25, const_max=0.4)
    g.link(w, fade_ss, "Value")
    fade = g.unary("OneMinus", x3 + 1780, 1120, fade_ss)
    k = g.unary("OneMinus", x3 + 2150, 1100,
                g.scalar("Groove Brightness", 0.7, G_RIBS, 2, x3 + 1960, 1100,
                         "Groove colour as a fraction of the rib face. 1 = no lines.", 0.0, 1.0))
    pattern = g.unary("OneMinus", x3 + 2500, 600, g.op("Multiply", x3 + 2330, 600, groove, k))
    average = g.unary("OneMinus", x3 + 2500, 1000, g.op("Multiply", x3 + 2330, 1000, groove_width, k))
    rib_mul = g.node("LinearInterpolate", x3 + 2680, 800)  # fades to the average, not to the face
    g.link(average, rib_mul, "A")
    g.link(pattern, rib_mul, "B")
    g.link(fade, rib_mul, "Alpha")
    g.label(rib_mul, "04 LED RIBS: line pattern, fading to its average at distance")
    c3 = g.op("Multiply", x3 + 2680, 0, c2, rib_mul)
    nx = g.op("Multiply", x3 + 1960, 1300,
              g.op("Multiply", x3 + 1600, 1300, s,
                   g.scalar("Rib Normal Strength", 0.35, G_RIBS, 4, x3 + 1420, 1340,
                            "Tilt of the rounded rib faces; catches the lights as the camera "
                            "moves. Assumes Rib Rotation 0 (vertical ribs).", 0.0, 2.0)),
              fade)
    n_xy = g.op("AppendVector", x3 + 2150, 1320, nx, g.node("Constant", x3 + 1960, 1440, r=0.0))
    normal = g.unary("Normalize", x3 + 2500, 1340,
                     g.op("AppendVector", x3 + 2330, 1340, n_xy,
                          g.node("Constant", x3 + 2150, 1460, r=1.0)))
    g.label(normal, "04 LED RIBS: rounded-rib normal")

    # -- 05 Angle, 06 Surface, 07 Emissive -> outputs ----------------------
    x4 = -1300
    fresnel = g.node("Fresnel", x4 + 200, 200, base_reflect_fraction=0.0)
    g.link(g.scalar("Angle Falloff", 4.0, G_ANGLE, 2, x4, 240,
                    "Fresnel exponent; higher keeps the darkening to steeper angles.", 1.0, 10.0),
           fresnel, "ExponentIn")
    angle_mul = g.unary("OneMinus", x4 + 580, 220, g.op(
        "Multiply", x4 + 400, 220, fresnel,
        g.scalar("Angle Darken", 0.15, G_ANGLE, 1, x4 + 200, 360,
                 "How much the screen dims when seen off-axis, like a real LED panel.", 0.0, 1.0)))
    c4 = g.label(g.op("Multiply", x4 + 760, 0, c3, angle_mul), "05 ANGLE: final screen colour")

    mp = unreal.MaterialProperty
    g.output(g.op("Multiply", x4 + 960, -160, c4,
                  g.scalar("Base Color Amount", 1.0, G_EMISSIVE, 2, x4 + 760, -260,
                           "Lower this when Use Emissive is on, so scene light and emission "
                           "don't add up.", 0.0, 1.0)), mp.MP_BASE_COLOR)
    g.output(g.scalar("Roughness", 0.6, G_SURFACE, 1, x4 + 960, 100, "", 0.0, 1.0), mp.MP_ROUGHNESS)
    g.output(g.scalar("Specular", 0.35, G_SURFACE, 2, x4 + 960, 180, "", 0.0, 1.0), mp.MP_SPECULAR)
    g.output(normal, mp.MP_NORMAL)
    emissive = g.switch(
        "Use Emissive", G_EMISSIVE, 0, x4 + 1000, 420,
        g.op("Multiply", x4 + 800, 400, c4,
             g.scalar("Emissive Intensity", 1.0, G_EMISSIVE, 1, x4 + 600, 460,
                      "Emission = the screen colour x this. 1 reproduces the colour exactly "
                      "before exposure and tonemapping.", 0.0, 10.0)),
        g.node("Constant", x4 + 800, 540, r=0.0),
        "Off: the emissive pin is compiled out (no light into the scene, no bloom). "
        "On: the screen also emits its colour.")
    g.output(emissive, mp.MP_EMISSIVE_COLOR)


def build():
    mat, created, g = vg.rebuild_master(MASTER_FOLDER, MASTER_NAME,
                                        unreal.MaterialShadingModel.MSM_DEFAULT_LIT, _build_graph)
    mi, mi_created = vg.ensure_instance(MI_FOLDER, MI_NAME, mat,
                                        vectors={"Top Color": TOP_COLOR, "Bottom Color": BOTTOM_COLOR})
    unreal.log("v4dm_pico_led: %s %s (%d nodes), %s %s" % (
        "created" if created else "rebuilt", mat.get_path_name(), g.created,
        "created" if mi_created else "kept", mi.get_path_name()))


if __name__ == "__main__":
    build()
    gc.collect()
