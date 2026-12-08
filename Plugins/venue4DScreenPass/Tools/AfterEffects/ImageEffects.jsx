if(typeof screenPassHash==="undefined")$.evalFile(new File(($.global.venueOverlayToolRoot||new File($.fileName).parent.fsName)+"/ScreenPassHash.jsx"));
// Explicit symbolic image effects. Contour paths are disposable AE-only previews.
function readVenueImagePreview(path){
 var file=new File(path);if(!file.exists||!file.open("r"))throw new Error("Prepare the PNG with PrepareImagePreview.py first: "+path);
 var data;try{data=JSON.parse(file.read());}finally{file.close();}
 var source=screenPassSourceFile(data.source);if(data.version!==1||!source.exists||!data.sourceSHA256||screenPassFileHash(source)!==data.sourceSHA256)throw new Error("PNG changed or preview is stale; run PrepareImagePreview.py again");return data;
}
function venueImagePreviewSignature(layer){
 var group=layer.property("ADBE Root Vectors Group"),effects=layer.property("ADBE Effect Parade");
 function tree(p){var out=[p.matchName,p.enabled];if(p.numProperties){for(var i=1;i<=p.numProperties;i++)out.push(tree(p.property(i)));}else{
  if(p.numKeys)throw new Error("Animate layer transforms, not preview internals");
  out.push(p.expressionEnabled?p.expression:"");
  try{var v=p.valueAtTime(0,true);if(v&&v.vertices)out.push(v.vertices,v.inTangents,v.outTangents,v.closed);else out.push(v);}catch(e){out.push("unreadable");}
 }return out;}
 return JSON.stringify([group?tree(group):null,effects?tree(effects):null]);
}
function setVenueImageEffect(layer,options,preview){
 var mode=options.mode||"original",binding=options.binding||"Logo",color=options.color||[1,1,1],width=options.width===undefined?4:options.width;
 var alignment=options.alignment||"center",contours=options.contours||"all";
 for(var ci=0;ci<3;ci++)if(!isFinite(color[ci])||color[ci]<0||color[ci]>1)throw new Error("Effect color must be finite RGB in 0..1");
 if(mode==="original"&&(color[0]!==1||color[1]!==1||color[2]!==1))throw new Error("Original AE image mode requires white tint; colored tint remains a local Unreal override");
 if(!/^[A-Za-z0-9_.-]{1,64}$/.test(binding)||!/^(original|silhouette|outline)$/.test(mode)||!isFinite(width)||width<0||width>64)throw new Error("Invalid image effect settings");
 if(alignment!=="center")throw new Error("AE preview v1 supports center alignment; inside/outside preview is not accepted yet");
 if(contours!=="all"&&contours!=="exterior")throw new Error("Choose all or exterior contours");
 if(layer.parent||layer.threeDLayer)throw new Error("Image effects require an unparented 2D layer");
 var groups=layer.property("ADBE Root Vectors Group");
 if(mode==="outline"&&layer.property("ADBE Effect Parade").numProperties)throw new Error("Outline preview needs a layer with no extra effects");
 if(mode==="outline"){
  if(!groups)throw new Error("Outline preview needs a shape layer; use a new shape layer with the source PNG's anchor and transforms");
  while(groups.numProperties)groups.property(groups.numProperties).remove();
  var paths=preview[contours];
  for(var i=0;i<paths.length;i++){
   var group=groups.addProperty("ADBE Vector Group"),contents=group.property("ADBE Vectors Group");group.name="Generated contour "+(i+1);
   var p=contents.addProperty("ADBE Vector Shape - Group"),s=new Shape();s.vertices=paths[i];s.inTangents=[];s.outTangents=[];s.closed=true;
   for(var j=0;j<paths[i].length;j++){s.inTangents.push([0,0]);s.outTangents.push([0,0]);}p.property("ADBE Vector Shape").setValue(s);
   var stroke=contents.addProperty("ADBE Vector Graphic - Stroke");stroke.property("ADBE Vector Stroke Color").setValue(color);stroke.property("ADBE Vector Stroke Width").expression=String(width)+" / (transform.scale[0] / 100)";
   stroke.property("ADBE Vector Stroke Line Join").setValue(2);
  }
 }else{
  if(groups||!layer.source||!layer.source.file||layer.source.file.fsName.toLowerCase()!==screenPassSourceFile(preview.source).fsName.toLowerCase())throw new Error("Original/silhouette requires the prepared source PNG layer");
  var effects=layer.property("ADBE Effect Parade");if(effects.numProperties===1&&layer.comment.indexOf("V4D_IMAGE_EFFECT_V1:")===0&&effects.property(1).matchName==="ADBE Fill"&&effects.property(1).name==="V4D Image Silhouette Preview")effects.property(1).remove();if(effects.numProperties)throw new Error("Use a clean PNG layer; unsupported effects are not removed automatically");
  if(mode==="silhouette"){var fill=effects.addProperty("ADBE Fill");fill.name="V4D Image Silhouette Preview";fill.property("ADBE Fill-0002").setValue(color);}
 }
 var meta={version:1,source:screenPassRelativeSource(screenPassSourceFile(preview.source).fsName),sourceSHA256:preview.sourceSHA256,size:preview.size,alphaBounds:preview.alphaBounds,sourceLength:preview.sourceLength,sourceModified:preview.sourceModified,binding:binding,mode:mode,color:color,width:width,alignment:alignment,contours:contours};
 meta.previewSignature=venueImagePreviewSignature(layer);layer.comment="V4D_IMAGE_EFFECT_V1:"+JSON.stringify(meta);return meta;
}
function venueImageEffectMetadata(layer){
 var prefix="V4D_IMAGE_EFFECT_V1:";if(!layer.comment||layer.comment.indexOf(prefix)!==0)return null;
 var meta=JSON.parse(layer.comment.substring(prefix.length));
 if(meta.version!==1||meta.previewSignature!==venueImagePreviewSignature(layer))throw new Error(layer.name+": generated preview was edited; rebuild it with the image-effect helper");
 if(meta.mode!=="outline"&&(!layer.source||!layer.source.file||layer.source.file.fsName.toLowerCase()!==screenPassSourceFile(meta.source).fsName.toLowerCase()))throw new Error(layer.name+": layer footage differs from its shared binding; refresh the binding");
 var source=screenPassSourceFile(meta.source);if(!source.exists||!meta.sourceSHA256||screenPassFileHash(source)!==meta.sourceSHA256)throw new Error(layer.name+": PNG changed; refresh the prepared preview and binding before export");
 meta.source=source.fsName;return meta;
}


function replaceVenueSharedImage(comp,binding,preview){
 var targets=[],prefix="V4D_IMAGE_EFFECT_V1:";
 for(var i=1;i<=comp.numLayers;i++){
  var l=comp.layer(i);if(!l.comment||l.comment.indexOf(prefix)!==0)continue;
  var m=venueImageEffectMetadata(l);if(m.binding!==binding)continue;
  if(!m.alphaBounds)throw new Error("Refresh existing effect metadata before changing the shared PNG");
  var anchor=l.transform.anchorPoint,scale=l.transform.scale;
  if(anchor.numKeys||anchor.expressionEnabled||scale.expressionEnabled)throw new Error(l.name+": replacement currently requires a static anchor and expression-free scale");
  if(m.mode==="outline"&&m.alignment!=="center")throw new Error("Only centered outline AE previews are accepted");
  targets.push({id:l.id,meta:m});
 }
 if(!targets.length)throw new Error("No layers use shared binding "+binding);
 var footage=null;for(var i=1;i<=app.project.numItems;i++){var item=app.project.item(i);if(item.file&&item.file.fsName.toLowerCase()===screenPassSourceFile(preview.source).fsName.toLowerCase()){footage=item;break;}}
 if(!footage)footage=app.project.importFile(new ImportOptions(screenPassSourceFile(preview.source)));
 footage.mainSource.alphaMode=AlphaMode.STRAIGHT;
 for(var i=0;i<targets.length;i++){
  var target=targets[i],l=null;for(var j=1;j<=comp.numLayers;j++)if(comp.layer(j).id===target.id){l=comp.layer(j);break;}
  var m=target.meta,a=m.alphaBounds,b=preview.alphaBounds;
  var r=Math.min((a[2]-a[0])/(b[2]-b[0]),(a[3]-a[1])/(b[3]-b[1]));
  var origin=[a[0]+((a[2]-a[0])-(b[2]-b[0])*r)/2-b[0]*r,a[1]+((a[3]-a[1])-(b[3]-b[1])*r)/2-b[1]*r];
  var anchor=l.transform.anchorPoint.value,scale=l.transform.scale;
  l.transform.anchorPoint.setValue([(anchor[0]-origin[0])/r,(anchor[1]-origin[1])/r]);
  if(scale.numKeys){
   for(var k=1;k<=scale.numKeys;k++){
    var v=scale.keyValue(k),ei=scale.keyInTemporalEase(k),eo=scale.keyOutTemporalEase(k);
    v[0]*=r;v[1]*=r;scale.setValueAtKey(k,v);
    for(var d=0;d<ei.length;d++){ei[d]=new KeyframeEase(ei[d].speed*r,ei[d].influence);eo[d]=new KeyframeEase(eo[d].speed*r,eo[d].influence);}
    scale.setTemporalEaseAtKey(k,ei,eo);
   }
  }else{var v=scale.value;v[0]*=r;v[1]*=r;scale.setValue(v);}
  if(m.mode!=="outline"){
   l.replaceSource(footage,false);
   var fx=l.property("ADBE Effect Parade");while(fx.numProperties)fx.property(fx.numProperties).remove();
  }
  setVenueImageEffect(l,m,preview);
 }
 return {binding:binding,layers:targets.length,source:preview.source};
}


