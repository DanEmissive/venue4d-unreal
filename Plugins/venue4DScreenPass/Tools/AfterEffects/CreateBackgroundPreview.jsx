#include "Json.jsx"
#include "BackgroundPreview.jsx"
(function(){
 app.beginUndoGroup("Create background-only preview");
 try {
  var comp=app.project.activeItem,background=null;
  if(comp && comp.selectedLayers.length===1){var l=comp.selectedLayers[0];if(l.guideLayer && !l.adjustmentLayer)background=l.source;}
  createVenueBackgroundPreview(comp,background);
 }catch(e){alert(String(e));}finally{app.endUndoGroup();}
})();
