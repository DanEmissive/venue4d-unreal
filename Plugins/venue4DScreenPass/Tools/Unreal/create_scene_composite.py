import unreal
lib=unreal.MaterialEditingLibrary
path='/venue4DScreenPass/Materials/M_ScreenPassSceneComposite'
asset=unreal.load_asset(path)
if asset is None:asset=unreal.AssetToolsHelpers.get_asset_tools().create_asset(path.rsplit('/',1)[1],path.rsplit('/',1)[0],unreal.Material,unreal.MaterialFactoryNew())
asset.set_editor_property('material_domain',unreal.MaterialDomain.MD_POST_PROCESS)
asset.set_editor_property('blendable_location',unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
lib.delete_all_material_expressions(asset)
node=lib.create_material_expression(asset,unreal.MaterialExpressionCustom,0,0)
node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
node.set_editor_property('code',r'''
float aspect=ViewSize.x/max(ViewSize.y,1);
float2 size=float2(1,aspect/max(OverlayAspect,0.0001));
if(size.y>1)size/=size.y;
if(Cover>0.5)size/=min(size.x,size.y);
float2 uv=(UV.xy-0.5)/size+0.5;
float4 pixel=Texture2DSampleLevel(OverlayTexture,OverlayTextureSampler,uv,0);
float a=saturate(pixel.a)*(all(uv>=0)&&all(uv<=1));
float3 display=saturate(pixel.rgb/max(pixel.a,0.00001));
float3 sceneLinear=lerp(display/12.92,pow((display+0.055)/1.055,2.4),step(0.04045,display));
return Scene.rgb*(1-a)+sceneLinear*a*Exposure;
''')
names=['Scene','OverlayTexture','UV','ViewSize','Exposure','OverlayAspect','Cover']
inputs=[]
for name in names:
    x=unreal.CustomInput();x.set_editor_property('input_name',name);inputs.append(x)
node.set_editor_property('inputs',inputs)
for i,name in enumerate(names):
    output=''
    if name=='Scene':
        p=lib.create_material_expression(asset,unreal.MaterialExpressionSceneTexture,-400,i*140);p.set_editor_property('scene_texture_id',unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0);output='Color'
    elif name=='OverlayTexture':
        p=lib.create_material_expression(asset,unreal.MaterialExpressionTextureObjectParameter,-400,i*140);p.set_editor_property('parameter_name',name);p.set_editor_property('texture',unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
    elif name=='UV':
        p=lib.create_material_expression(asset,unreal.MaterialExpressionScreenPosition,-400,i*140);output='ViewportUV'
    elif name in ('ViewSize','Exposure'):
        p=lib.create_material_expression(asset,unreal.MaterialExpressionViewProperty,-400,i*140);p.set_editor_property('property',unreal.MaterialExposedViewProperty.MEVP_VIEW_SIZE if name=='ViewSize' else unreal.MaterialExposedViewProperty.MEVP_PRE_EXPOSURE)
    else:
        p=lib.create_material_expression(asset,unreal.MaterialExpressionScalarParameter,-400,i*140);p.set_editor_property('parameter_name',name);p.set_editor_property('default_value',1 if name=='OverlayAspect' else 0)
    assert lib.connect_material_expressions(p,output,node,name),(name,output)
assert lib.connect_material_property(node,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(asset)
assert unreal.ScreenPassMaterialBuildLibrary.finalize_generated_material(asset),'Composite shader compile failed'
assert unreal.EditorAssetLibrary.save_loaded_asset(asset)
print('SCREENPASS_COMPOSITE_MATERIAL_READY')


