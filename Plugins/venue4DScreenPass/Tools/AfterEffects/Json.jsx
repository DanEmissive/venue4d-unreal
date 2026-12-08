/* JSON for ExtendScript. After Effects runs scripts and ScriptUI panels in ExtendScript (ES3), which has no
   built-in JSON object; it only exists when some other startup script happened to define one. Every entry script
   (panel, quick export, migration, tests) includes this file first. Defines nothing if JSON already exists.
   Compact output only (no indent argument), matching how the ScreenPass tools use it. */
if(typeof JSON!=="object"||JSON===null)JSON={};
(function(){
 var escapes={'"':'\\"','\\':'\\\\','\b':'\\b','\f':'\\f','\n':'\\n','\r':'\\r','\t':'\\t'};
 function quote(s){
  return '"'+s.replace(/[\\"\u0000-\u001f\u2028\u2029]/g,function(c){
   return escapes[c]||'\\u'+('0000'+c.charCodeAt(0).toString(16)).slice(-4);
  })+'"';
 }
 function str(value){
  if(value&&typeof value==="object"&&typeof value.toJSON==="function")value=value.toJSON();
  switch(typeof value){
   case "string":return quote(value);
   case "number":return isFinite(value)?String(value):"null";
   case "boolean":return String(value);
   case "object":
    if(value===null)return "null";
    var parts=[],i,v;
    if(Object.prototype.toString.call(value)==="[object Array]"){
     for(i=0;i<value.length;i++){v=str(value[i]);parts.push(v===undefined?"null":v);}
     return "["+parts.join(",")+"]";
    }
    for(i in value){
     if(!Object.prototype.hasOwnProperty.call(value,i))continue;
     v=str(value[i]);if(v!==undefined)parts.push(quote(i)+":"+v);
    }
    return "{"+parts.join(",")+"}";
  }
  return undefined;   // undefined and functions are left out, as native JSON does
 }
 if(typeof JSON.stringify!=="function")JSON.stringify=function(value){return str(value);};
 if(typeof JSON.parse!=="function")JSON.parse=function(text){
  text=String(text);
  // Validate that only JSON tokens are present before handing the text to eval (the fast path in ExtendScript).
  var check=text.replace(/\\(?:["\\\/bfnrt]|u[0-9a-fA-F]{4})/g,"@")
                .replace(/"[^"\\\n\r]*"|true|false|null|-?\d+(?:\.\d*)?(?:[eE][+\-]?\d+)?/g,"]")
                .replace(/(?:^|:|,)(?:\s*\[)+/g,"");
  if(!/^[\],:{}\s]*$/.test(check))throw new SyntaxError("JSON.parse: invalid JSON");
  return eval("("+text.replace(/[\u2028\u2029]/g,function(c){return '\\u'+c.charCodeAt(0).toString(16);})+")");
 };
})();
