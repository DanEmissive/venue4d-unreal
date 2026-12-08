#include "../AfterEffects/Json.jsx"
#include "../AfterEffects/BackgroundPreview.jsx"
#include "../AfterEffects/ImageEffects.jsx"
#include "../AfterEffects/ExportOverlay.jsx"
#include "../AfterEffects/Authoring.jsx"
function testVenueArtistTools(){
 var ids={},active=app.project.activeItem,result={};for(var i=1;i<=app.project.numItems;i++)ids[app.project.item(i).id]=true;
 try{
  var c=venueNewTemplate('PanelAcceptance',512,512,60,4);
  var a=venueShape(c,'Target',[[0,0],[512,0],[512,512],[0,512]],[1,0,0],0,false);
  var b=venueShape(c,'Matte',[[0,0],[256,0],[256,512],[0,512]],[1,1,1],0,false);
  result.matte=venueBindAlphaMatte(c,a,b,false);result.valid=venueValidate(c);
  var p=createVenueBackgroundPreview(c,null);c.name='PanelAcceptanceRenamed';c.width=768;c.height=768;c.duration=5;
  var q=createVenueBackgroundPreview(c,null),preview=null,bg=null;
  for(var i=1;i<=app.project.numItems;i++){var item=app.project.item(i);if(item.id===q.previewId)preview=item;if(item.id===q.backgroundId)bg=item;}
  if(p.previewId!==q.previewId||preview.width!==768||preview.duration!==5)throw new Error('Preview did not update in place');
  function checkExpressions(group){for(var k=1;k<=group.numProperties;k++){var prop=group.property(k);if(prop.numProperties)checkExpressions(prop);else if(prop.canSetExpression&&prop.expressionEnabled){prop.valueAtTime(1,false);if(prop.expressionError)throw new Error(prop.expressionError);}}}
  for(var i=1;i<=bg.numLayers;i++)checkExpressions(bg.layer(i));
  result.preview=q;result.updatedSize=[preview.width,preview.height];return result;
 }finally{
  // Remove only the items created by this isolated probe, retaining all existing artwork.
  for(var i=app.project.numItems;i>=1;i--)if(!ids[app.project.item(i).id])app.project.item(i).remove();
  if(active&&active.openInViewer)active.openInViewer();
 }
}
