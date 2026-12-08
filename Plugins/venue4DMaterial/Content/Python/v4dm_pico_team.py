"""Pico set — house team colour for the Pico masters (M_Pico_LED, M_Pico_Graphic, M_Pico_Logo).

MF_4D_TeamColor (reads MPC_4D_TeamColor, the collection the playout writes) driven by the house
data-driven controls, as on M_4D_Unlit and the other venue4D masters: scalar parameters shown as
dropdowns of the E_* enums (the value is the entry index), in the "venue4D Data" group.

    UseDataDrivenColor   E_UseDataDriven   False / True
    TeamIndex            E_TeamIndex       Team A / Team B
    ColorIndex ...       E_ColorIndex      Primary / Secondary / Accent / Light / Text

Pico-only: the shared v4dm_graph helpers are left as they are.
"""

import unreal

TEAM_COLOR_FUNCTION = "/venue4DMaterial/Collections/MF_4D_TeamColor"
DATA_GROUP = "venue4D Data"
ENUM_USE_DATA_DRIVEN = "/venue4DMaterial/Collections/E_UseDataDriven"
ENUM_TEAM_INDEX = "/venue4DMaterial/Collections/E_TeamIndex"
ENUM_COLOR_INDEX = "/venue4DMaterial/Collections/E_ColorIndex"


def enum_scalar(g, name, default, enum_path, group, prio, x, y, desc=""):
    """Scalar parameter shown as a dropdown of an enum's entries; the value is the entry index."""
    enum = unreal.load_asset(enum_path)
    if enum is None:
        raise RuntimeError("missing " + enum_path)
    expr = g.scalar(name, default, group, prio, x, y, desc)
    expr.set_editor_property("control_type", unreal.MaterialScalarParameterControlType.ENUMERATION)
    expr.set_editor_property("enumeration", enum)
    return expr


def data_controls(g, x, y):
    """UseDataDrivenColor (False/True) and TeamIndex (Team A/B) in the venue4D Data group.
    Returns (use_data_driven, team_index)."""
    return (enum_scalar(g, "UseDataDrivenColor", 0.0, ENUM_USE_DATA_DRIVEN, DATA_GROUP, 0, x, y,
                        "True: the colour comes from the house team colours (MPC_4D_TeamColor)."),
            enum_scalar(g, "TeamIndex", 0.0, ENUM_TEAM_INDEX, DATA_GROUP, 1, x, y + 80,
                        "Which team's colours."))


def color_index(g, name, default, prio, x, y, desc=""):
    """A ColorIndex dropdown (Primary / Secondary / Accent / Text) in the venue4D Data group."""
    return enum_scalar(g, name, default, ENUM_COLOR_INDEX, DATA_GROUP, prio, x, y, desc)


def team_color(g, manual, color_idx, team_index, use_data_driven, x, y):
    """MF_4D_TeamColor: `manual` while UseDataDrivenColor is False, else the house team colour."""
    fn = unreal.load_asset(TEAM_COLOR_FUNCTION)
    if fn is None:
        raise RuntimeError("missing " + TEAM_COLOR_FUNCTION)
    call = g.node("MaterialFunctionCall", x, y)
    call.set_editor_property("material_function", fn)
    g.link(manual, call, "In")
    g.link(color_idx, call, "ColorIndex")
    g.link(team_index, call, "TeamIndex")
    g.link(use_data_driven, call, "UseDataDrivenColor")
    return call
