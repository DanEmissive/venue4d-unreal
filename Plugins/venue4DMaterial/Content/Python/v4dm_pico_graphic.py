"""Pico set — two-colour team graphic master (M_Pico_Graphic) + reference instance
(MI_Pico_Graphic_YellowBlack).

Reference: broadcast big-type backgrounds (yellow/black, red/blue). They read
flat and graphic but are lit: a matte print under a soft light from above. The yellow
goes paler toward the top; in test renders one flat colour reproduces that from the
light alone: mostly its soft white sheen on the print, plus the tonemapper compressing
the brighter top. So colour stays a flat team colour and the light makes the falloff;
the optional gradient is only for scenes lit flat.

    01 Colors    Color A where the mask is 0, Color B where it is 1. Each can come
                 from the house team colours (MF_4D_TeamColor / MPC_4D_TeamColor)
                 with UseDataDrivenColor, TeamIndex and a ColorIndex per side: the
                 house dropdowns in the venue4D Data group
    02 Mask      sharp mask: thresholded with a pixel-footprint edge, so a magnified
                 mask stays crisp instead of blurring
    03 Grit      scratches/specks that chip one colour to show the other, like the
                 yellow flecks in the black type                     [Use Grit]
    04 Gradient  optional brightness ramp over UV V                   [Use Gradient]
    05 Surface   matte print: Roughness, Specular A / B (sheen per side, so black type
                 stays black), Metallic
    06 Emissive  OFF by default; the switch compiles the pin out       [Use Emissive]

UV-driven layers go through the house MF_4D_UVs (Tile U/V, Offset U/V, Rotation).
Re-running rebuilds the master in place; the reference instance is created once.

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
MASTER_NAME = "M_Pico_Graphic"
MI_FOLDER = "/venue4DMaterial/Pico/Instances"
MI_NAME = "MI_Pico_Graphic_YellowBlack"
MASK_DEFAULT = "/Engine/EngineMaterials/DefaultWhiteGrid"
GRIT_DEFAULT = "/venue4DMaterial/Textures/Scratches/GSG_TC001_A006_Scratches06"

# Golden yellow (the reference's less-lit bottom, ~#F2B535) and print black, linear.
COLOR_A = (0.888, 0.462, 0.036)
COLOR_B = (0.005, 0.005, 0.005)

G_COLORS, G_MASK, G_GRIT = "01 Colors", "02 Mask", "03 Grit"
G_GRADIENT, G_SURFACE, G_EMISSIVE = "04 Gradient", "05 Surface", "06 Emissive"


def _build_graph(g):
    mp = unreal.MaterialProperty

    # -- 01 Colors ----------------------------------------------------------
    x0 = -3600
    data_driven, team_index = pt.data_controls(g, x0, 300)
    color_a = pt.team_color(
        g,
        g.color("Color A", COLOR_A, G_COLORS, 1, x0, -200,
                "Where the mask is 0 (the background), while UseDataDrivenColor is False."),
        pt.color_index(g, "ColorIndex A", 0.0, 2, x0, 460, "Team colour where the mask is 0."),
        team_index, data_driven, x0 + 350, -120)
    color_b = pt.team_color(
        g,
        g.color("Color B", COLOR_B, G_COLORS, 2, x0, 40,
                "Where the mask is 1 (the type), while UseDataDrivenColor is False."),
        pt.color_index(g, "ColorIndex B", 1.0, 3, x0, 540, "Team colour where the mask is 1."),
        team_index, data_driven, x0 + 350, 120)

    # -- 02 Mask ---------------------------------------------------------------
    x1 = -3600
    y1 = 800
    mask_uv = g.uvs("Mask", G_MASK, 20, x1, y1, (1.0, 1.0))
    mask_tex = g.texture("Mask Texture", MASK_DEFAULT, G_MASK, 1, x1 + 700, y1,
                         "The graphic's mask: alpha (Mask Uses Alpha) or red channel. Edges are "
                         "re-thresholded, so a low-res mask still cuts sharp.")
    g.link(mask_uv, mask_tex, "UVs")
    raw = g.switch("Mask Uses Alpha", G_MASK, 2, x1 + 950, y1, (mask_tex, "A"), (mask_tex, "R"),
                   "On: alpha (PNG graphics). Off: red channel (black/white masks).")
    raw = g.switch("Invert Mask", G_MASK, 3, x1 + 1150, y1, g.unary("OneMinus", x1 + 1150, y1 + 120, raw),
                   raw, "Swap which side is Color A and Color B.")
    footprint = g.op("Add", x1 + 1550, y1 + 200,
                     g.unary("Abs", x1 + 1400, y1 + 160, g.unary("DDX", x1 + 1250, y1 + 160, raw)),
                     g.unary("Abs", x1 + 1400, y1 + 260, g.unary("DDY", x1 + 1250, y1 + 260, raw)))
    half = g.op("Max", x1 + 1900, y1 + 220,
                g.op("Multiply", x1 + 1700, y1 + 220, footprint,
                     g.scalar("Mask Edge Softness", 1.0, G_MASK, 5, x1 + 1550, y1 + 320,
                              "1 = about one pixel of anti-aliasing (sharp). Higher blurs the edge.",
                              0.0, 20.0)),
                None, const_b=0.0005)
    thresh = g.scalar("Mask Threshold", 0.5, G_MASK, 4, x1 + 1700, y1 + 60,
                      "Where the edge sits. Moves the edge in or out (grows or shrinks the type).",
                      0.0, 1.0)
    mask = g.node("SmoothStep", x1 + 2100, y1)
    g.link(g.op("Subtract", x1 + 1900, y1 + 20, thresh, half), mask, "Min")
    g.link(g.op("Add", x1 + 1900, y1 + 120, thresh, half), mask, "Max")
    g.link(raw, mask, "Value")
    g.label(mask, "02 MASK: sharp, footprint-AA edge")

    # -- 03 Grit ---------------------------------------------------------------
    y2 = 1600
    grit_uv = g.uvs("Grit", G_GRIT, 20, x1, y2, (0.5, 0.5))
    grit_tex = g.texture("Grit Texture", GRIT_DEFAULT, G_GRIT, 2, x1 + 700, y2,
                         "Scratches/specks, white on black. Only values above Grit Threshold chip.")
    g.link(grit_uv, grit_tex, "UVs")
    # Thresholding a mip-filtered texture erases fine flecks once the graphic is small on
    # screen; a negative mip bias keeps them.
    grit_tex.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_BIAS)
    mip_pin = next((n for n in g.mel.get_material_expression_input_names(grit_tex) if "Mip" in str(n)),
                   "MipValue")
    g.link(g.scalar("Grit Mip Bias", -1.0, G_GRIT, 7, x1 + 450, y2 + 420,
                    "Negative keeps small flecks visible when the graphic is far away or small on "
                    "screen (0 = normal filtering, flecks fade with distance).", -3.0, 1.0),
           grit_tex, str(mip_pin))
    grit_t = g.scalar("Grit Threshold", 0.42, G_GRIT, 3, x1 + 950, y2 + 120,
                      "Higher keeps only the brightest flecks (sparser grit).", 0.0, 1.0)
    grit_ss = g.node("SmoothStep", x1 + 1300, y2)
    g.link(grit_t, grit_ss, "Min")
    g.link(g.op("Add", x1 + 1150, y2 + 160, grit_t,
                g.scalar("Grit Softness", 0.15, G_GRIT, 4, x1 + 950, y2 + 220,
                         "Edge of each fleck; 0 = hard chips.", 0.0, 1.0)), grit_ss, "Max")
    g.link((grit_tex, "R"), grit_ss, "Value")
    grit = g.op("Multiply", x1 + 1500, y2, grit_ss,
                g.scalar("Grit Amount", 1.0, G_GRIT, 1, x1 + 1300, y2 + 200, "", 0.0, 1.0))
    # chip Color B (the type) to show Color A: mask * (1 - grit)
    on_b = g.switch("Grit On Color B", G_GRIT, 5, x1 + 1950, y2 - 100,
                    g.op("Multiply", x1 + 1750, y2 - 100, mask, g.unary("OneMinus", x1 + 1600, y2 - 60, grit)),
                    mask, "Flecks of Color A inside Color B (the reference: yellow specks in black type).",
                    default=True)
    # chip Color A to show Color B: m + (1 - m) * grit
    on_a = g.switch("Grit On Color A", G_GRIT, 6, x1 + 2350, y2 - 100,
                    g.op("Add", x1 + 2150, y2 - 60, on_b,
                         g.op("Multiply", x1 + 2000, y2 + 40, g.unary("OneMinus", x1 + 1950, y2 + 60, on_b), grit)),
                    on_b, "Flecks of Color B inside Color A as well.")
    final_mask = g.label(g.switch("Use Grit", G_GRIT, 0, x1 + 2600, y1, on_a, mask,
                                  "Off: the grit texture is not sampled.", default=True),
                         "03 GRIT: chips one colour to show the other")

    # -- colour mix, 04 Gradient -----------------------------------------------
    x2 = -900
    mixed = g.label(g.node("LinearInterpolate", x2 - 400, 0), "01 COLORS: A/B by mask")
    g.link(color_a, mixed, "A")
    g.link(color_b, mixed, "B")
    g.link(final_mask, mixed, "Alpha")
    v = g.unary("ComponentMask", x2 - 800, 400, g.node("TextureCoordinate", x2 - 1000, 400),
                r=False, g=True, b=False, a=False)
    ramp = g.node("LinearInterpolate", x2 - 400, 400)
    g.link(g.scalar("Gradient Top Brightness", 1.0, G_GRADIENT, 1, x2 - 800, 500, "At UV V = 0.", 0.0, 2.0),
           ramp, "A")
    g.link(g.scalar("Gradient Bottom Brightness", 0.8, G_GRADIENT, 2, x2 - 800, 580, "At UV V = 1.", 0.0, 2.0),
           ramp, "B")
    g.link(v, ramp, "Alpha")
    color = g.label(g.switch("Use Gradient", G_GRADIENT, 0, x2, 100, g.op("Multiply", x2 - 200, 200, mixed, ramp),
                             mixed, "For scenes lit flat. With real light above the graphic, leave it "
                             "off and let the light make the falloff."),
                    "04 GRADIENT: optional brightness ramp")

    # -- 05 Surface, 06 Emissive -> outputs ------------------------------------
    x3 = -300
    g.output(g.op("Multiply", x3, -160, color,
                  g.scalar("Base Color Amount", 1.0, G_EMISSIVE, 2, x3 - 200, -260,
                           "Lower this when Use Emissive is on, so scene light and emission don't "
                           "add up.", 0.0, 1.0)), mp.MP_BASE_COLOR)
    g.output(g.scalar("Roughness", 0.8, G_SURFACE, 1, x3, 60,
                      "Matte print. Much lower and the flat colour picks up a visible hotspot "
                      "from the lights.", 0.0, 1.0), mp.MP_ROUGHNESS)
    # Per side: the soft sheen on the light colour is what makes the reference's top read
    # pale; on the black type the same sheen reads as grey, so B gets far less.
    spec = g.node("LinearInterpolate", x3 - 100, 140)
    g.link(g.scalar("Specular A", 0.25, G_SURFACE, 2, x3 - 300, 120,
                    "Sheen on Color A. Gives the lit, not-flat quality under a key light.", 0.0, 1.0),
           spec, "A")
    g.link(g.scalar("Specular B", 0.08, G_SURFACE, 3, x3 - 300, 200,
                    "Sheen on Color B. Keep low for black type, or it greys under the key light.",
                    0.0, 1.0), spec, "B")
    g.link(final_mask, spec, "Alpha")
    g.output(spec, mp.MP_SPECULAR)
    g.output(g.scalar("Metallic", 0.0, G_SURFACE, 4, x3, 260, "", 0.0, 1.0), mp.MP_METALLIC)
    emissive = g.switch(
        "Use Emissive", G_EMISSIVE, 0, x3, 420,
        g.op("Multiply", x3 - 200, 400, color,
             g.scalar("Emissive Intensity", 1.0, G_EMISSIVE, 1, x3 - 400, 460,
                      "Emission = the graphic's colour x this.", 0.0, 10.0)),
        g.node("Constant", x3 - 200, 540, r=0.0),
        "Off: the emissive pin is compiled out (no light into the scene, no bloom). "
        "On: the graphic also emits its colour.")
    g.output(emissive, mp.MP_EMISSIVE_COLOR)


def build():
    mat, created, g = vg.rebuild_master(MASTER_FOLDER, MASTER_NAME,
                                        unreal.MaterialShadingModel.MSM_DEFAULT_LIT, _build_graph)
    mi, mi_created = vg.ensure_instance(MI_FOLDER, MI_NAME, mat,
                                        vectors={"Color A": COLOR_A, "Color B": COLOR_B})
    unreal.log("v4dm_pico_graphic: %s %s (%d nodes), %s %s" % (
        "created" if created else "rebuilt", mat.get_path_name(), g.created,
        "created" if mi_created else "kept", mi.get_path_name()))


if __name__ == "__main__":
    build()
    gc.collect()
