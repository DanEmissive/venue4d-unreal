"""Pico set — 3D team logo master (M_Pico_Logo) + a brand-coloured instance set (MI_Pico_Logo_*).

Reference: broadcast 3D team logos built from bevelled colour pieces.
Each colour piece of a logo gets one instance. Pieces read clean and sharp from a
distance, pick up fine grit only up close, and carry a slight edge line along their
bevels (not a wireframe). The finish is a satin paint under a clear coat.

    01 Color       Base Color (type the brand hex into the picker's sRGB field), or the
                   house team colours: UseDataDrivenColor / TeamIndex / ColorIndex, the
                   same names and dropdowns (venue4D Data group) as M_4D_Unlit, through
                   MF_4D_TeamColor
    02 Albedo      physical range: brightness is scaled into Albedo Min..Max (luminance)
                   with the hue kept exactly, so a brand hex can go in as-is, even
                   #FFFFFF or #000000                          [Use Physical Albedo Range]
    03 Edge        darker line where the surface turns away: the bevels. Follows the
                   camera, or a fixed object axis so it stays locked   [Use Edge Outline]
    04 Detail      grit in roughness, faint grain in colour and a fine normal, faded in
                   only near the camera (Detail Near/Far, cm)    [Use Close-up Detail]
    05 Surface     Roughness / Metallic / Specular / Clear Coat / Clear Coat Roughness

Per-channel clamping would shift a brand hue (#FFC20E gold turns orange); scaling the
luminance does not. Detail layers are mean-neutral, so up close the average colour is
still the brand colour.

Re-running rebuilds the master in place; instances are created once and not overwritten.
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
MASTER_NAME = "M_Pico_Logo"
MI_FOLDER = "/venue4DMaterial/Pico/Instances"
_TM = "/venue4DMaterial/Masters_V1/Materials/venue4D/Textures/Sources/TM/"
DETAIL_ROUGH = _TM + "T_MS_ScratchedPaintedMetal03_R"   # faint scratches, roughness only
DETAIL_GRAIN = _TM + "T_Noise02_R"                        # fine grain
DETAIL_NORMAL = _TM + "T_MetalSandblasted01_N"            # 0-1 packed normal
LUMA = (0.2126, 0.7152, 0.0722)

G_COLOR, G_ALBEDO, G_EDGE = "01 Color", "02 Albedo", "03 Edge"
G_DETAIL, G_SURFACE = "04 Detail", "05 Surface"


def srgb_hex_to_linear(hex_str):
    def dec(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    h = hex_str.lstrip("#")
    return tuple(dec(int(h[i:i + 2], 16)) for i in (0, 2, 4))


# Colour values are published team brand colours; check each against the brand sheet of the
# team using it before a show. Neutrals go in at full value on purpose: the master's
# physical range takes care of white and black.
INSTANCES = {
    "White": ("#FFFFFF", {}),
    "LightGrey": ("#C4C8CB", {}),
    "DarkGrey": ("#3A3D40", {}),
    "Black": ("#000000", {}),
    "SilverMetal": ("#A5ACAF", {"Metallic": 0.8, "Roughness": 0.3}),
    "Red": ("#E31837", {}),
    "Gold": ("#FFB81C", {}),
    "MidnightGreen": ("#004C54", {}),
    "Silver": ("#A5ACAF", {}),
    "PowderBlue": ("#0080C6", {}),
    "SunGold": ("#FFC20E", {}),
    "Orange": ("#FB4F14", {}),
    "Navy": ("#002244", {}),
    "OldGold": ("#D3BC8D", {}),
    "BlueBlack": ("#101820", {}),
    "TeamPrimary": ("#FFFFFF", {"UseDataDrivenColor": 1.0, "ColorIndex": 0.0}),
    "TeamSecondary": ("#FFFFFF", {"UseDataDrivenColor": 1.0, "ColorIndex": 1.0}),
}

SURFACE = {"Roughness": 0.4, "Metallic": 0.0, "Specular": 0.5, "Clear Coat": 0.4, "Clear Coat Roughness": 0.1}


def _luma(g, x, y, src):
    return g.op("DotProduct", x, y, src, g.node("Constant3Vector", x - 200, y + 80,
                                                constant=unreal.LinearColor(LUMA[0], LUMA[1], LUMA[2], 0.0)))


def _mean_neutral(g, name, path, group, prio, x, y, uv, amount):
    """(texture.R - its average) * 2 * amount: zero-mean variation from a mipped texture."""
    tex = g.texture(name, path, group, prio, x, y)
    g.link(uv, tex, "UVs")
    avg = g.texture_average(name, path, group, prio, x, y + 260)
    return g.op("Multiply", x + 450, y, g.op("Subtract", x + 250, y, (tex, "R"), (avg, "R")),
                g.op("Multiply", x + 250, y + 120, amount, None, const_b=2.0))


def _physical_range(g, color, x3, y3):
    """Scale luminance into [Albedo Min, Albedo Max] keeping the hue; near-black blends toward
    neutral grey at Albedo Min (a pure black has no hue to keep)."""
    lo = g.scalar("Albedo Min", 0.02, G_ALBEDO, 1, x3, y3 + 300,
                  "Darkest albedo (luminance). Black paint is ~0.02-0.04; 0 would read as a hole.",
                  0.0, 0.2)
    hi = g.scalar("Albedo Max", 0.85, G_ALBEDO, 2, x3, y3 + 380,
                  "Brightest albedo (luminance). White paint is ~0.8-0.85; 1.0 is a perfect "
                  "reflector and blows out under key lights.", 0.5, 1.0)
    lum = _luma(g, x3, y3 + 100, color)
    down = g.op("Min", x3 + 400, y3 + 100, g.op("Divide", x3 + 200, y3 + 160, hi,
                                           g.op("Max", x3 + 200, y3 + 100, lum, None, const_b=0.0001)),
                None, const_b=1.0)
    c1 = g.op("Multiply", x3 + 600, y3 + 0, color, down)
    lum1 = g.op("Min", x3 + 400, y3 + 220, lum, hi)
    up_scaled = g.op("Multiply", x3 + 800, y3 + 100, c1,
                     g.op("Divide", x3 + 600, y3 + 200, lo, g.op("Max", x3 + 600, y3 + 280, lum1, None, const_b=0.0001)))
    lift = g.unary("Saturate", x3 + 800, y3 + 300, g.op("Divide", x3 + 650, y3 + 360,
                                                   g.op("Subtract", x3 + 500, y3 + 360, lo, lum1), lo))
    low = g.node("LinearInterpolate", x3 + 1000, y3 + 150)  # near-black: blend toward neutral grey at Albedo Min
    g.link(up_scaled, low, "A")
    g.link(lo, low, "B")
    g.link(g.op("Multiply", x3 + 900, y3 + 360, lift, lift), low, "Alpha")
    below = g.unary("Saturate", x3 + 1000, y3 + 420, g.op("Multiply", x3 + 900, y3 + 440,
                                                     g.op("Subtract", x3 + 750, y3 + 460, lo, lum1), None, const_b=10000.0))
    ranged = g.node("LinearInterpolate", x3 + 1200, y3 + 0)
    g.link(c1, ranged, "A")
    g.link(low, ranged, "B")
    g.link(below, ranged, "Alpha")
    return g.label(g.switch("Use Physical Albedo Range", G_ALBEDO, 0, x3 + 1400, y3 + 0, ranged, color,
                            "Scales brightness into Albedo Min..Max keeping the hue, so brand hex values "
                            "(even pure white/black) stay physically plausible without shifting the "
                            "colour. Off: the colour goes in unchanged.", default=True),
                   "02 ALBEDO: physical range, hue kept")


def _build_graph(g):
    g.mat.set_editor_property("use_material_attributes", True)

    # -- 01 Color ------------------------------------------------------------
    x0 = -4200
    data_driven, team_index = pt.data_controls(g, x0, 40)
    team = pt.team_color(
        g,
        g.color("Base Color", (1.0, 1.0, 1.0), G_COLOR, 1, x0, -120,
                "The brand colour. Type the brand hex into the colour picker's sRGB field "
                "as-is; the physical albedo range handles white and black."),
        pt.color_index(g, "ColorIndex", 0.0, 2, x0, 200, "Team colour slot (MPC_4D_TeamColor)."),
        team_index, data_driven, x0 + 350, 0)
    g.label(team, "01 COLOR: brand hex or house team colour")
    # physical range first, so edge and grain modulate a colour that is already in range
    # (grain on a #FFFFFF input would otherwise be clipped away by Albedo Max)
    safe = _physical_range(g, team, -3700, -1300)

    # -- 02 Edge outline ---------------------------------------------------------
    x1 = -3700
    y1 = 700
    n = g.node("VertexNormalWS", x1, y1)
    # The camera's forward axis, not the per-pixel view vector: a flat face then faces the
    # camera by the same amount across the frame, so wide lenses don't outline flat faces.
    cam_fwd = g.node("Transform", x1, y1 + 100,
                     transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_VIEW,
                     transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.link(g.node("Constant3Vector", x1 - 200, y1 + 100, constant=unreal.LinearColor(0.0, 0.0, 1.0, 0.0)), cam_fwd)
    facing_cam = g.op("Multiply", x1 + 400, y1, g.op("DotProduct", x1 + 250, y1, n, cam_fwd), None, const_b=-1.0)
    axis = g.node("Transform", x1 + 250, y1 + 220,
                  transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                  transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.link(g.color("Edge Front Axis", (0.0, 0.0, 1.0), G_EDGE, 6, x1, y1 + 220,
                   "Object-space direction the logo faces (its extrusion axis). Used with "
                   "Edge Uses Object Axis."), axis)
    facing_axis = g.unary("Abs", x1 + 650, y1 + 200,
                          g.op("DotProduct", x1 + 500, y1 + 200, n, g.unary("Normalize", x1 + 450, y1 + 260, axis)))
    facing = g.switch("Edge Uses Object Axis", G_EDGE, 5, x1 + 850, y1 + 60, facing_axis, facing_cam,
                      "Off: the line follows the camera (whatever faces away from you). On: it is "
                      "locked to the geometry's bevels relative to Edge Front Axis.")
    thresh = g.scalar("Edge Threshold", 0.8, G_EDGE, 2, x1 + 850, y1 + 260,
                      "Facing below this counts as edge (0.8 = surfaces turned ~37 degrees or more, "
                      "e.g. a 45-degree chamfer). Higher = wider line.", 0.0, 1.0)
    soft = g.scalar("Edge Softness", 0.08, G_EDGE, 3, x1 + 850, y1 + 340, "", 0.0, 0.5)
    edge_ss = g.node("SmoothStep", x1 + 1250, y1 + 60)
    g.link(g.op("Subtract", x1 + 1050, y1 + 260, thresh, soft), edge_ss, "Min")
    g.link(g.op("Add", x1 + 1050, y1 + 360, thresh, soft), edge_ss, "Max")
    g.link(facing, edge_ss, "Value")
    edge = g.op("Multiply", x1 + 1600, y1 + 60, g.unary("OneMinus", x1 + 1450, y1 + 60, edge_ss),
                g.scalar("Edge Amount", 1.0, G_EDGE, 1, x1 + 1450, y1 + 180, "", 0.0, 1.0))
    edged = g.node("LinearInterpolate", x1 + 1850, 0)
    g.link(safe, edged, "A")
    g.link(g.op("Multiply", x1 + 1650, -100, safe,
                g.scalar("Edge Brightness", 0.6, G_EDGE, 4, x1 + 1450, -60,
                         "The line is the piece's own colour times this (keeps the hue on brand). "
                         "Below 1 darkens, above 1 lightens (for dark pieces).", 0.0, 3.0)), edged, "B")
    g.link(edge, edged, "Alpha")
    color = g.label(g.switch("Use Edge Outline", G_EDGE, 0, x1 + 2050, 0, edged, safe,
                             "The slight line along each piece's bevels. Off: plain colour.", default=True),
                    "03 EDGE: bevel line")

    # -- 03 Close-up detail -------------------------------------------------------
    x2 = -3700
    y2 = 1500
    near = g.scalar("Detail Near", 150.0, G_DETAIL, 1, x2, y2 - 200,
                    "Camera distance (cm) inside which the detail is at full strength.", 0.0, 5000.0)
    far = g.scalar("Detail Far", 600.0, G_DETAIL, 2, x2, y2 - 120,
                   "Camera distance (cm) beyond which there is no detail: the logo reads clean.",
                   0.0, 20000.0)
    fade = g.op("Multiply", x2 + 900, y2 - 160, g.unary("OneMinus", x2 + 750, y2 - 160, g.unary(
        "Saturate", x2 + 600, y2 - 160, g.op("Divide", x2 + 450, y2 - 160,
                                             g.op("Subtract", x2 + 250, y2 - 200, g.node("PixelDepth", x2, y2 - 280), near),
                                             g.op("Subtract", x2 + 250, y2 - 100, far, near)))),
                g.scalar("Detail Amount", 1.0, G_DETAIL, 3, x2 + 750, y2 - 60, "", 0.0, 1.0))
    g.label(fade, "04 DETAIL: fade by camera distance")
    # Tiling matters here: a fine grain tiled too densely is averaged flat by its mips before
    # the camera is ever close enough to see it. 1.5 per UV unit resolves when a logo fills the frame.
    d_uv = g.uvs("Detail", G_DETAIL, 20, x2, y2, (1.5, 1.5))
    rough_delta = g.op("Multiply", x2 + 1400, y2, fade, _mean_neutral(
        g, "Detail Roughness Texture", DETAIL_ROUGH, G_DETAIL, 10, x2 + 700, y2, d_uv,
        g.scalar("Detail Roughness", 0.12, G_DETAIL, 4, x2 + 700, y2 + 140,
                 "Scratches in roughness: only visible inside reflections, up close.", 0.0, 0.5)))
    grain_uv = g.uvs("Grain", G_DETAIL, 30, x2, y2 + 800, (1.5, 1.5))
    grain = g.op("Add", x2 + 1600, y2 + 800, g.op("Multiply", x2 + 1400, y2 + 800, fade, _mean_neutral(
        g, "Detail Grain Texture", DETAIL_GRAIN, G_DETAIL, 11, x2 + 700, y2 + 800, grain_uv,
        g.scalar("Detail Grain", 0.04, G_DETAIL, 5, x2 + 700, y2 + 940,
                 "Colour grain up close, +-this fraction. Mean-neutral: the average stays on brand.",
                 0.0, 0.3))), None, const_b=1.0)
    n_tex = g.texture("Detail Normal Texture", DETAIL_NORMAL, G_DETAIL, 12, x2 + 700, y2 + 1500,
                      "0-1 packed normal (TM set style).")
    g.link(d_uv, n_tex, "UVs")
    unpacked = g.op("Subtract", x2 + 1100, y2 + 1500,
                    g.op("Multiply", x2 + 950, y2 + 1500, (n_tex, "RGB"), None, const_b=2.0), None, const_b=1.0)
    n_xy = g.op("Multiply", x2 + 1450, y2 + 1500,
                g.unary("ComponentMask", x2 + 1250, y2 + 1500, unpacked, r=True, g=True, b=False, a=False),
                g.op("Multiply", x2 + 1250, y2 + 1620, fade,
                     g.scalar("Detail Normal", 0.1, G_DETAIL, 6, x2 + 1050, y2 + 1660,
                              "Fine surface grain in the highlights, up close.", 0.0, 1.0)))
    micro = g.unary("Normalize", x2 + 1850, y2 + 1500, g.op(
        "AppendVector", x2 + 1650, y2 + 1500, n_xy,
        g.unary("ComponentMask", x2 + 1450, y2 + 1640, unpacked, r=False, g=False, b=True, a=False)))
    flat = g.node("Constant3Vector", x2 + 1850, y2 + 1640, constant=unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    zero = g.node("Constant", x2 + 1600, y2 + 120, r=0.0)
    one = g.node("Constant", x2 + 1800, y2 + 920, r=1.0)
    use = "Use Close-up Detail"
    rough_delta = g.switch(use, G_DETAIL, 0, x2 + 1800, y2, rough_delta, zero,
                           "Off: no detail textures are sampled (clean at any distance).", default=True)
    grain = g.switch(use, G_DETAIL, 0, x2 + 2000, y2 + 800, grain, one, default=True)
    normal = g.switch(use, G_DETAIL, 0, x2 + 2050, y2 + 1500, micro, flat, default=True)
    color = g.op("Multiply", -1400, 0, color, grain)

    # -- 05 Surface -> MakeMaterialAttributes ------------------------------------------
    x4 = -500
    attrs = g.label(g.node("MakeMaterialAttributes", -150, 0), "Outputs (Clear Coat shading model)")
    g.link(color, attrs, "BaseColor")
    g.link(g.scalar("Metallic", SURFACE["Metallic"], G_SURFACE, 2, x4, 140,
                    "0 for paint. Metallic greys (silver) take their look from the environment.",
                    0.0, 1.0), attrs, "Metallic")
    g.link(g.scalar("Specular", SURFACE["Specular"], G_SURFACE, 3, x4, 220, "", 0.0, 1.0), attrs, "Specular")
    g.link(g.unary("Saturate", x4 + 200, 300, g.op(
        "Add", x4 + 100, 300, g.scalar("Roughness", SURFACE["Roughness"], G_SURFACE, 1, x4 - 150, 300,
                                       "Satin base paint.", 0.0, 1.0), rough_delta)), attrs, "Roughness")
    g.link(g.scalar("Clear Coat", SURFACE["Clear Coat"], G_SURFACE, 4, x4, 420,
                    "The reflective top layer: crisp highlights on the bevels.", 0.0, 1.0), attrs, "ClearCoat")
    g.link(g.unary("Saturate", x4 + 200, 500, g.op(
        "Add", x4 + 100, 500, g.scalar("Clear Coat Roughness", SURFACE["Clear Coat Roughness"], G_SURFACE, 5,
                                       x4 - 150, 500, "", 0.0, 1.0), rough_delta)), attrs, "ClearCoatRoughness")
    g.link(normal, attrs, "Normal")
    g.output(attrs, unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)


def build():
    mat, created, g = vg.rebuild_master(MASTER_FOLDER, MASTER_NAME,
                                        unreal.MaterialShadingModel.MSM_CLEAR_COAT, _build_graph)
    made = []
    for name, (hex_str, scalars) in INSTANCES.items():
        _, mi_created = vg.ensure_instance(MI_FOLDER, "MI_Pico_Logo_" + name, mat,
                                           vectors={"Base Color": srgb_hex_to_linear(hex_str)},
                                           scalars=scalars)
        if mi_created:
            made.append(name)
    unreal.log("v4dm_pico_logo: %s %s (%d nodes); instances created: %s" % (
        "created" if created else "rebuilt", mat.get_path_name(), g.created, ", ".join(made) or "none"))


if __name__ == "__main__":
    build()
    gc.collect()
