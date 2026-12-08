/* One-time migration of Design/ScreenPass/ScreenPassTemplates.aep, the AE project carried over from the
   venue4d-eco prototype. Run in After Effects with that project open: File > Scripts > Run Script File.
   Safe to run again: every step acts only on what is still there, and the report lists what changed.
     1. Color grading: removes the "V4D Background Grade" layers in templates, the linked "Background Grade -
        linked to template" layers in preview comps and their now-unused solids. The preview comps' "Graded
        Background" layer becomes "Scene Reference". ScreenPass exports motion only; grading belongs to the pack.
     2. Puts every template in 01_TEMPLATES/T00001-T00100/<T000NN_Title>.
     3. Removes the Pulse demo (02_DEMO), which was not carried over from the prototype.
     4. Renames T00001_ScreenPass to T00001_TitleSlam (a template's identity is its GUID, not its name).
     5. Relinks footage from the venue4d-eco Design folder to the copies in Design/ScreenPass and points T00010's
        image effects at the relinked logo.
     6. Keeps each template's background preview in "Preview - T000NN" inside the template's folder.
     7. Gives every template an identity and its export path, Design/ScreenPass/Exports/<composition>.v4do,
        which Unreal watches.
   Then checks the whole project, reports anything still wrong and saves. */
#include "Json.jsx"
#include "Authoring.jsx"
(function(){
 if(!app.project.file)throw new Error("Open Design/ScreenPass/ScreenPassTemplates.aep first.");
 var root=app.project.file.parent,rootKey=root.fsName.toLowerCase()+"\\",exportsDir=root.fsName+"\\Exports";
 var done=[],problems=[];
 function items(){var out=[];for(var i=1;i<=app.project.numItems;i++)out.push(app.project.item(i));return out;}
 function comps(){var out=[],all=items();for(var i=0;i<all.length;i++)if(all[i] instanceof CompItem)out.push(all[i]);return out;}
 function fileKey(path){return new File(path).fsName.toLowerCase();}
 function inside(item,folder){for(var p=item.parentFolder;p;p=p.parentFolder){if(p.id===folder.id)return true;if(p.id===app.project.rootFolder.id)return false;}return false;}
 function note(count,text){if(count)done.push(count+" "+text);}
 var GRADE={"V4D Background Grade":true,"Background Grade - linked to template":true};
 var RELINK=[["venue4d-eco/design/tests/t00010_seminolestransition_assets/seminoles_original.png","Logos\\fsu_base_primary.png"],
             ["venue4d-eco/design/backgrounds/maxresdefault.jpg","Backgrounds\\BlueFibers.jpg"],
             ["venue4d-eco/design/preview/pulsebackground.png","Backgrounds\\PulseBackground.png"],   // still a preview backdrop
             // 2026-11-27 consolidation: the library moved from venue4d-ue-lite/Design/ScreenPass into the plugin's Design folder.
             ["venue4d-ue-lite/design/screenpass/logos/fsu_base_primary.png","Logos\\fsu_base_primary.png"],
             ["venue4d-ue-lite/design/screenpass/backgrounds/bluefibers.jpg","Backgrounds\\BlueFibers.jpg"],
             ["venue4d-ue-lite/design/screenpass/backgrounds/pulsebackground.png","Backgrounds\\PulseBackground.png"]];
 function relinkTarget(path){var p=String(path).replace(/\\/g,"/").toLowerCase();for(var i=0;i<RELINK.length;i++)if(p.indexOf(RELINK[i][0])>=0)return new File(root.fsName+"\\"+RELINK[i][1]);return null;}
 var oldT1="T00001_ScreenPass_MASTER_2048x2048_5994_v001",newT1="T00001_TitleSlam_MASTER_2048x2048_5994_v001";

 app.beginUndoGroup("Migrate ScreenPass templates project");
 try{
  // 1. Color grading.
  var gradeLayers=0,sceneLayers=0,list=comps();
  for(var i=0;i<list.length;i++)for(var k=list[i].numLayers;k>=1;k--){
   var l=list[i].layer(k);
   if(l.name==="V4D Background Grade"||(l.adjustmentLayer&&GRADE[l.name])){l.locked=false;l.remove();gradeLayers++;}
   else if(l.name==="Graded Background"){l.name="Scene Reference";sceneLayers++;}
  }
  var solids=[],all=items();
  for(var i=0;i<all.length;i++)if(all[i] instanceof FootageItem&&all[i].mainSource instanceof SolidSource&&GRADE[all[i].name]&&all[i].usedIn.length===0)solids.push(all[i]);
  for(var i=0;i<solids.length;i++)solids[i].remove();
  note(gradeLayers,"grade layer(s) removed");note(solids.length,"unused grade solid(s) removed");note(sceneLayers,"preview layer(s) renamed Graded Background -> Scene Reference");

  // 2. Every template in 01_TEMPLATES/T00001-T00100/<T000NN_Title>. New Template used to leave its folder directly in
  //    01_TEMPLATES, and T00012's composition sat in 02_DEMO beside the Pulse demo.
  var placed=0;all=items();
  for(var i=0;i<all.length;i++){
   var f=all[i];
   if(f instanceof FolderItem&&/^T\d{5}_/.test(f.name)&&f.parentFolder.name==="01_TEMPLATES"&&f.parentFolder.parentFolder.id===app.project.rootFolder.id){f.parentFolder=venueTemplateRange(f.name);placed++;}
  }
  list=comps();
  for(var i=0;i<list.length;i++){
   var c=list[i];if(!VENUE_TEMPLATE_NAME.test(c.name))continue;
   var base=c.name.substring(0,c.name.indexOf("_MASTER_")),home=venueTemplateFolder(base);
   if(c.parentFolder.id!==home.id){c.parentFolder=home;placed++;}
  }
  note(placed,"template folder(s) or composition(s) moved into 01_TEMPLATES/T00001-T00100");

  // 3. The Pulse demo: removed only if 02_DEMO holds nothing else.
  all=items();
  for(var i=0;i<all.length;i++)if(all[i] instanceof FolderItem&&all[i].name==="02_DEMO"&&all[i].parentFolder.id===app.project.rootFolder.id){
   var demo=all[i],other=[],count=0;
   for(var j=0;j<all.length;j++)if(inside(all[j],demo)){count++;if(!/Pulse/.test(all[j].name))other.push(all[j].name);}
   if(other.length)problems.push("02_DEMO was kept: it holds more than the Pulse demo ("+other.join(", ")+").");
   else{demo.remove();done.push("Pulse demo removed (02_DEMO, "+count+" item(s))");}
  }
  all=items();var pulse=0;
  for(var i=0;i<all.length;i++)if(all[i] instanceof FootageItem&&all[i].file&&/PulseBackground\.png$/i.test(all[i].file.fsName)&&all[i].usedIn.length===0){all[i].remove();pulse++;}
  note(pulse,"unused Pulse footage item(s) removed");

  // 4. T00001 rename.
  var renamed=0;all=items();
  for(var i=0;i<all.length;i++){
   var it=all[i];
   if(it instanceof FolderItem&&it.name==="T00001_ScreenPass"){it.name="T00001_TitleSlam";renamed++;}
   else if(it instanceof CompItem&&it.name.indexOf(oldT1)===0){it.name=newT1+it.name.substring(oldT1.length);renamed++;}   // master, "- Preview", "- Background"
  }
  note(renamed,"item(s) renamed T00001_ScreenPass -> T00001_TitleSlam");

  // 5. Footage relinks and the image effects that name their source file.
  var relinked=0,effects=0;all=items();
  for(var i=0;i<all.length;i++){
   var it=all[i];if(!(it instanceof FootageItem)||!(it.mainSource instanceof FileSource)||!it.file)continue;
   var target=relinkTarget(it.file.fsName);if(!target)continue;
   if(!target.exists){problems.push(it.name+": relink target is missing: "+target.fsName);continue;}
   it.replace(target);relinked++;
  }
  list=comps();
  for(var i=0;i<list.length;i++)for(var k=1;k<=list[i].numLayers;k++){
   var l=list[i].layer(k),prefix="V4D_IMAGE_EFFECT_V1:";if(String(l.comment||"").indexOf(prefix)!==0)continue;
   var meta=JSON.parse(l.comment.substring(prefix.length)),changed=false,target=relinkTarget(meta.source);
   if(target){meta.source=target.fsName.replace(/\\/g,"/");changed=true;}
   var source=new File(meta.source);
   if(!source.exists||source.length!==meta.sourceLength){problems.push(list[i].name+" > "+l.name+": image effect source is missing or changed ("+meta.source+"). Recreate the image effect.");continue;}
   // A copied file keeps its bytes but not its file time; the size check above stands in for it.
   if(Math.abs(source.modified.getTime()-meta.sourceModified)>2000){meta.sourceModified=source.modified.getTime();changed=true;}
   if(changed){l.comment=prefix+JSON.stringify(meta);effects++;}
  }
  note(relinked,"footage item(s) relinked into Design/ScreenPass");note(effects,"image effect layer(s) pointed at the relinked file");

  // 6. Background previews made by the newer preview tool sat at the project root.
  var tidied=0;all=items();
  for(var i=0;i<all.length;i++){
   var f=all[i],suffix=" - Background Preview";if(!(f instanceof FolderItem)||f.name.length<=suffix.length||f.name.substring(f.name.length-suffix.length)!==suffix)continue;
   var masterName=f.name.substring(0,f.name.length-suffix.length),master=null;
   for(var j=0;j<all.length;j++)if(all[j] instanceof CompItem&&all[j].name===masterName)master=all[j];
   var id=/^(T\d{5})_/.exec(masterName);
   if(!master||!id){problems.push(f.name+": no template composition named "+masterName);continue;}
   f.parentFolder=master.parentFolder;f.name="Preview - "+id[1];tidied++;
  }
  note(tidied,"background preview folder(s) moved into their template folder");

  // 7. Identity and export path for every template.
  var templates=[],names={},guids={},identities=0,paths=0;list=comps();
  for(var i=0;i<list.length;i++)if(venueIsTemplate(list[i])){templates.push(list[i]);names[list[i].name]=(names[list[i].name]||0)+1;}
  for(var i=0;i<templates.length;i++){
   var c=templates[i];
   if(names[c.name]>1){problems.push("Two compositions are named "+c.name+". Rename one; both would export to the same file.");continue;}
   if(!VENUE_TEMPLATE_NAME.test(c.name)){problems.push(c.name+" carries template metadata but is not named T00000_Title_MASTER_<W>x<H>_<FPSx100>_v001.");continue;}
   var had=venueMetadata(c,false)!==null,meta=venueMetadata(c,true),target=exportsDir+"\\"+c.name+".v4do";
   if(!had)identities++;
   if(guids[meta.guid]){problems.push(c.name+" and "+guids[meta.guid]+" share one template identity. Rebuild one with New Template.");continue;}
   guids[meta.guid]=c.name;
   if(!meta.exportPath||fileKey(meta.exportPath)!==fileKey(target)){meta.exportPath=target;venueSaveMetadata(c,meta);paths++;}
  }
  note(identities,"template(s) given an identity");note(paths,"export path(s) set to "+exportsDir);

  // Final check of the whole project.
  list=comps();
  for(var i=0;i<list.length;i++)for(var k=1;k<=list[i].numLayers;k++)if(GRADE[list[i].layer(k).name])problems.push(list[i].name+" still has a grade layer: "+list[i].layer(k).name);
  all=items();
  for(var i=0;i<all.length;i++){
   var it=all[i];
   if(it instanceof FootageItem&&GRADE[it.name])problems.push("Grade solid still in use: "+it.name);
   if(it instanceof FootageItem&&it.mainSource instanceof FileSource&&it.file){
    if(it.footageMissing)problems.push("Missing footage: "+it.name+" ("+it.file.fsName+")");
    else if(it.file.fsName.toLowerCase().indexOf(rootKey)!==0)problems.push("Footage linked outside Design/ScreenPass: "+it.name+" ("+it.file.fsName+")");
   }
  }
  all=items();var emptySolids=0;
  for(var i=0;i<all.length;i++)if(all[i] instanceof FolderItem&&all[i].name==="Solids"&&all[i].numItems===0){all[i].remove();emptySolids++;}
  note(emptySolids,"empty Solids folder(s) removed");
  var exported=0;for(var i=0;i<templates.length;i++)if(new File(exportsDir+"\\"+templates[i].name+".v4do").exists)exported++;
  done.push(templates.length+" template(s) in the project, "+exported+" with a package in Exports");
 }finally{app.endUndoGroup();}
 app.project.save();
 var report="ScreenPass templates project\n\n"+(done.length?done.join("\n"):"Nothing to change.")+
  (problems.length?"\n\nSTILL TO FIX ("+problems.length+"):\n"+problems.join("\n"):"\n\nProject is clean.");
 // A calling script (an unattended run) sets venueQuiet and reads the report instead of an alert.
 if($.global.venueQuiet)$.global.venueReport=report;else alert(report+"\n\nSaved. Next: Window > venue4D.jsx > Export All Templates.");
})();
