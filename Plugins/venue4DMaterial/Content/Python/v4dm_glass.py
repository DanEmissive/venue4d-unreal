"""venue4D Materials - tinted glass master (MSB_Glass, and the unreferenced M_4D_SS_Glass twin).

Rebuilt 2026-09-30 as a legacy Thin Translucent material when the project turned Substrate off
(ADR 0007). The previous graph was a Substrate slab (SubstrateSlabBSDF + TransmittanceToMFP,
blend mode TranslucentColoredTransmittance), which does not compile without r.Substrate.

Parameter names are kept exactly, so the one instance in use (Pack_BigSpeaker's
MISB_Glass_Fogged) keeps its overrides:

    Diffuse Albedo        surface colour (black = pure glass)
    Transmittance Color   tint seen through the glass, per 4 cm of thickness
    Thickness             cm; the tint is raised to Thickness / 4 cm (Beer-Lambert style)
    Refraction (IOR)      1.4 default, blended in by Fresnel like the original
    Roughness             0.1 default
    ColorIndex / TeamIndex / UseDataDrivenColor
                          house team colour for the tint through MF_4D_TeamColor

New: Reflection Opacity (0.1) - how much of the surface shows at a straight-on angle; Fresnel
raises it to 1 at grazing angles so the glass reads as a reflective pane.

Shading: Thin Translucent (coloured transmittance without Substrate), Surface ForwardShading
lighting so the pane takes Lumen/SSR reflections, IOR refraction.

Run: editor Python console  py "<this file>"
     headless  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<this file>"
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import v4dm_graph as vg  # noqa: E402

MASTERS = [
    ("/venue4DMaterial/Masters/Materials/Glass/Materials", "MSB_Glass"),
    ("/venue4DMaterial/Masters_V1/Materials/venue4D/Masters", "M_4D_SS_Glass"),
]
INSTANCES = [
    "/Game/Online/Pack_BigSpeaker/Assets/Materials/Instance/MISB_Glass_Fogged",
]
TEAM_COLOR_FUNCTION = "/venue4DMaterial/Collections/MF_4D_TeamColor"
REFERENCE_THICKNESS_CM = 0.04  # the original default; tint is authored per this thickness

G_GLASS, G_TEAM = "01 Glass", "02 Team Color"


def _build_graph(g):
    mp = unreal.MaterialProperty
    mat = g.mat
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    # "Surface ForwardShading" in the editor UI; the Python enum keeps the older name.
    mat.set_editor_property("translucency_lighting_mode",
                            unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    mat.set_editor_property("refraction_method", unreal.RefractionMode.RM_INDEX_OF_REFRACTION)
    mat.set_editor_property("screen_space_reflections", True)
    mat.set_editor_property("two_sided", False)

    team_fn = unreal.load_asset(TEAM_COLOR_FUNCTION)
    if team_fn is None:
        raise RuntimeError("missing " + TEAM_COLOR_FUNCTION)

    x0 = -2200
    # -- 01 Glass ----------------------------------------------------------
    albedo = g.color("Diffuse Albedo", (0.0, 0.0, 0.0), G_GLASS, 1, x0, -400,
                     "Surface colour. Black for clear glass.")
    tint = g.color("Transmittance Color", (0.302634, 0.514696, 0.9), G_GLASS, 2, x0, -200,
                   "Tint seen through the pane, at the reference thickness (4 cm).")
    thickness = g.scalar("Thickness", REFERENCE_THICKNESS_CM, G_GLASS, 3, x0, 0,
                         "cm. Thicker glass = deeper tint.", 0.0, 1.0)
    ior = g.scalar("Refraction (IOR)", 1.4, G_GLASS, 4, x0, 120, "", 1.0, 2.0)
    roughness = g.scalar("Roughness", 0.1, G_GLASS, 5, x0, 240, "", 0.0, 1.0)
    reflect_opacity = g.scalar("Reflection Opacity", 0.1, G_GLASS, 6, x0, 360,
                               "Surface visibility straight on; Fresnel takes it to 1 at grazing angles.",
                               0.0, 1.0)

    # -- 02 Team Color: the tint can come from the house team colours ----------
    data_driven = g.scalar("UseDataDrivenColor", 0.0, G_TEAM, 10, x0, 600,
                           "1 = tint from MPC_4D_TeamColor (house team colours); 0 = Transmittance Color.",
                           0.0, 1.0)
    team_index = g.scalar("TeamIndex", 0.0, G_TEAM, 11, x0, 680, "0 = Team A, 1 = Team B.", 0.0, 1.0)
    color_index = g.scalar("ColorIndex", 0.0, G_TEAM, 12, x0, 760,
                           "0 Primary, 1 Secondary, 2 Accent, 3 Text.", 0.0, 3.0)
    team = g.node("MaterialFunctionCall", x0 + 450, -200)
    team.set_editor_property("material_function", team_fn)
    g.link(tint, team, "In")
    g.link(color_index, team, "ColorIndex")
    g.link(team_index, team, "TeamIndex")
    g.link(data_driven, team, "UseDataDrivenColor")

    # transmittance = tint ^ (Thickness / reference)
    x1 = x0 + 900
    exponent = g.op("Divide", x1, 0, thickness,
                    g.node("Constant", x1 - 200, 60, r=REFERENCE_THICKNESS_CM))
    transmittance = g.node("Power", x1 + 250, -200)
    g.link(team, transmittance, "Base")
    g.link(exponent, transmittance, "Exp")   # the pin is "Exp", not the property name "Exponent"
    thin = g.node("ThinTranslucentMaterialOutput", x1 + 550, -200)
    g.link(transmittance, thin, "TransmittanceColor")

    # Fresnel drives both the reflection coverage and how much of the IOR applies.
    fresnel = g.node("Fresnel", x1, 300, exponent=5.0, base_reflect_fraction=0.04)
    opacity = g.node("LinearInterpolate", x1 + 250, 300)
    g.link(reflect_opacity, opacity, "A")
    g.link(g.node("Constant", x1, 420, r=1.0), opacity, "B")
    g.link(fresnel, opacity, "Alpha")
    refraction = g.node("LinearInterpolate", x1 + 250, 520)
    g.link(g.node("Constant", x1, 560, r=1.0), refraction, "A")
    g.link(ior, refraction, "B")
    g.link(fresnel, refraction, "Alpha")

    g.output(albedo, mp.MP_BASE_COLOR)
    g.output(roughness, mp.MP_ROUGHNESS)
    g.output(opacity, mp.MP_OPACITY)
    g.output(refraction, mp.MP_REFRACTION)


def _refresh_instances():
    mel = unreal.MaterialEditingLibrary
    for path in INSTANCES:
        mi = unreal.load_asset(path)
        if mi is None:
            unreal.log_warning("v4dm_glass: instance not found: " + path)
            continue
        mel.update_material_instance(mi)
        overrides = []
        for prop in ("scalar_parameter_values", "vector_parameter_values"):
            for v in mi.get_editor_property(prop):
                overrides.append(str(v.get_editor_property("parameter_info").get_editor_property("name")))
        unreal.log("v4dm_glass: refreshed %s (overrides: %s)" % (path, ", ".join(overrides) or "none"))
        unreal.EditorAssetLibrary.save_loaded_asset(mi, True)


def main():
    for folder, name in MASTERS:
        mat, created, g = vg.rebuild_master(folder, name, unreal.MaterialShadingModel.MSM_THIN_TRANSLUCENT,
                                            _build_graph)
        unreal.log("v4dm_glass: %s %s/%s (%d nodes)" % ("created" if created else "rebuilt", folder, name, g.created))
    _refresh_instances()


if __name__ == "__main__":
    main()
