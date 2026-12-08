#include "Json.jsx"
#include "ImageEffects.jsx"
(function(){try{
 var comp=app.project.activeItem;if(!comp||!comp.layers)throw new Error("Open the master composition first");
 var binding=prompt("Shared image binding to replace","Logo");if(binding===null)return;
 var file=File.openDialog("Choose the replacement PNG's generated .venue-image.json");if(!file)return;
 var preview=readVenueImagePreview(file.fsName);
 app.beginUndoGroup("Replace shared image");try{replaceVenueSharedImage(comp,binding,preview);}finally{app.endUndoGroup();}
}catch(e){alert(String(e));}})();
