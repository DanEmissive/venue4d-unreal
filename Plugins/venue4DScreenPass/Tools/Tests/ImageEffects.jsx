var output=new Folder(new File($.fileName).parent.fsName+'/Fixtures/Generated/ImageEffects');
var a=readVenueImagePreview(output.fsName+'/circle.venue-image.json');
var b=readVenueImagePreview(output.fsName+'/triangle.venue-image.json');
var comp=app.project.items.addComp('__VenueImageEffectsValidation',128,128,1,2,30),footage=app.project.importFile(new ImportOptions(new File(a.source)));
var cleanupIds=[footage.id];var results={};
try {
 footage.mainSource.alphaMode=AlphaMode.STRAIGHT;
 var original=comp.layers.add(footage);original.name='Original';var originalId=original.id;
 original.transform.position.setValue([64,64]);original.transform.anchorPoint.setValue([32,32]);
 setVenueImageEffect(original,{binding:'Logo',mode:'original'},a);
 var silhouette=comp.layers.add(footage);silhouette.name='Silhouette';var silhouetteId=silhouette.id;
 silhouette.transform.position.setValue([64,64]);silhouette.transform.anchorPoint.setValue([32,32]);
 setVenueImageEffect(silhouette,{binding:'Logo',mode:'silhouette',color:[0,1,0]},a);
 setVenueImageEffect(silhouette,{binding:'Logo',mode:'silhouette',color:[0,1,0]},a); // Re-edit the helper-owned fill without duplicating it.
 var outline=comp.layers.addShape();outline.name='Outline';var outlineId=outline.id;
 outline.transform.position.setValue([64,64]);outline.transform.anchorPoint.setValue([32,32]);
 outline.transform.scale.setValueAtTime(0,[100,100]);outline.transform.scale.setValueAtTime(1,[150,150]);
 setVenueImageEffect(outline,{binding:'Logo',mode:'outline',width:4,contours:'exterior'},a);
 results.initial=exportScreenPass(comp,new File(output.fsName+'/ae-image-effects.v4do'));
 results.swap=replaceVenueSharedImage(comp,'Logo',b);
 var changed=layerById(comp,originalId);cleanupIds.push(changed.source.id);
 if(layerById(comp,outlineId).transform.scale.numKeys!==2)throw new Error('Replacement changed key count');
 if(venueImageEffectMetadata(changed).source!==b.source)throw new Error('Replacement metadata differs');
 results.replacement=exportScreenPass(comp,new File(output.fsName+'/ae-image-effects-replacement.v4do'));
 var stopped=false;
 layerById(comp,outlineId).property('ADBE Root Vectors Group').property(1).property('ADBE Vectors Group').property('ADBE Vector Graphic - Stroke').property('ADBE Vector Stroke Color').setValue([1,0,0]);
 try{exportScreenPass(comp,new File(output.fsName+'/should-not-exist.v4do'));}catch(e){stopped=true;results.rejection=String(e);}
 if(!stopped)throw new Error('Edited preview was silently accepted');
 results.passed=true;
}finally{
 comp.remove();
 for(var i=1;i<=app.project.numItems;i++){var item=app.project.item(i);for(var j=0;j<cleanupIds.length;j++)if(item.id===cleanupIds[j]&&item.usedIn.length===0){item.remove();i--;break;}}
}
return results;

