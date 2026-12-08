"""venue4D Material — shared helpers for the master-material builders (v4dm_*.py).

Graph wraps MaterialEditingLibrary: node creation, links (failures are collected,
not raised mid-build), typed parameters, and the house UV function MF_4D_UVs.
rebuild_master() creates or rebuilds a master in place and checks the result;
ensure_instance() creates a reference instance once.
"""

import unreal

UV_FUNCTION = "/venue4DMaterial/Masters_V1/Functions/MF_4D_UVs"


class Graph:
    """Thin wrapper over MaterialEditingLibrary that records failed links."""

    def __init__(self, mat):
        self.mat = mat
        self.mel = unreal.MaterialEditingLibrary
        self.failed = []
        self.created = 0
        self._uv_fn = None

    def node(self, cls, x, y, **props):
        expr = self.mel.create_material_expression(
            self.mat, getattr(unreal, "MaterialExpression" + cls), x, y)
        self.created += 1
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def link(self, src, dst, pin=""):
        """src is an expression or (expression, output name)."""
        expr, out = src if isinstance(src, tuple) else (src, "")
        if not self.mel.connect_material_expressions(expr, out, dst, pin):
            self.failed.append("%s[%s] -> %s[%s]" % (expr.get_name(), out, dst.get_name(), pin))

    def op(self, cls, x, y, a=None, b=None, **props):
        expr = self.node(cls, x, y, **props)
        if a is not None:
            self.link(a, expr, "A")
        if b is not None:
            self.link(b, expr, "B")
        return expr

    def unary(self, cls, x, y, src, **props):
        expr = self.node(cls, x, y, **props)
        self.link(src, expr)
        return expr

    def output(self, src, prop):
        expr, out = src if isinstance(src, tuple) else (src, "")
        if not self.mel.connect_material_property(expr, out, prop):
            self.failed.append("%s[%s] -> %s" % (expr.get_name(), out, prop))

    # -- parameters -------------------------------------------------------
    def scalar(self, name, default, group, prio, x, y, desc="", lo=0.0, hi=0.0):
        expr = self.node("ScalarParameter", x, y, parameter_name=name, default_value=default,
                         group=group, sort_priority=prio, desc=desc)
        if hi > lo:
            expr.set_editor_property("slider_min", lo)
            expr.set_editor_property("slider_max", hi)
        return expr

    def color(self, name, rgb, group, prio, x, y, desc=""):
        return self.node("VectorParameter", x, y, parameter_name=name,
                         default_value=unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0),
                         group=group, sort_priority=prio, desc=desc)

    def switch(self, name, group, prio, x, y, on, off, desc="", default=False):
        expr = self.node("StaticSwitchParameter", x, y, parameter_name=name, default_value=default,
                         group=group, sort_priority=prio, desc=desc)
        self.link(on, expr, "True")
        self.link(off, expr, "False")
        return expr

    def texture(self, name, path, group, prio, x, y, desc=""):
        tex = unreal.load_asset(path)
        expr = self.node("TextureSampleParameter2D", x, y, parameter_name=name,
                         group=group, sort_priority=prio, desc=desc)
        expr.set_editor_property("texture", tex)
        expr.set_editor_property("sampler_type", sampler_type(tex))
        return expr

    def texture_average(self, name, path, group, prio, x, y):
        """Second sample of a texture parameter at its smallest mip: the texture's average.
        Needs a texture with mips."""
        expr = self.texture(name, path, group, prio, x, y)
        expr.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL)
        expr.set_editor_property("const_mip_value", 16)  # clamps to the 1x1 mip
        return expr

    def uvs(self, prefix, group, prio, x, y, tile, offset_u=None, offset_v=None):
        """TexCoord0 -> MF_4D_UVs with '<prefix> Tile U/V', 'Offset U/V', 'Rotation'.

        offset_u/offset_v replace the plain Offset parameters (used for panning)."""
        if self._uv_fn is None:
            self._uv_fn = unreal.load_asset(UV_FUNCTION)
            if self._uv_fn is None:
                raise RuntimeError("missing " + UV_FUNCTION)
        call = self.node("MaterialFunctionCall", x + 450, y + 60)
        call.set_editor_property("material_function", self._uv_fn)
        self.link(self.node("TextureCoordinate", x + 200, y - 60), call, "TexCoord[0]")
        self.link(self.scalar(prefix + " Tile U", tile[0], group, prio, x, y), call, "Tiling U")
        self.link(self.scalar(prefix + " Tile V", tile[1], group, prio + 1, x, y + 80), call, "Tiling V")
        self.link(offset_u or self.scalar(prefix + " Offset U", 0.0, group, prio + 2, x, y + 160),
                  call, "Offset U")
        self.link(offset_v or self.scalar(prefix + " Offset V", 0.0, group, prio + 3, x, y + 240),
                  call, "Offset V")
        self.link(self.scalar(prefix + " Rotation", 0.0, group, prio + 4, x, y + 320,
                              "Turns: 0.25 = 90 degrees.", -1.0, 1.0), call, "Rotation")
        return call

    def label(self, expr, text):
        """Node comment bubble (Python can't size comment boxes, so layers are labelled)."""
        expr.set_editor_property("desc", text)
        return expr


def sampler_type(tex):
    st = unreal.MaterialSamplerType
    cs = unreal.TextureCompressionSettings
    comp, srgb = tex.get_editor_property("compression_settings"), tex.get_editor_property("srgb")
    if comp == cs.TC_NORMALMAP:
        return st.SAMPLERTYPE_NORMAL
    if comp == cs.TC_MASKS:
        return st.SAMPLERTYPE_MASKS
    if comp in (cs.TC_GRAYSCALE, cs.TC_ALPHA):
        return st.SAMPLERTYPE_GRAYSCALE if srgb else st.SAMPLERTYPE_LINEAR_GRAYSCALE
    return st.SAMPLERTYPE_COLOR if srgb else st.SAMPLERTYPE_LINEAR_COLOR


def ensure(folder, name, cls, factory):
    path = "%s/%s" % (folder, name)
    # Load from disk rather than asking the asset registry, which may still be
    # scanning plugin content early in a session (headless runs especially).
    existing = unreal.load_asset(path)
    if existing is not None:
        return existing, False
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, cls, factory)
    if asset is None:
        raise RuntimeError("could not create " + path)
    return asset, True


def clear(mat):
    """Delete every expression. Works on a copied list: delete_all_material_expressions
    walks the material's own array while deleting from it and skips nodes."""
    mel = unreal.MaterialEditingLibrary
    for _ in range(8):
        exprs = list(mel.get_material_expressions(mat))
        if not exprs:
            return
        for expr in exprs:
            mel.delete_material_expression(mat, expr)
    raise RuntimeError("could not clear " + mat.get_path_name())


def rebuild_master(folder, name, shading_model, build_graph):
    """Create or rebuild a master in place; build_graph(Graph) adds the nodes.

    Raises if any link failed or the node count doesn't match what was built."""
    mel = unreal.MaterialEditingLibrary
    mat, created = ensure(folder, name, unreal.Material, unreal.MaterialFactoryNew())
    if not created:
        clear(mat)
    mat.set_editor_property("shading_model", shading_model)
    g = Graph(mat)
    build_graph(g)
    if g.failed:
        raise RuntimeError("%d links failed:\n  %s" % (len(g.failed), "\n  ".join(g.failed)))
    count = len(mel.get_material_expressions(mat))
    if count != g.created:
        raise RuntimeError("graph has %d expressions, built %d" % (count, g.created))
    mel.recompile_material(mat)
    _save(mat)
    return mat, created, g


def ensure_instance(folder, name, parent, vectors=None, scalars=None):
    """Create a reference instance once; overrides are only written on creation."""
    mel = unreal.MaterialEditingLibrary
    mi, created = ensure(folder, name, unreal.MaterialInstanceConstant,
                         unreal.MaterialInstanceConstantFactoryNew())
    if created:
        mel.set_material_instance_parent(mi, parent)
        for key, rgb in (vectors or {}).items():
            mel.set_material_instance_vector_parameter_value(
                mi, key, unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        for key, value in (scalars or {}).items():
            mel.set_material_instance_scalar_parameter_value(mi, key, value)
        mel.update_material_instance(mi)
        _save(mi)
    return mi, created


def _save(asset):
    """Save or raise. A save fails when another editor has the package loaded (it keeps
    the file open), and the in-memory rebuild would otherwise be reported as done."""
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError("could not save %s: is it loaded in another Unreal editor? Close it there, "
                           "or run this builder from that editor's Python console instead."
                           % asset.get_path_name())
