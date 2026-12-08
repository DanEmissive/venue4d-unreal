if(typeof screenPassHash==="undefined")$.evalFile(new File(($.global.venueOverlayToolRoot||new File($.fileName).parent.fsName)+"/ScreenPassHash.jsx"));
/* Shared artist operations. No UI or mutations on library load. */
function venueGuid(){return 'xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx'.replace(/[xy]/g,function(c){var r=Math.floor(Math.random()*16);return (c==='x'?r:(r&3|8)).toString(16);});}
function venueMetadata(comp,write){
 var prefix='V4D_TEMPLATE_V1:',lines=String(comp.comment||'').split('\n'),found=null,others=[];
 for(var i=0;i<lines.length;i++){if(lines[i].indexOf(prefix)===0)found=JSON.parse(lines[i].substring(prefix.length));else if(lines[i])others.push(lines[i]);}
 if(!found){if(!write)return null;found={guid:venueGuid(),revision:0,exportPath:''};}
 if(write){others.push(prefix+JSON.stringify(found));comp.comment=others.join('\n');}return found;
}
function venueSaveMetadata(comp,meta){var lines=String(comp.comment||'').split('\n'),out=[];for(var i=0;i<lines.length;i++)if(lines[i]&&lines[i].indexOf('V4D_TEMPLATE_V1:')!==0)out.push(lines[i]);out.push('V4D_TEMPLATE_V1:'+JSON.stringify(meta));comp.comment=out.join('\n');}
function venueSourceComp(){var c=app.project.activeItem;if(!c||!c.layers)throw new Error('Open a template composition first.');if(c.comment.indexOf('V4D_PREVIEW_V1:')===0){var m=JSON.parse(c.comment.substring(15));for(var i=1;i<=app.project.numItems;i++)if(app.project.item(i).id===m.sourceId)return app.project.item(i);throw new Error('Preview source is missing.');}return c;}
function venueFolder(name,parent){for(var i=1;i<=app.project.numItems;i++){var f=app.project.item(i);if(f.typeName==='Folder'&&f.name===name&&f.parentFolder.id===parent.id)return f;}var f=app.project.items.addFolder(name);f.parentFolder=parent;return f;}
// Templates live in 01_TEMPLATES/T00001-T00100/T00012_Title, a range folder per hundred IDs.
function venueTemplateRange(base){var n=Math.max(1,parseInt(base.substring(1,6),10)||1),lo=Math.floor((n-1)/100)*100+1,pad=function(v){return ('00000'+v).slice(-5);};return venueFolder('T'+pad(lo)+'-T'+pad(lo+99),venueFolder('01_TEMPLATES',app.project.rootFolder));}
function venueTemplateFolder(base){return venueFolder(base,venueTemplateRange(base));}
function venueShape(comp,name,points,color,width,guide){
 var l=comp.layers.addShape();l.name=name;l.guideLayer=!!guide;l.transform.position.setValue([0,0]);
 var group=l.property('ADBE Root Vectors Group').addProperty('ADBE Vector Group'),contents=group.property('ADBE Vectors Group');
 var path=contents.addProperty('ADBE Vector Shape - Group'),shape=new Shape();shape.vertices=points;shape.closed=true;shape.inTangents=[];shape.outTangents=[];for(var i=0;i<points.length;i++){shape.inTangents.push([0,0]);shape.outTangents.push([0,0]);}path.property('ADBE Vector Shape').setValue(shape);
 var paint=contents.addProperty(width?'ADBE Vector Graphic - Stroke':'ADBE Vector Graphic - Fill');paint.property(width?'ADBE Vector Stroke Color':'ADBE Vector Fill Color').setValue(color);if(width)paint.property('ADBE Vector Stroke Width').setValue(width);
 return l;
}
function venuePrepare(comp){
 var meta=venueMetadata(comp,true);
 for(var i=1;i<=app.project.numItems;i++){var other=app.project.item(i);if(other.id===comp.id||!other.layers)continue;var m=venueMetadata(other,false);if(m&&m.guid===meta.guid)throw new Error('Duplicate template identity. Use New Template for a new graphic, not a raw composition duplicate.');}
 var guide=null;for(var i=1;i<=comp.numLayers;i++)if(comp.layer(i).guideLayer&&!comp.layer(i).adjustmentLayer&&/safe/i.test(comp.layer(i).name))guide=comp.layer(i);
 if(!guide){var w=Math.min(1440,comp.width),h=Math.min(1200,comp.height),x=(comp.width-w)/2,y=(comp.height-h)/2;guide=venueShape(comp,'GUIDE | Title Safe',[[x,y],[x+w,y],[x+w,y+h],[x,y+h]],[1,0,0],1,true);guide.locked=true;}
 return meta;
}
function venueNewTemplate(name,w,h,fps,duration){
 if(!name||/[\\\/:*?"<>|]/.test(name))throw new Error('Use a title without file-path punctuation.');
 if(!(w>=64&&w<=8192&&h>=64&&h<=8192&&fps>=1&&fps<=240&&duration>0&&duration<=120))throw new Error('Canvas 64-8192, rate 1-240 and duration 0-120 seconds required.');
 var n=1;for(var i=1;i<=app.project.numItems;i++){var match=/^T(\d{5})_/.exec(app.project.item(i).name);if(match)n=Math.max(n,parseInt(match[1],10)+1);}
 var id=('00000'+n).slice(-5),base='T'+id+'_'+name.replace(/\s+/g,'_'),full=base+'_MASTER_'+w+'x'+h+'_'+Math.round(fps*100)+'_v001';
 var folder=venueTemplateFolder(base),c=app.project.items.addComp(full,w,h,1,duration,fps);c.parentFolder=folder;venuePrepare(c);c.openInViewer();return c;
}
function venueValidate(comp){return exportScreenPass(comp,new File(Folder.temp.fsName+'/ScreenPassValidation.v4do'),{validateOnly:true});}
function venueExport(comp,path){
 var destination=path instanceof File?path:new File(path);if(!/\.v4do$/i.test(destination.name))destination=new File(destination.fsName+'.v4do');var meta=venuePrepare(comp);
 if(!destination.parent.exists)throw new Error('Choose an existing export folder.');
 // Stage a complete package in its own directory. Publishing JSON last never exposes half-copied resources.
 var token=venueGuid(),staging=new Folder(destination.parent.fsName+'/.v4d-stage-'+token);if(!staging.create())throw new Error('Cannot create export staging folder.');
 var resources=new Folder(destination.parent.fsName+'/'+destination.name+'.resources-'+token),temporary=new File(destination.fsName+'.pending-'+token),published=false;
 var original=destination.fsName,backup=new File(original+'.previous-'+token),hadOld=destination.exists,doc;
 try{
  // Use the document the exporter just wrote: reading a multi-megabyte file back through ExtendScript JSON takes minutes.
  var staged=new File(staging.fsName+'/'+destination.name),result=exportScreenPass(comp,staged);doc=result.document;
  doc.sourceProject='../'+app.project.file.name;
  var sourceFolder=new Folder(staged.fsName+'.images'),resourceHashes={},resourceNames=[];
  if(sourceFolder.exists){var originals=sourceFolder.getFiles();for(var ri=0;ri<originals.length;ri++){resourceHashes[decodeURI(originals[ri].name)]=screenPassFileHash(originals[ri]);resourceNames.push(decodeURI(originals[ri].name));}resourceNames.sort();}
  for(var li=0;li<doc.layers.length;li++){var layer=doc.layers[li];if(layer.fontPath)layer.fontPath=new File(layer.fontPath).name;if(layer.imageFile)layer.imageFile=new File(layer.imageFile).name;}
  var orderedResources=[];for(var rn=0;rn<resourceNames.length;rn++)orderedResources.push([resourceNames[rn],resourceHashes[resourceNames[rn]]]);
  var contentHash=screenPassHash(JSON.stringify(doc)+'|'+JSON.stringify(orderedResources)),intact=destination.exists&&meta.contentHash===contentHash&&meta.manifestHash===screenPassFileHash(destination);
  if(intact&&meta.resources)for(var oldName in meta.resources){var oldFile=new File(destination.parent.fsName+'/'+oldName);if(!oldFile.exists||screenPassFileHash(oldFile)!==meta.resources[oldName]){intact=false;break;}}
  if(intact)return {path:original,guid:meta.guid,revision:meta.revision,layers:doc.layers.length,unchanged:true};
  if(sourceFolder.exists){if(!resources.create())throw new Error('Cannot create resource revision.');var files=sourceFolder.getFiles();for(var i=0;i<files.length;i++)if(!files[i].copy(resources.fsName+'/'+files[i].name))throw new Error('Resource copy failed. Previous package retained.');for(var i=0;i<doc.layers.length;i++)if(doc.layers[i].imageFile)doc.layers[i].imageFile=resources.name+'/'+new File(doc.layers[i].imageFile).name;}
  doc.templateGuid=meta.guid;doc.revision=meta.revision+1;
  temporary.encoding='UTF-8';if(!temporary.open('w'))throw new Error('Cannot stage manifest.');if(!temporary.write(JSON.stringify(doc))){temporary.close();throw new Error('Manifest write failed.');}temporary.close();
  if(hadOld&&!destination.rename(backup.name))throw new Error('Cannot preserve previous manifest.');
  if(!temporary.rename(new File(original).name)){if(hadOld)backup.rename(new File(original).name);throw new Error('Publish failed. Previous manifest restored where possible; recovery file: '+backup.fsName);}
  published=true;
  meta.revision=doc.revision;meta.exportPath=new File(original).getRelativeURI(app.project.file.parent.absoluteURI);meta.contentHash=contentHash;meta.manifestHash=screenPassFileHash(new File(original));meta.resources={};for(var resourceName in resourceHashes)meta.resources[decodeURI(resources.name)+'/'+resourceName]=resourceHashes[resourceName];venueSaveMetadata(comp,meta);
  // The new manifest supersedes the previous one, earlier revisions' image folders and the legacy <name>.v4do.images.
  if(hadOld)backup.remove();
  var stem=decodeURI(new File(original).name),old=new Folder(original).parent.getFiles(function(f){var n=decodeURI(f.name);return f instanceof Folder&&n!==decodeURI(resources.name)&&(n===stem+'.images'||n.indexOf(stem+'.resources-')===0);});
  for(var i=0;i<old.length;i++)venueRemoveFolder(old[i]);
 }finally{
  if(staging.exists)venueRemoveFolder(staging);
  if(!published){if(temporary.exists)temporary.remove();if(resources.exists)venueRemoveFolder(resources);}
 }
 return {path:original,guid:meta.guid,revision:meta.revision,layers:doc.layers.length};
}
function venueRemoveFolder(folder){var items=folder.getFiles();for(var i=0;i<items.length;i++){if(items[i] instanceof Folder)venueRemoveFolder(items[i]);else items[i].remove();}folder.remove();}
/* Packages export into Exports/ next to the saved project (Plugins/ScreenPassLibrary/Design/Exports for ScreenPassTemplates.aep).
   Use Import / Update Templates in Unreal to consume the exported packages. */
function venueDefaultExportFile(comp){
 if(!app.project.file)throw new Error('Save the project first: packages export into Exports/ next to it.');
 var folder=new Folder(app.project.file.parent.fsName+'/Exports');
 if(!folder.exists&&!folder.create())throw new Error('Cannot create '+folder.fsName);
 return new File(folder.fsName+'/'+comp.name+'.v4do');
}
function venueExportFile(comp){var m=venueMetadata(comp,false);if(m&&m.exportPath&&!/^([A-Za-z]:|\/)/.test(m.exportPath))return new File(app.project.file.parent.fsName+'/'+m.exportPath);return venueDefaultExportFile(comp);}
var VENUE_TEMPLATE_NAME=/^T\d{5}_.+_MASTER_\d+x\d+_\d+_v\d+$/;
function venueIsTemplate(item){return item instanceof CompItem&&(VENUE_TEMPLATE_NAME.test(item.name)||venueMetadata(item,false)!==null);}
function venueTemplates(){var out=[];for(var i=1;i<=app.project.numItems;i++)if(venueIsTemplate(app.project.item(i)))out.push(app.project.item(i));out.sort(function(a,b){return a.name<b.name?-1:1;});return out;}
function venueExportSelected(templates,folder,progress){
 if(!app.project.file)throw new Error('Save the library before exporting.');
 if(!templates.length)throw new Error('Select at least one template.');
 var done=[],same=[],failed=[];
 for(var i=0;i<templates.length;i++){
  if(progress&&progress(templates[i].name,i+1,templates.length)===false)break;
  try{var path=folder?new File(folder.fsName+'/'+templates[i].name+'.v4do'):venueExportFile(templates[i]);var result=venueExport(templates[i],path);(result.unchanged?same:done).push(templates[i].name);}
  catch(e){failed.push(templates[i].name+': '+String(e));}
 }
 // Persist new identities/revisions even when another template fails.
 var saveError='';try{app.project.save();}catch(e){saveError='\nLIBRARY NOT SAVED: '+String(e);}
 return 'Exported: '+done.length+' | Unchanged: '+same.length+' | Failed: '+failed.length+' | Not processed: '+(templates.length-done.length-same.length-failed.length)+saveError+(failed.length?'\n\n'+failed.join('\n'):'')+'\n\nIn Unreal, choose Import / Update Templates.';
}
function venueExportAll(progress){return venueExportSelected(venueTemplates(),null,progress);}
function venueDuplicateTemplate(source,title){
 var created=venueNewTemplate(title,source.width,source.height,source.frameRate,source.duration),name=created.name,folder=created.parentFolder;created.remove();
 var c=source.duplicate();c.name=name;c.parentFolder=folder;
 var lines=String(c.comment||'').split('\n'),keep=[];for(var i=0;i<lines.length;i++)if(lines[i].indexOf('V4D_TEMPLATE_V1:')!==0)keep.push(lines[i]);c.comment=keep.join('\n');venuePrepare(c);c.openInViewer();return c;
}

function venueBindAlphaMatte(comp,target,source,inverted){
 if(!target||!source||target===source||target.containingComp!==comp||source.containingComp!==comp)throw new Error('Choose two different layers in this composition.');
 if(target.threeDLayer||source.threeDLayer||target.parent||source.parent||target.adjustmentLayer||source.adjustmentLayer||source.guideLayer)throw new Error('Choose unparented 2D artwork layers, not grades or guides.');
 if(source.hasTrackMatte)throw new Error('Nested mattes are not supported.');
 for(var i=1;i<=comp.numLayers;i++)if(comp.layer(i).hasTrackMatte&&comp.layer(i).trackMatteLayer===target)throw new Error('The target is already used as a matte; nested mattes are not supported.');
 target.setTrackMatte(source,inverted?TrackMatteType.ALPHA_INVERTED:TrackMatteType.ALPHA);source.enabled=false;
 return {target:target.name,source:source.name,mode:inverted?'alphaInverted':'alpha'};
}
