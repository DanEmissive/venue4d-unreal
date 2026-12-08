#include "Json.jsx"
#include "ImageEffects.jsx"
(function(){
 try{
  var comp=app.project.activeItem;if(!comp||!comp.selectedLayers||comp.selectedLayers.length!==1)throw new Error("Select one PNG layer for original/silhouette, or one shape layer for an outline preview");
  var file=File.openDialog("Choose the PNG's generated .venue-image.json preview");if(!file)return;
  var mode=prompt("Mode: original, silhouette or outline","outline");if(mode===null)return;
  var binding=prompt("Shared image binding","Logo");if(binding===null)return;
  var width=prompt("Outline width in composition pixels","4");if(width===null)return;
  var contours=prompt("Contours: all or exterior","exterior");if(contours===null)return;
  var color=[1,1,1];if(mode!=="original"){var hex=prompt("Effect color, six hex digits","FFFFFF");if(hex===null)return;hex=hex.replace(/^#/,"");if(!/^[0-9a-fA-F]{6}$/.test(hex))throw new Error("Enter six hex digits");color=[parseInt(hex.substr(0,2),16)/255,parseInt(hex.substr(2,2),16)/255,parseInt(hex.substr(4,2),16)/255];}
  app.beginUndoGroup("Venue image effect");try{setVenueImageEffect(comp.selectedLayers[0],{mode:mode,binding:binding,width:Number(width),contours:contours,color:color},readVenueImagePreview(file.fsName));}finally{app.endUndoGroup();}
 }catch(e){alert(String(e));}
})();

