#include "Json.jsx"
#include "ToolInfo.jsx"
#include "BackgroundPreview.jsx"
#include "ImageEffects.jsx"
#include "ExportOverlay.jsx"
#include "Authoring.jsx"
(function(host){
 var panel=(host instanceof Panel)?host:new Window('palette','venue4D | ScreenPass',undefined,{resizeable:true});panel.orientation='column';panel.alignChildren=['fill','top'];
 panel.add('statictext',undefined,'venue4D | ScreenPass');
 var status=panel.add('edittext',undefined,'Create a template, then export selected templates for Unreal.',{multiline:true,readonly:true});status.preferredSize=[380,85];
 function run(fn){try{status.text=fn()||'Done';}catch(e){status.text=String(e);alert(String(e));}}
 function newTemplate(){
  var d=new Window('dialog','New Template');d.orientation='column';d.alignChildren='fill';var values=[],labels=['Title','Width','Height','Frame rate','Duration (seconds)'],defaults=['NewGraphic','2048','2048','59.94','8'];
  for(var i=0;i<labels.length;i++){var g=d.add('group');g.add('statictext',undefined,labels[i]);values.push(g.add('edittext',undefined,defaults[i]));values[i].characters=22;}
  var copy=d.add('checkbox',undefined,'Start from the current template (new identity)');
  d.add('button',undefined,'Create',{name:'ok'});d.add('button',undefined,'Cancel',{name:'cancel'});if(d.show()!==1)return 'Cancelled';
  app.beginUndoGroup('New ScreenPass template');try{var c=copy.value?venueDuplicateTemplate(venueSourceComp(),values[0].text):venueNewTemplate(values[0].text,Number(values[1].text),Number(values[2].text),Number(values[3].text),Number(values[4].text));return 'Created '+c.name;}finally{app.endUndoGroup();}
 }
 function exportDialog(){
  if(!app.project.file)throw new Error('Save the AE library first.');var templates=venueTemplates();if(!templates.length)throw new Error('No templates found.');
  var d=new Window('dialog','Export Templates');d.orientation='column';d.alignChildren='fill';d.add('statictext',undefined,'Check the templates to export. Helper compositions are excluded.');
  var search=d.add('edittext',undefined,''),box=d.add('panel',undefined,'Templates');box.orientation='row';box.alignChildren=['fill','top'];var rows=box.add('group');rows.orientation='column';rows.alignChildren='fill';var scroll=box.add('scrollbar',undefined,0,0,1);scroll.preferredSize=[18,300];var checks=[],chosen={},filtered=[],current=null;
  try{current=venueSourceComp();if(current)chosen[current.id]=true;}catch(ignore){}
  function redraw(){var offset=Math.round(scroll.value);for(var j=0;j<checks.length;j++){var index=filtered[offset+j],cb=checks[j];cb.templateIndex=index;cb.visible=index!==undefined;if(index!==undefined){cb.text=templates[index].name;cb.value=!!chosen[templates[index].id];}}}
  function filter(){filtered=[];for(var j=0;j<templates.length;j++)if(templates[j].name.toLowerCase().indexOf(search.text.toLowerCase())>=0)filtered.push(j);scroll.maxvalue=Math.max(0,filtered.length-checks.length);scroll.value=0;scroll.enabled=scroll.maxvalue>0;redraw();}
  for(var i=0;i<12;i++){var cb=rows.add('checkbox',undefined,'');cb.preferredSize=[620,22];cb.onClick=function(){if(this.templateIndex!==undefined)chosen[templates[this.templateIndex].id]=this.value;};checks.push(cb);}
  scroll.onChanging=scroll.onChange=redraw;search.onChanging=filter;filter();
  var all=d.add('group');all.add('button',undefined,'Select filtered').onClick=function(){for(var i=0;i<filtered.length;i++)chosen[templates[filtered[i]].id]=true;redraw();};all.add('button',undefined,'Clear all').onClick=function(){chosen={};redraw();};
  var destination=venueDefaultExportFile(templates[0]).parent;var path=d.add('edittext',undefined,destination.fsName);path.characters=65;
  d.add('button',undefined,'Browse…').onClick=function(){var f=Folder.selectDialog('Export folder',destination);if(f){destination=f;path.text=f.fsName;}};
  d.add('statictext',undefined,'The AE library is saved after export. Unreal imports only when you request it.');
  d.add('button',undefined,'Export Selected',{name:'ok'});d.add('button',undefined,'Cancel',{name:'cancel'});if(d.show()!==1)return 'Cancelled';
  var selected=[];for(var i=0;i<templates.length;i++)if(chosen[templates[i].id])selected.push(templates[i]);if(!selected.length)throw new Error('Select at least one template.');
  destination=new Folder(path.text);if(!destination.exists)throw new Error('Choose an existing export folder.');
  var progress=new Window('palette','Exporting ScreenPass templates');progress.orientation='column';progress.alignChildren='fill';var label=progress.add('statictext',undefined,'Starting…');label.preferredSize=[650,24];var bar=progress.add('progressbar',undefined,0,selected.length);bar.preferredSize=[650,18];var cancel=false;progress.add('button',undefined,'Stop after current template').onClick=function(){cancel=true;};progress.show();
  var report;try{report=venueExportSelected(selected,destination,function(name,index,count){label.text='Exporting '+index+'/'+count+': '+name;bar.value=index-1;progress.update();return !cancel;});}finally{progress.close();}
  report+='\n\nFolder: '+destination.fsName;alert(report);return report;
 }
 panel.add('button',undefined,'New Template').onClick=function(){run(newTemplate);};
 panel.add('button',undefined,'Export Templates…').onClick=function(){run(exportDialog);};
 var tools=panel.add('dropdownlist',undefined,['Tools…','Prepare current composition','Add text','Add rectangle','Add PNG image','Background preview','Validate current template','Setup check','Bind alpha matte']);tools.selection=0;
 tools.onChange=function(){var index=tools.selection.index;if(!index)return;tools.selection=0;run(function(){
  if(index===7){var missing=[];if(!app.project.file)missing.push('Save the library first.');if(app.preferences.getPrefAsLong('Main Pref Section v2','Pref_SCRIPTING_FILE_NETWORK_SECURITY')!==1)missing.push('Enable Allow Scripts to Write Files and Access Network in AE preferences.');var fonts=['BarlowCondensed-Black','BarlowCondensed-BlackItalic','BarlowCondensed-Bold','BarlowCondensed-BoldItalic','BarlowCondensed-Regular'];for(var i=0;i<fonts.length;i++)if(!app.fonts.getFontsByPostScriptName(fonts[i]).length)missing.push('Install '+fonts[i]);return missing.length?missing.join('\n'):'Setup ready. Export folder: '+app.project.file.parent.fsName+'/Exports';}
  var c=venueSourceComp();if(index===1){venuePrepare(c);return 'Template prepared';}if(index===5){createVenueBackgroundPreview(c,null);return 'Preview ready';}if(index===6){venueValidate(c);return 'Validation passed';}
  app.beginUndoGroup('ScreenPass authoring');try{
   if(index===8){var selected=c.selectedLayers;if(selected.length!==2)throw new Error('Select the artwork and its matte layer. The upper selected layer supplies alpha.');var source=selected[0].index<selected[1].index?selected[0]:selected[1],target=selected[0].id===source.id?selected[1]:selected[0];venueBindAlphaMatte(c,target,source,false);return 'Bound alpha matte: '+source.name+' to '+target.name;}
   if(index===2){var l=c.layers.addText('TITLE');l.name='TEXT | Title';var p=l.property('ADBE Text Properties').property('ADBE Text Document'),v=p.value;v.font='BarlowCondensed-Black';v.fontSize=120;v.applyFill=true;v.fillColor=[1,1,1];v.applyStroke=false;v.justification=ParagraphJustification.CENTER_JUSTIFY;p.setValue(v);l.transform.position.setValue([c.width*.5,c.height*.5]);}
   if(index===3)venueShape(c,'SHAPE | Rectangle',[[0,0],[400,0],[400,200],[0,200]],[1,1,1],0,false);
   if(index===4){var file=File.openDialog('Choose PNG','*.png');if(!file)return 'Cancelled';c.layers.add(app.project.importFile(new ImportOptions(file)));}
   return 'Added artwork';
  }finally{app.endUndoGroup();}
 });};
 $.global.venueOverlayPanel=panel;panel.onResizing=panel.onResize=function(){this.layout.resize();};panel.layout.layout(true);if(panel instanceof Window){panel.center();panel.show();}
})($.global.venueOverlayPanelHost||this);
