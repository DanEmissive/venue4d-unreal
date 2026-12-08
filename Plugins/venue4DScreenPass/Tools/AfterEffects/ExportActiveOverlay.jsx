#include "Json.jsx"
#include "ImageEffects.jsx"
#include "ExportOverlay.jsx"
#include "Authoring.jsx"
(function(){
 try{
  var comp=venueSourceComp();
  if(!comp||!comp.layers)throw new Error("Select an overlay composition first.");
  var target=File.saveDialog("Export venue4D ScreenPass","venue4D ScreenPass:*.v4do");
  if(!target)return;
  if(!/\.v4do$/i.test(target.name))target=new File(target.fsName+".v4do");
  var result=venueExport(comp,target);
  alert("Exported "+result.layers+" layers to:\n"+result.path);
 }catch(e){alert(String(e));}
})();
