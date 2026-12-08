(function(){
 var c=app.project.items.addComp("__ScreenPass_OriginalCurveValidation",640,360,1,3,30);
 try{
  var l=c.layers.addShape();l.name="Original curve cases";
  var p=l.transform.position;p.dimensionsSeparated=true;
  var x=p.getSeparationFollower(0),y=p.getSeparationFollower(1);
  x.setValueAtTime(0,-200);x.setValueAtTime(.5,100);x.setValueAtTime(1,20);x.setValueAtTime(2,200);
  x.setInterpolationTypeAtKey(1,KeyframeInterpolationType.HOLD,KeyframeInterpolationType.HOLD);
  x.setInterpolationTypeAtKey(2,KeyframeInterpolationType.LINEAR,KeyframeInterpolationType.LINEAR);
  x.setInterpolationTypeAtKey(3,KeyframeInterpolationType.BEZIER,KeyframeInterpolationType.BEZIER);
  x.setInterpolationTypeAtKey(4,KeyframeInterpolationType.BEZIER,KeyframeInterpolationType.BEZIER);
  x.setTemporalEaseAtKey(3,[new KeyframeEase(-30,45)],[new KeyframeEase(50,70)]);
  x.setTemporalEaseAtKey(4,[new KeyframeEase(20,75)],[new KeyframeEase(0,33)]);
  y.setValueAtTime(.25,200);y.setValueAtTime(2.75,-100);
  y.setTemporalEaseAtKey(1,[new KeyframeEase(0,33)],[new KeyframeEase(-80,65)]);
  y.setTemporalEaseAtKey(2,[new KeyframeEase(-40,60)],[new KeyframeEase(0,33)]);
  var result=exportScreenPass(c,new File(new File($.fileName).parent.fsName+"/Fixtures/Generated/OriginalKeys/curve-cases.v4do"));
  var reject=new File(new File($.fileName).parent.fsName+"/Fixtures/Generated/OriginalKeys/rejected.v4do");reject.open("w");reject.write("sentinel");reject.close();
  x.expression="value+10";var rejected=false;try{exportScreenPass(c,reject);}catch(e){rejected=String(e).indexOf("expressions")>=0;}
  reject.open("r");var untouched=reject.read()==="sentinel";reject.close();
  if(!rejected||!untouched)throw new Error("Unsupported export did not stop cleanly");
  return {exported:result,expressionRejected:rejected,destinationPreserved:untouched};
 }finally{c.remove();}
})();
