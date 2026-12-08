import unreal
path='/venue4DScreenPass/Materials/M_ScreenPassAlphaMatte'
asset=unreal.load_asset(path)
if asset is None:
 asset=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_ScreenPassAlphaMatte','/venue4DScreenPass/Materials',unreal.Material,unreal.MaterialFactoryNew())
asset.set_editor_property('material_domain',unreal.MaterialDomain.MD_UI)
asset.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ALPHA_COMPOSITE)
lib=unreal.MaterialEditingLibrary

def expression(cls,x,y):
 for node in lib.get_material_expressions(asset):
  if isinstance(node,cls) and tuple(lib.get_material_expression_node_position(node))==(x,y):return node
 return lib.create_material_expression(asset,cls,x,y)

node=expression(unreal.MaterialExpressionCustom,0,0)
node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
node.set_editor_property('code','float a=0; int n=(int)Samples; for(int y=0;y<n;y++){for(int x=0;x<n;x++){float2 delta=(float2(x,y)+0.5)/Samples-0.5; a+=Texture2DSampleLevel(MatteTex,MatteTexSampler,UV+delta*PixelSize.xy,0).a;}} a=saturate(a/(Samples*Samples)); return Foreground*lerp(a,1-a,Inverted);')
inputs=[]
for name in ['Foreground','MatteTex','UV','PixelSize','Samples','Inverted']:
 item=unreal.CustomInput();item.set_editor_property("input_name",name);inputs.append(item)
node.set_editor_property("inputs",inputs)
for i,name in enumerate(['Foreground']):
 p=expression(unreal.MaterialExpressionTextureSampleParameter2D,-350,i*220)
 p.set_editor_property('parameter_name',name);p.set_editor_property('texture',unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
 assert lib.connect_material_expressions(p,'RGBA',node,name)
p=expression(unreal.MaterialExpressionTextureObjectParameter,-350,220);p.set_editor_property('parameter_name','MatteTex');p.set_editor_property('texture',unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
assert lib.connect_material_expressions(p,'',node,'MatteTex')
p=expression(unreal.MaterialExpressionTextureCoordinate,-350,560);assert lib.connect_material_expressions(p,'',node,'UV')
p=expression(unreal.MaterialExpressionVectorParameter,-350,680);p.set_editor_property('parameter_name','PixelSize');p.set_editor_property('default_value',unreal.LinearColor(1/2048,1/2048,0,0));assert lib.connect_material_expressions(p,'RGBA',node,'PixelSize')
p=expression(unreal.MaterialExpressionScalarParameter,-350,800);p.set_editor_property('parameter_name','Samples');p.set_editor_property('default_value',2);assert lib.connect_material_expressions(p,'',node,'Samples')
p=expression(unreal.MaterialExpressionScalarParameter,-350,440);p.set_editor_property('parameter_name','Inverted');p.set_editor_property('default_value',0)
assert lib.connect_material_expressions(p,'',node,'Inverted')
for y,name in [(0,'rgb'),(180,'alpha')]:
 mask=expression(unreal.MaterialExpressionComponentMask,250,y)
 for channel in ['r','g','b']:mask.set_editor_property(channel,name=='rgb')
 mask.set_editor_property('a',name=='alpha')
 assert lib.connect_material_expressions(node,'',mask,'')
 assert lib.connect_material_property(mask,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR if name=='rgb' else unreal.MaterialProperty.MP_OPACITY)
errors=lib.recompile_material(asset);assert not errors,str(errors)
assert unreal.ScreenPassMaterialBuildLibrary.finalize_generated_material(asset)
assert unreal.EditorAssetLibrary.save_loaded_asset(asset)
print('OVERLAY_ALPHA_MATTE_MATERIAL_READY')

