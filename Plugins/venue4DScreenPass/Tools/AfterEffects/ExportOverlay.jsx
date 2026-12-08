// ImageEffects.jsx must be loaded beside this library for symbolic image effects.

/* venue4D ScreenPass interchange v1. Run in AE; requires comp 1 and a saved project.
   Exports original temporal keys plus numerical parity references.
   This initial profile intentionally rejects unsupported AE features. */
function exportScreenPass(comp,destination,options){
options=options||{};if(typeof destination==="string")destination=new File(destination);
if(!comp || !comp.layers) throw new Error("Open the overlay composition first.");
// Generated preview comps route export to their live source, never to preview-only expressions/footage.
var previewPrefix="V4D_PREVIEW_V1:";
if(comp.comment && comp.comment.indexOf(previewPrefix)===0){
 var previewMeta=JSON.parse(comp.comment.substring(previewPrefix.length));
 if(previewMeta.role!=="preview")throw new Error("Export the template or its Preview composition, not the generated background.");
 var source=null;
 for(var pi=1;pi<=app.project.numItems;pi++)if(app.project.item(pi).id===previewMeta.sourceId)source=app.project.item(pi);
 if(!source || !source.layers)throw new Error("The preview source composition is missing.");
 comp=source;
}
if(!app.project.file)throw new Error("Save the AE project before exporting.");
var imageCopies=[],imageBindings={},hasImageEffects=false,hasTextStrokes=false,hasTextAlignment=false;
var errors=[], layers=[], fps=comp.frameRate, duration=comp.workAreaDuration;
var frameCount=Math.ceil(duration*fps)+1;
function fail(where,reason){errors.push(where+": "+reason);}
function val(p){return p.valueAtTime(comp.workAreaStart,false);}
function staticTree(p,where){if(p.numProperties){for(var j=1;j<=p.numProperties;j++)staticTree(p.property(j),where+"/"+p.property(j).name);}else if(p.numKeys>0 || p.expressionEnabled)fail(where,"animated shape content is not in profile v1");}

function glyphLayout(document,text){
 document.justification=ParagraphJustification.LEFT_JUSTIFY;
 var measure=app.project.items.addComp("__ScreenPass_Measure",comp.width,comp.height,1,1,comp.frameRate);
 try{
  var layer=measure.layers.addText(""),property=layer.property("ADBE Text Properties").property("ADBE Text Document"),result=[];
  document.text=text;property.setValue(document);
  var baseline=property.value.baselineLocs,advance=text.length?baseline[2]-baseline[0]:0;
  if(!isFinite(advance)||advance<0)throw new Error("Cannot measure text advance");
  for(var index=0;index<text.length;index++){
   document.text=text.substring(0,index+1);property.setValue(document);var prefix=layer.sourceRectAtTime(0,false);
   document.text=text.charAt(index);property.setValue(document);var single=layer.sourceRectAtTime(0,false);
   result.push({x:prefix.left+prefix.width-single.left-single.width,bounds:[single.left,single.top,single.width,single.height]});
  }
  return {glyphs:result,advance:advance};
 }finally{measure.remove();}
}

function xy(v){return [v[0],v[1]];}
function channel(p){if(p.expressionEnabled)fail(where,"expressions are not supported in this profile");var a=[];for(var f=0;f<frameCount;f++)a.push(p.valueAtTime(comp.workAreaStart+f/fps,false));return a;}

// Original temporal curves. Samples remain independent parity references, never editable keys.
function originalCurve(p,axis){
 if(p.expressionEnabled)throw new Error(where+"/"+p.name+": expressions cannot be exported as original keys");
 if(p.isSeparationLeader && p.dimensionsSeparated)return originalCurve(p.getSeparationFollower(axis),0);
 var spatial=p.isSpatial,vector=p.value instanceof Array;
 function component(v){return vector?v[axis]:v;}
 var curve={defaultValue:component(val(p)),keys:[],checks:[]};
 function mode(v){if(Number(v)===Number(KeyframeInterpolationType.HOLD))return "hold";if(Number(v)===Number(KeyframeInterpolationType.LINEAR))return "linear";return "bezier";}
 for(var k=1;k<=p.numKeys;k++){
  if(spatial){
   if(p.keyRoving(k))throw new Error(where+"/"+p.name+": roving position keys are not supported yet");
   var tin=p.keyInSpatialTangent(k),tout=p.keyOutSpatialTangent(k);
   for(var d=0;d<tin.length;d++)if(Math.abs(tin[d])>0.000001||Math.abs(tout[d])>0.000001)throw new Error(where+"/"+p.name+": curved spatial paths require a path evaluator; export stopped");
  }
  curve.keys.push({time:p.keyTime(k)-comp.workAreaStart,value:component(p.keyValue(k)),mode:mode(p.keyOutInterpolationType(k)),inSlope:0,outSlope:0,inWeight:0,outWeight:0});
 }
 for(var k=1;k<p.numKeys;k++){
  var a=curve.keys[k-1],b=curve.keys[k],dt=b.time-a.time;
  if(a.mode==="hold")continue;
  var outMode=mode(p.keyOutInterpolationType(k)),inMode=mode(p.keyInInterpolationType(k+1));
  var eo=p.keyOutTemporalEase(k)[spatial||!vector?0:axis],ei=p.keyInTemporalEase(k+1)[spatial||!vector?0:axis];
  var projection=1;
  if(spatial){var va=p.keyValue(k),vb=p.keyValue(k+1),length=0;for(var d=0;d<va.length;d++)length+=(vb[d]-va[d])*(vb[d]-va[d]);length=Math.sqrt(length);projection=length>0?(b.value-a.value)/length:0;}
  var so=outMode==="linear"?(b.value-a.value)/dt:eo.speed*projection;
  var si=inMode==="linear"?(b.value-a.value)/dt:ei.speed*projection;
  var dxo=dt*eo.influence/100,dxi=dt*ei.influence/100;
  a.mode=(outMode==="linear" && inMode==="linear")?"linear":"bezier";a.outSlope=so;a.outWeight=dxo*Math.sqrt(1+so*so);b.inSlope=si;b.inWeight=dxi*Math.sqrt(1+si*si);
 }
 if(!p.numKeys){curve.checks.push({time:0,value:curve.defaultValue});return curve;}
 // AE evaluation is the oracle, including subframes and keys outside the work area.
 for(var f=0;f<=Math.ceil(duration*fps)*4;f++){
  var t=Math.min(duration,f/(fps*4));curve.checks.push({time:t,value:component(p.valueAtTime(comp.workAreaStart+t,false))});
 }
 return curve;
}
function constantCurve(v){return {defaultValue:v,keys:[],checks:[{time:0,value:v}]};}
function identity(g,where){var t=g.property("ADBE Vector Transform Group");if(!t)return;
var checks=[["ADBE Vector Anchor",[0,0]],["ADBE Vector Position",[0,0]],["ADBE Vector Scale",[100,100]],["ADBE Vector Rotation",0],["ADBE Vector Skew",0],["ADBE Vector Group Opacity",100]];
for(var j=0;j<checks.length;j++){var p=t.property(checks[j][0]);if(p && JSON.stringify(val(p))!==JSON.stringify(checks[j][1]))fail(where,"nonidentity vector group transform "+p.name);}}
function contents(group,out,where){
var paths=[],paint=null;
for(var j=1;j<=group.numProperties;j++){var p=group.property(j),m=p.matchName;
if(m==="ADBE Vector Group"){identity(p,where+"/"+p.name);contents(p.property("ADBE Vectors Group"),out,where+"/"+p.name);}
else if(m==="ADBE Vector Shape - Group"){var s=val(p.property("ADBE Vector Shape"));for(var k=0;k<s.vertices.length;k++){if(s.inTangents[k][0]!==0||s.inTangents[k][1]!==0||s.outTangents[k][0]!==0||s.outTangents[k][1]!==0)fail(where,"Bezier paths are not supported yet");}paths.push({points:s.vertices,closed:s.closed});}
else if(m==="ADBE Vector Shape - Ellipse"){var size=val(p.property("ADBE Vector Ellipse Size")),pos=val(p.property("ADBE Vector Ellipse Position")),pts=[];for(var k=0;k<32;k++){var angle=k*2*Math.PI/32;pts.push([pos[0]+size[0]*Math.cos(angle)/2,pos[1]+size[1]*Math.sin(angle)/2]);}paths.push({points:pts,closed:true});}
else if(m==="ADBE Vector Graphic - Fill"||m==="ADBE Vector Graphic - Stroke"){
if(paint)fail(where,"multiple paints in one group");var stroke=m==="ADBE Vector Graphic - Stroke";
paint={color:val(p.property(stroke?"ADBE Vector Stroke Color":"ADBE Vector Fill Color")),opacity:val(p.property(stroke?"ADBE Vector Stroke Opacity":"ADBE Vector Fill Opacity"))/100,width:stroke?val(p.property("ADBE Vector Stroke Width")):0};
if(stroke){var ds=p.property("ADBE Vector Stroke Dashes");for(var z=1;z<=ds.numProperties;z++)if(ds.property(z).isModified)fail(where,"dashed strokes");}
}else fail(where,"unsupported vector node "+m);}
if(paths.length>1)fail(where,"multiple paths sharing a paint are not supported yet");
if(paths.length&&!paint)fail(where,"path without paint");
if(paint)for(var k=0;k<paths.length;k++){paths[k].color=paint.color;paths[k].opacity=paint.opacity;paths[k].strokeWidth=paint.width;if(!paths[k].closed&&paint.width===0)fail(where,"open filled path");out.push(paths[k]);}
}
// AE turns the video switch off on a newly assigned matte. Keep referenced sources anyway.
var matteSources={},matteLinks={};
for(var mi=1;mi<=comp.numLayers;mi++){
 var target=comp.layer(mi);
 if(!target.enabled||target.guideLayer||!target.hasTrackMatte)continue;
 var matte=target.trackMatteLayer,mode=target.trackMatteType;
 if(mode!==TrackMatteType.ALPHA && mode!==TrackMatteType.ALPHA_INVERTED)throw new Error(target.name+": only alpha and inverted alpha track mattes are supported; luma mattes stop export");
 if(!matte||matte.id===target.id||matte.guideLayer||matte.adjustmentLayer||matte.hasTrackMatte)throw new Error(target.name+": missing, guide, adjustment or chained matte source is unsupported");
 matteSources[String(matte.id)]=true;
 matteLinks[String(target.id)]={layerId:String(matte.id),mode:mode===TrackMatteType.ALPHA?"alpha":"alphaInverted"};
}
for(var i=comp.numLayers;i>=1;i--){var l=comp.layer(i),where=l.name;
// Color grading is not part of ScreenPass (the venue4D pack grades in Unreal): a legacy
// "V4D Background Grade" adjustment layer from older templates is ignored, never exported.
if(l.name==="V4D Background Grade")continue;
if((!l.enabled&&!matteSources[String(l.id)])||l.guideLayer)continue;
if(l.solo)fail(where,"solo switches must be cleared before export");
if(l.solo)fail(where,"solo switches must be cleared before export");
if(l.threeDLayer||l.parent||l.adjustmentLayer||l.motionBlur||l.preserveTransparency)fail(where,"3D, parenting, adjustment, motion blur or preserve transparency");
if(l.blendingMode!==BlendingMode.NORMAL)fail(where,"non-normal blend mode");
if(l.property("ADBE Mask Parade").numProperties)fail(where,"masks");
var imageFX=null;if(l.comment&&l.comment.indexOf("V4D_IMAGE_EFFECT_V1:")===0){if(typeof venueImageEffectMetadata!=="function")throw new Error("Load ImageEffects.jsx alongside ExportOverlay.jsx");imageFX=venueImageEffectMetadata(l);hasImageEffects=true;}
var effects=l.property("ADBE Effect Parade");if(!imageFX)for(var e=1;e<=effects.numProperties;e++)if(effects.property(e).enabled)fail(where,"effect "+effects.property(e).name);
var t=l.property("ADBE Transform Group");
var item={id:String(l.id),name:l.name,inTime:l.inPoint-comp.workAreaStart,outTime:l.outPoint-comp.workAreaStart,position:channel(t.property("ADBE Position")),anchor:channel(t.property("ADBE Anchor Point")),scale:channel(t.property("ADBE Scale")),rotation:channel(t.property("ADBE Rotate Z")),opacity:channel(t.property("ADBE Opacity")),paths:[]};
if(!l.enabled)item.matteOnly=true;
if(matteLinks[String(l.id)])item.matte=matteLinks[String(l.id)];
var text=l.property("ADBE Text Properties"),vectors=l.property("ADBE Root Vectors Group");
if(imageFX){
 item.kind="image";item.imageSize=imageFX.size;var sharedName="binding-"+imageFX.binding+".png";item.imageFile=destination.name+".images/"+sharedName;
 var prior=imageBindings[imageFX.binding];if(prior&&prior!==imageFX.source)throw new Error(where+": binding uses more than one PNG");
 if(!prior){imageBindings[imageFX.binding]=imageFX.source;imageCopies.push({source:new File(imageFX.source),name:sharedName});}
 item.imageEffect={binding:imageFX.binding,mode:imageFX.mode,color:imageFX.color,width:imageFX.width,alignment:imageFX.alignment,contours:imageFX.contours};
 for(var si=0;si<item.scale.length;si++){var sc=item.scale[si];if(sc[0]<=0||Math.abs(sc[0]-sc[1])>.0001)throw new Error(where+": image effects need positive uniform scale");if(imageFX.mode==="outline"&&imageFX.width/(sc[0]/100)>126)throw new Error(where+": outline exceeds prepared padding");}
}else if(text){item.kind="text";var src=text.property("ADBE Text Document");if(src.numKeys||src.expressionEnabled)fail(where,"animated source text");var d=val(src);
if(!d.applyFill&&!d.applyStroke)throw new Error(where+": text has neither fill nor stroke");
if(d.applyStroke){hasTextStrokes=true;item.textStroke={width:d.strokeWidth,color:d.strokeColor,fill:d.applyFill,overFill:d.strokeOverFill};if(d.strokeWidth<=0||d.strokeWidth>64)fail(where,"text stroke width must be 0..64");}
var originalAlignment="unsupported",alignmentValue=Number(src.value.justification);
if(alignmentValue===Number(ParagraphJustification.LEFT_JUSTIFY))originalAlignment="left";
else if(alignmentValue===Number(ParagraphJustification.CENTER_JUSTIFY))originalAlignment="center";
else if(alignmentValue===Number(ParagraphJustification.RIGHT_JUSTIFY))originalAlignment="right";item.text=d.text;var layout=glyphLayout(d,item.text);item.glyphs=layout.glyphs;item.textAdvance=layout.advance;d=val(src);
hasTextAlignment=true;item.textAlignment=originalAlignment;item.font=d.font;item.fontPath=d.fontObject.location;item.fontSize=d.fontSize;item.color=d.applyFill?d.fillColor:d.strokeColor;item.tracking=d.tracking;item.bounds=l.sourceRectAtTime(2,false);
if(d.horizontalScale!==1||d.verticalScale!==1||d.baselineShift!==0||d.autoKernType!==AutoKernType.METRIC_KERN)fail(where,"unsupported text scale, baseline shift or kerning mode");
for(var ci=0;ci<d.text.length;ci++){var cr=d.characterRange(ci,ci+1);if(cr.font!==d.font||cr.fontSize!==d.fontSize||cr.applyFill!==d.applyFill||cr.applyStroke!==d.applyStroke||(d.applyFill&&JSON.stringify(cr.fillColor)!==JSON.stringify(d.fillColor))||(d.applyStroke&&(cr.strokeWidth!==d.strokeWidth||JSON.stringify(cr.strokeColor)!==JSON.stringify(d.strokeColor))))fail(where,"mixed character styling");}
if(d.boxText||d.fauxBold||d.fauxItalic||d.allCaps||d.smallCaps||d.tracking!==0||item.textAlignment==="unsupported"||/[^\x20-\x7e]/.test(d.text))fail(where,"text requires single-line plain ASCII, uniform styling, left/center/right alignment and zero tracking");
if(/[\r\n]/.test(d.text))fail(where,"multiline text");
var anims=text.property("ADBE Text Animators");if(anims.numProperties>1)fail(where,"multiple text animators");
if(anims.numProperties===1){var a=anims.property(1),props=a.property("ADBE Text Animator Properties"),sels=a.property("ADBE Text Selectors");item.animatorPosition=[0,0,0];item.animatorOpacity=100;
for(var j=1;j<=props.numProperties;j++){var p=props.property(j);if(!p.canSetExpression&&!p.isModified)continue;if(p.numKeys||p.expressionEnabled)fail(where,"animated text animator property");if(p.matchName==="ADBE Text Position 3D")item.animatorPosition=val(p);else if(p.matchName==="ADBE Text Opacity")item.animatorOpacity=val(p);else fail(where,"text animator "+p.matchName);}
if(sels.numProperties!==1)fail(where,"requires exactly one range selector");
else {var s=sels.property(1);if(s.matchName!=="ADBE Text Selector")fail(where,"expression selector");else{item.selectorStart=channel(s.property("ADBE Text Percent Start"));var end=s.property("ADBE Text Percent End"),offset=s.property("ADBE Text Percent Offset");
if(end.numKeys||val(end)!==100||offset.numKeys||val(offset)!==0)fail(where,"selector must end at 100 with offset 0");
item.selectorSettings=[];var adv=s.property("ADBE Text Range Advanced");for(var q=1;q<=adv.numProperties;q++){var ap=adv.property(q);var expected={"ADBE Text Range Units":1,"ADBE Text Range Type2":1,"ADBE Text Selector Mode":1,"ADBE Text Selector Max Amount":100,"ADBE Text Range Shape":1,"ADBE Text Selector Smoothness":100,"ADBE Text Levels Max Ease":0,"ADBE Text Levels Min Ease":0,"ADBE Text Randomize Order":0,"ADBE Text Random Seed":0}; if(!expected.hasOwnProperty(ap.matchName)||val(ap)!==expected[ap.matchName]||ap.numKeys||ap.expressionEnabled)fail(where,"unsupported selector setting "+ap.matchName);item.selectorSettings.push({name:ap.matchName,value:val(ap)});}
}}}
}else if(vectors){item.kind="shape";staticTree(vectors,where);contents(vectors,item.paths,where);}
else if(l.source instanceof FootageItem && l.source.mainSource instanceof FileSource && l.source.mainSource.isStill && l.source.file && /\.png$/i.test(l.source.file.name)){
 item.kind="image";item.imageSize=[l.source.width,l.source.height];item.imageFile=destination.name+".images/"+String(l.id)+".png";
 if(l.source.pixelAspect!==1)fail(where,"image requires square pixels");
 if(l.source.mainSource.alphaMode===AlphaMode.PREMULTIPLIED)fail(where,"PNG requires straight alpha interpretation");
 imageCopies.push({source:l.source.file,name:String(l.id)+".png"});
}else fail(where,"unsupported layer type (images require a still PNG)");
item.curves=[originalCurve(t.property("ADBE Position"),0),originalCurve(t.property("ADBE Position"),1),originalCurve(t.property("ADBE Opacity"),0),originalCurve(t.property("ADBE Anchor Point"),0),originalCurve(t.property("ADBE Anchor Point"),1),originalCurve(t.property("ADBE Scale"),0),originalCurve(t.property("ADBE Scale"),1),originalCurve(t.property("ADBE Rotate Z"),0),item.selectorStart?originalCurve(text.property("ADBE Text Animators").property(1).property("ADBE Text Selectors").property(1).property("ADBE Text Percent Start"),0):constantCurve(100)];
layers.push(item);
}
if(errors.length)throw new Error("EXPORT STOPPED\n"+errors.join("\n"));
var result={schemaVersion:(hasImageEffects||hasTextStrokes||hasTextAlignment)?3:2,profile:"venue-overlay-prototype-1",name:comp.name,width:comp.width,height:comp.height,pixelAspect:comp.pixelAspect,frameRate:fps,duration:duration,layers:layers,sourceProject:app.project.file.fsName};
if(hasImageEffects||hasTextStrokes||hasTextAlignment){result.requiredCapabilities=[];if(hasTextAlignment)result.requiredCapabilities.push("text-alignment-v1");if(hasImageEffects)result.requiredCapabilities.push("shared-image-effects-v1");if(hasTextStrokes)result.requiredCapabilities.push("centered-text-stroke-v1");}
if(comp.pixelAspect!==1)throw new Error("Square pixels required.");
if(options.validateOnly)return {valid:true,layers:layers.length,frames:frameCount,capabilities:result.requiredCapabilities||[],name:comp.name};
if(imageCopies.length){var folder=new Folder(destination.fsName+".images");if(!folder.exists&&!folder.create())throw new Error("Cannot create image export folder");for(var im=0;im<imageCopies.length;im++)if(!imageCopies[im].source.copy(folder.fsName+"/"+imageCopies[im].name))throw new Error("Cannot copy image source");}
destination.encoding="UTF-8";
if(!destination.open("w"))throw new Error("Cannot write export");destination.write(JSON.stringify(result));destination.close();
return {path:destination.fsName,layers:layers.length,frames:frameCount,fonts:layers[layers.length-1].font,document:result};

}





