"""Pico set — coated dark metal master (M_Pico_Metal) + reference instance (MI_Pico_Metal_Dark).

Reference: a dark hard-surface broadcast character. Measured, that frame is ~90% near-black
(median #11141A) and gets its form almost entirely from reflections: soft broad
ones on the planes and crisp lines on the bevels, cooler as they get brighter.
The two ways this usually fails in Unreal are the two things this master holds:

  too flat      diffuse carries the form: a grey base colour lit by the key goes
                flat grey. Here Metallic removes most of the diffuse, so unlit
                planes stay dark and form comes from reflections.
  too metallic  Metallic 1 with a mid-grey base colour mirrors the sky at 20-50%
                (this project has no Lumen or SSR reflections, so metals see only
                the skylight): flat grey chrome, and bright lights blow it out.
                Here the base colour stays dark, so the reflection strength stays
                near a coated surface's ~4% whatever the metallic value.

    reflectance at normal incidence  F0 = lerp(0.08 x Specular, Base Color, Metallic)

Layers (Clear Coat shading model):
    01 Base        Base Color / Metallic / Specular
    02 Roughness   base roughness + an optional mean-neutral detail texture (subtle
                   scratches that only show inside highlights)     [Use Roughness Detail]
    03 Coat        Clear Coat / Clear Coat Roughness: a second, sharper reflection
                   on top, which draws the thin highlight lines along bevels
    04 Micro Normal  fine sandblast grain that breaks up highlights  [Use Micro Normal]

Geometry still has to carry bevels: the edge highlights in the reference come from
chamfered edges catching the light, which no material can add to a sharp-edged mesh.

Detail textures go through the house MF_4D_UVs (Tile U/V, Offset U/V, Rotation).
Re-running rebuilds the master in place; the reference instance is created once.

Run: editor Python console  py "<this file>"
     headless  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<this file>"
"""

import gc
import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import v4dm_graph as vg  # noqa: E402

MASTER_FOLDER = "/venue4DMaterial/Pico/Masters"
MASTER_NAME = "M_Pico_Metal"
MI_FOLDER = "/venue4DMaterial/Pico/Instances"
MI_NAME = "MI_Pico_Metal_Dark"
_TM = "/venue4DMaterial/Masters_V1/Materials/venue4D/Textures/Sources/TM/"
# Faint scratches in roughness only (mipped, so its average can be divided out).
ROUGH_DETAIL_DEFAULT = _TM + "T_MS_ScratchedPaintedMetal03_R"
# Sandblast grain. The TM normals are stored as plain 0-1 colour, not as UE normal
# maps, so this slot unpacks them (x2-1).
MICRO_NORMAL_DEFAULT = _TM + "T_MetalSandblasted01_N"

# Dark, slightly cool: the reference's unlit planes sit at ~#181C1F and its tint
# gets cooler toward the highlights (B-R +3 in the darks, +20 in the highlights).
BASE_COLOR = (0.028, 0.032, 0.040)
DEFAULTS = {
    "Metallic": 0.6, "Specular": 0.5, "Roughness": 0.42,
    "Roughness Detail Amount": 0.08, "Clear Coat": 0.6, "Clear Coat Roughness": 0.14,
    "Micro Normal Strength": 0.15,
}

G_BASE, G_ROUGH, G_COAT, G_NORMAL = "01 Base", "02 Roughness", "03 Coat", "04 Micro Normal"


def _build_graph(g):
    mp = unreal.MaterialProperty
    d = DEFAULTS

    # -- 02 Roughness (+ detail, shared with the coat) ----------------------
    x0 = -2800
    det_uv = g.uvs("Roughness Detail", G_ROUGH, 20, x0, 0, (3.0, 3.0))
    det = g.texture("Roughness Detail Texture", ROUGH_DETAIL_DEFAULT, G_ROUGH, 11, x0 + 700, 0,
                    "Grey roughness variation WITH MIPS; its average is divided out, so it moves "
                    "roughness up and down around Roughness without shifting it.")
    g.link(det_uv, det, "UVs")
    det_avg = g.texture_average("Roughness Detail Texture", ROUGH_DETAIL_DEFAULT, G_ROUGH, 11,
                                x0 + 700, 300)
    delta = g.op("Multiply", x0 + 1350, 100,
                 g.op("Multiply", x0 + 1150, 100,
                      g.op("Subtract", x0 + 950, 100, (det, "R"), (det_avg, "R")),
                      g.scalar("Roughness Detail Amount", d["Roughness Detail Amount"], G_ROUGH, 12,
                               x0 + 950, 250,
                               "Largest roughness change the detail makes (both layers). Scratches "
                               "only show inside reflections, so this reads as refinement, not dirt.",
                               0.0, 0.3)),
                 None, const_b=2.0)
    detail = g.label(g.switch("Use Roughness Detail", G_ROUGH, 10, x0 + 1550, 100, delta,
                              g.node("Constant", x0 + 1350, 250, r=0.0),
                              "Off: the detail texture is not sampled.", default=True),
                     "02 ROUGHNESS DETAIL: mean-neutral offset")
    rough = g.unary("Saturate", x0 + 2000, 20, g.op(
        "Add", x0 + 1800, 20,
        g.scalar("Roughness", d["Roughness"], G_ROUGH, 1, x0 + 1550, -60,
                 "Base layer. ~0.4 spreads reflections into broad soft gradients across flat "
                 "planes; much lower and the planes mirror the environment.", 0.0, 1.0),
        detail))
    coat_rough = g.unary("Saturate", x0 + 2000, 180, g.op(
        "Add", x0 + 1800, 180,
        g.scalar("Clear Coat Roughness", d["Clear Coat Roughness"], G_COAT, 2, x0 + 1550, 300,
                 "Keep low (0.1-0.2): this is the crisp line on each bevel.", 0.0, 1.0),
        detail))

    # -- 04 Micro Normal ---------------------------------------------------
    y1 = 900
    n_uv = g.uvs("Micro Normal", G_NORMAL, 20, x0, y1, (8.0, 8.0))
    n_tex = g.texture("Micro Normal Texture", MICRO_NORMAL_DEFAULT, G_NORMAL, 11, x0 + 700, y1,
                      "A 0-1 packed normal texture (compression Default, sRGB off), like the TM "
                      "set. A texture imported as a UE normal map needs a different slot type.")
    g.link(n_uv, n_tex, "UVs")
    unpacked = g.op("Subtract", x0 + 1150, y1,
                    g.op("Multiply", x0 + 950, y1, (n_tex, "RGB"), None, const_b=2.0),
                    None, const_b=1.0)
    n_xy = g.op("Multiply", x0 + 1350, y1,
                g.unary("ComponentMask", x0 + 1150, y1 + 140, unpacked, r=True, g=True, b=False, a=False),
                g.scalar("Micro Normal Strength", d["Micro Normal Strength"], G_NORMAL, 12,
                         x0 + 1150, y1 + 260, "0 = flat. Keep subtle: it breaks up highlights; "
                         "strong values read as sandpaper.", 0.0, 1.0))
    n_z = g.unary("ComponentMask", x0 + 1350, y1 + 160, unpacked, r=False, g=False, b=True, a=False)
    micro = g.unary("Normalize", x0 + 1750, y1, g.op("AppendVector", x0 + 1550, y1, n_xy, n_z))
    normal = g.label(g.switch("Use Micro Normal", G_NORMAL, 10, x0 + 1950, y1, micro,
                              g.node("Constant3Vector", x0 + 1750, y1 + 160,
                                     constant=unreal.LinearColor(0.0, 0.0, 1.0, 0.0)),
                              "Off: the normal texture is not sampled.", default=True),
                     "04 MICRO NORMAL: grain in the highlights")

    # -- 01 Base, 03 Coat -> one MakeMaterialAttributes (the clear-coat pins are
    # only reachable that way from Python) -----------------------------------
    x2 = -700
    g.mat.set_editor_property("use_material_attributes", True)
    attrs = g.label(g.node("MakeMaterialAttributes", -250, 0), "Outputs (Clear Coat shading model)")
    g.link(g.color("Base Color", BASE_COLOR, G_BASE, 1, x2, -420,
                   "Keep it dark (linear under ~0.06). With Metallic it is also the reflection "
                   "colour: F0 = lerp(0.08 x Specular, Base Color, Metallic). A bright base with "
                   "high Metallic mirrors the sky and goes grey chrome."), attrs, "BaseColor")
    g.link(g.scalar("Metallic", d["Metallic"], G_BASE, 2, x2, -240,
                    "~0.6 removes most of the diffuse (no flat grey under the key light) and "
                    "tints the reflections with the base colour, while the dark base keeps them "
                    "dim.", 0.0, 1.0), attrs, "Metallic")
    g.link(g.scalar("Specular", d["Specular"], G_BASE, 3, x2, -160,
                    "Dielectric reflectance; 0.5 = 4%.", 0.0, 1.0), attrs, "Specular")
    g.link(rough, attrs, "Roughness")
    g.link(g.scalar("Clear Coat", d["Clear Coat"], G_COAT, 1, x2, 260,
                    "Strength of the sharp top reflection. 0 = satin only.", 0.0, 1.0),
           attrs, "ClearCoat")
    g.link(coat_rough, attrs, "ClearCoatRoughness")
    g.link(normal, attrs, "Normal")
    g.output(attrs, mp.MP_MATERIAL_ATTRIBUTES)


def build():
    mat, created, g = vg.rebuild_master(MASTER_FOLDER, MASTER_NAME,
                                        unreal.MaterialShadingModel.MSM_CLEAR_COAT, _build_graph)
    mi, mi_created = vg.ensure_instance(MI_FOLDER, MI_NAME, mat,
                                        vectors={"Base Color": BASE_COLOR}, scalars=DEFAULTS)
    unreal.log("v4dm_pico_metal: %s %s (%d nodes), %s %s" % (
        "created" if created else "rebuilt", mat.get_path_name(), g.created,
        "created" if mi_created else "kept", mi.get_path_name()))


if __name__ == "__main__":
    build()
    gc.collect()
