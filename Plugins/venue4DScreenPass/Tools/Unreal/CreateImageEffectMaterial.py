import unreal
path='/venue4DScreenPass/Materials/M_ScreenPassImageEffect'
asset=unreal.load_asset(path)
if asset is None:
 asset=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_ScreenPassImageEffect','/venue4DScreenPass/Materials',unreal.Material,unreal.MaterialFactoryNew())
asset.set_editor_property('material_domain',unreal.MaterialDomain.MD_UI)
asset.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ALPHA_COMPOSITE)
lib=unreal.MaterialEditingLibrary
lib.delete_all_material_expressions(asset)
node=lib.create_material_expression(asset,unreal.MaterialExpressionCustom,0,0)
node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
node.set_editor_property('code',r"""
float2 srcUV=(UV*(SourceSize.xy+2*SourceSize.z)-SourceSize.z)/SourceSize.xy;
float4 image=Texture2DSampleLevel(Original,OriginalSampler,srcUV,0);
float inBounds=all(srcUV>=0)&&all(srcUV<=1);
float a=image.a*inBounds;float3 rgb=image.rgb;
if(Mode>0.5)rgb=EffectColor.rgb;
else rgb*=EffectColor.rgb;
if(Mode>1.5){
 float4 field=Texture2DSampleLevel(Distance,DistanceSampler,UV,0);
 float2 encoded=lerp(field.rg,field.ba,Exterior);
 float d=(dot(encoded,float2(65280,255))-32768)/16;
 float low=Alignment<-.5?-Width:(Alignment>.5?0:-Width*.5);
 float high=low+Width;float aa=max(fwidth(d),.25);
 a=saturate((d-low)/aa+.5)*saturate((high-d)/aa+.5)*(Width>0);
}
a*=EffectColor.a;return float4(rgb*a,a);
""")
names=['Original','Distance','UV','SourceSize','EffectColor','Mode','Width','Alignment','Exterior']
inputs=[]
for name in names:
 item=unreal.CustomInput();item.set_editor_property('input_name',name);inputs.append(item)
node.set_editor_property('inputs',inputs)
for i,name in enumerate(names):
 if name in ['Original','Distance']:
  p=lib.create_material_expression(asset,unreal.MaterialExpressionTextureObjectParameter,-400,i*170)
  p.set_editor_property('parameter_name',name);p.set_editor_property('texture',unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'));out=''
 elif name=='UV':
  p=lib.create_material_expression(asset,unreal.MaterialExpressionTextureCoordinate,-400,i*170);out=''
 elif name in ['SourceSize','EffectColor']:
  p=lib.create_material_expression(asset,unreal.MaterialExpressionVectorParameter,-400,i*170);p.set_editor_property('parameter_name',name)
  p.set_editor_property('default_value',unreal.LinearColor(1,1,128,0) if name=='SourceSize' else unreal.LinearColor(1,1,1,1));out='RGBA'
 else:
  p=lib.create_material_expression(asset,unreal.MaterialExpressionScalarParameter,-400,i*170);p.set_editor_property('parameter_name',name);out=''
 assert lib.connect_material_expressions(p,out,node,name)
for y,name in [(0,'rgb'),(180,'alpha')]:
 mask=lib.create_material_expression(asset,unreal.MaterialExpressionComponentMask,250,y)
 for channel in ['r','g','b']:mask.set_editor_property(channel,name=='rgb')
 mask.set_editor_property('a',name=='alpha');assert lib.connect_material_expressions(node,'',mask,'')
 assert lib.connect_material_property(mask,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR if name=='rgb' else unreal.MaterialProperty.MP_OPACITY)
errors=lib.recompile_material(asset);assert not errors,str(errors)
assert unreal.ScreenPassMaterialBuildLibrary.finalize_generated_material(asset)
assert unreal.EditorAssetLibrary.save_loaded_asset(asset)
print('OVERLAY_IMAGE_EFFECT_MATERIAL_READY')

