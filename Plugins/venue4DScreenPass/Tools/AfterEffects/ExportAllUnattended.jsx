/* Unattended Export All, for running from a terminal or an agent instead of the panel:
     "C:\Program Files\Adobe\Adobe After Effects 2026\Support Files\AfterFX.exe" -r "<checkout>\Plugins\venue4DScreenPass\Tools\AfterEffects\ExportAllUnattended.jsx"
   Opens Plugins/ScreenPassLibrary/Design/ScreenPassTemplates.aep, runs the (re-runnable) migration check, exports every
   template into Design/Exports next to it, saves, and writes progress to Saved/ScreenPass/ExportAll.log in the project.
   No dialogs. A running Unreal editor imports the packages as they land. For another overlay pack, change LIBRARY. */
(function(){
 var LIBRARY="ScreenPassLibrary";
 var tools=new File($.fileName).parent,root=tools.parent.parent.parent.parent;   // Tools/AfterEffects -> venue4DScreenPass -> Plugins -> project root
 var aep=new File(root.fsName+"/Plugins/"+LIBRARY+"/Design/ScreenPassTemplates.aep"),logFolder=new Folder(root.fsName+"/Saved/ScreenPass");
 if(!logFolder.exists)logFolder.create();
 var logFile=new File(logFolder.fsName+"/ExportAll.log"),lines=[],t0=new Date().getTime();
 function stamp(text){lines.push("["+Math.round((new Date().getTime()-t0)/1000)+"s] "+text);logFile.encoding="UTF-8";logFile.open("w");logFile.write(lines.join("\n"));logFile.close();}
 app.beginSuppressDialogs();
 try{
  if(!app.project||!app.project.file||app.project.file.fsName.toLowerCase()!==aep.fsName.toLowerCase())app.open(aep);
  stamp("Opened "+app.project.file.fsName);
  $.global.venueQuiet=true;$.global.venueReport="";
  $.evalFile(new File(tools.fsName+"/MigrateTemplatesProject.jsx"));
  stamp("MIGRATION CHECK\n"+$.global.venueReport);
  $.evalFile(new File(tools.fsName+"/Json.jsx"));$.evalFile(new File(tools.fsName+"/ImageEffects.jsx"));
  $.evalFile(new File(tools.fsName+"/ExportOverlay.jsx"));$.evalFile(new File(tools.fsName+"/Authoring.jsx"));
  app.beginUndoGroup("Export All Templates");
  try{var report=venueExportAll(function(name,i,n){stamp("exporting "+i+"/"+n+" "+name);});stamp("EXPORT ALL\n"+report);}finally{app.endUndoGroup();}
  app.project.save();
  stamp("Saved. DONE");
 }catch(e){stamp("ERROR: "+(e&&e.message?e.message:String(e))+(e&&e.line?" (line "+e.line+")":""));stamp("DONE WITH ERROR");}
 finally{delete $.global.venueQuiet;delete $.global.venueReport;app.endSuppressDialogs(false);}
})();
