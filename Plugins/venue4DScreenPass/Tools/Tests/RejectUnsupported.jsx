var target=new File(new File($.fileName).parent.fsName+"/Fixtures/Generated/Overlay/rejected-export.v4do");
target.encoding="UTF-8";target.open("w");target.write("previous-good-export");target.close();
var probe=app.project.items.addComp("__OverlayValidation_Unsupported",64,64,1,1,30);
try{
 var layer=probe.layers.addShape(),group=layer.property("ADBE Root Vectors Group").addProperty("ADBE Vector Group");
 var contents=group.property("ADBE Vectors Group"),path=contents.addProperty("ADBE Vector Shape - Group");
 var s=new Shape();s.vertices=[[0,0],[40,0],[20,40]];s.inTangents=[[0,0],[-4,0],[0,0]];s.outTangents=[[4,0],[0,0],[0,0]];s.closed=true;
 path.property("ADBE Vector Shape").setValue(s);contents.addProperty("ADBE Vector Graphic - Fill");
 var rejected=false;
 try{exportScreenPass(probe,target);}catch(e){rejected=String(e).indexOf("Bezier paths")>=0;}
 target.open("r");var retained=target.read();target.close();
 if(!rejected||retained!=="previous-good-export")throw new Error("Unsupported export preservation test failed");
 return {unsupportedBezierRejected:true,previousFilePreserved:true};
}finally{probe.remove();}

