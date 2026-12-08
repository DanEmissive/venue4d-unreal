/* Background preview: the template composited over a scene reference, to judge the overlay in context.
   Non-destructive and does not change project color settings. ScreenPass exports motion only - color
   grading belongs to the venue4D pack in Unreal, so nothing here is graded or exported. */
function createVenueBackgroundPreview(comp, background) {
 if (!comp || !comp.layers) throw new Error("Open the source overlay composition first.");
 var prefix="V4D_PREVIEW_V1:", matches=0, existing=null;
 for(var i=1;i<=app.project.numItems;i++) {
  var item=app.project.item(i);
  if(item.name===comp.name)matches++;
  if(item.comment && item.comment.indexOf(prefix)===0){
   var meta=JSON.parse(item.comment.substring(prefix.length));
   if(meta.sourceId===comp.id && meta.role==="preview")existing=item;
  }
 }
 if(matches!==1)throw new Error("Give the source composition a unique name before linking a preview.");
 if(existing){
  var info=JSON.parse(existing.comment.substring(prefix.length)),bg=null;
  for(var j=1;j<=app.project.numItems;j++)if(app.project.item(j).id===info.backgroundId)bg=app.project.item(j);
  if(!bg||!bg.layers)throw new Error("Linked background is missing; restore it before updating this preview.");
  var helpers=[existing,bg];
  for(var j=0;j<helpers.length;j++){var h=helpers[j];h.width=comp.width;h.height=comp.height;h.pixelAspect=comp.pixelAspect;h.frameRate=comp.frameRate;h.duration=comp.duration;h.workAreaStart=comp.workAreaStart;h.workAreaDuration=comp.workAreaDuration;
   for(var k=1;k<=h.numLayers;k++){var l=h.layer(k);l.outPoint=comp.duration;
    if(l.adjustmentLayer){l.remove();k--;continue;}   // legacy grade preview layer from older tool versions
    if(l.source){l.transform.anchorPoint.setValue([l.source.width/2,l.source.height/2]);l.transform.position.setValue([comp.width/2,comp.height/2]);var fit=h===bg?Math.max(comp.width/l.source.width,comp.height/l.source.height)*100:100;l.transform.scale.setValue([fit,fit]);}
   }
  }
  existing.name=comp.name+" - Preview";bg.name=comp.name+" - Background";
  existing.openInViewer();return {previewId:existing.id,backgroundId:bg.id,sourceId:comp.id,created:false,updated:true};
 }
 if(background && (!background.width || !background.height))throw new Error("Choose image, video or composition footage for the background.");
 // "Preview - T00012" beside the template's master composition, like every other template.
 var id=/^(T\d{5})_/.exec(comp.name),folder=app.project.items.addFolder(id?"Preview - "+id[1]:comp.name+" - Preview");folder.parentFolder=comp.parentFolder;
 var bg=app.project.items.addComp(comp.name+" - Background",comp.width,comp.height,comp.pixelAspect,comp.duration,comp.frameRate);
 bg.parentFolder=folder;bg.comment=prefix+JSON.stringify({role:"background",sourceId:comp.id});
 bg.workAreaStart=comp.workAreaStart;bg.workAreaDuration=comp.workAreaDuration;
 var plate=background?bg.layers.add(background):bg.layers.addSolid([.2,.4,.6],"Replace with scene reference",comp.width,comp.height,comp.pixelAspect,comp.duration);
 plate.name="Scene Reference - replace footage here";plate.startTime=0;plate.inPoint=0;plate.outPoint=comp.duration;
 var fit=Math.max(comp.width/plate.width,comp.height/plate.height)*100;
 plate.property("ADBE Transform Group").property("ADBE Scale").setValue([fit,fit]);
 var preview=app.project.items.addComp(comp.name+" - Preview",comp.width,comp.height,comp.pixelAspect,comp.duration,comp.frameRate);
 preview.parentFolder=folder;preview.workAreaStart=comp.workAreaStart;preview.workAreaDuration=comp.workAreaDuration;
 preview.comment=prefix+JSON.stringify({role:"preview",sourceId:comp.id,backgroundId:bg.id});
 var b=preview.layers.add(bg);b.name="Scene Reference";
 var f=preview.layers.add(comp);f.name="Foreground - live template";
 preview.openInViewer();
 return {previewId:preview.id,backgroundId:bg.id,sourceId:comp.id,created:true};
}
