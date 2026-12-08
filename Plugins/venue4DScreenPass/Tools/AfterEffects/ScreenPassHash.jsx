/* SHA-256 for UTF-8 manifests and binary resource bytes; independent of local paths and mtimes. */
function screenPassHashPure(s,binary){
 if(!binary)s=unescape(encodeURIComponent(s));
 var k=[],h=[],p=2,n=0,j;
 while(n<64){var prime=true;for(j=2;j*j<=p;j++)if(p%j===0){prime=false;break;}if(prime){if(n<8)h[n]=(Math.sqrt(p)*4294967296)|0;k[n++]=(Math.pow(p,1/3)*4294967296)|0;}p++;}
 var len=s.length,w=[],i;for(i=0;i<len;i++)w[i>>2]=(w[i>>2]||0)|((s.charCodeAt(i)&255)<<(24-(i%4)*8));
 w[len>>2]=(w[len>>2]||0)|(128<<(24-(len%4)*8));var end=(((len+8)>>6)+1)*16;w[end-2]=Math.floor(len/536870912);w[end-1]=(len*8)|0;
 function r(x,n){return (x>>>n)|(x<<(32-n));}
 for(i=0;i<end;i+=16){var a=h.slice(0),q=[];for(j=0;j<64;j++){var x,y;if(j<16)q[j]=w[i+j]||0;else{x=q[j-15];y=q[j-2];q[j]=((r(x,7)^r(x,18)^(x>>>3))+q[j-16]+(r(y,17)^r(y,19)^(y>>>10))+q[j-7])|0;}var t=(a[7]+(r(a[4],6)^r(a[4],11)^r(a[4],25))+((a[4]&a[5])^(~a[4]&a[6]))+k[j]+q[j])|0;var u=((r(a[0],2)^r(a[0],13)^r(a[0],22))+((a[0]&a[1])^(a[0]&a[2])^(a[1]&a[2])))|0;a=[(t+u)|0,a[0],a[1],a[2],(a[3]+t)|0,a[4],a[5],a[6]];}for(j=0;j<8;j++)h[j]=(h[j]+a[j])|0;}
 var out='';for(i=0;i<8;i++)out+=('00000000'+(h[i]>>>0).toString(16)).slice(-8);return out;
}
function screenPassFileHash(path){var f=path instanceof File?path:new File(path),nativeHash=screenPassNativeFileHash(f);if(nativeHash)return nativeHash;if(f.length>65536)throw new Error('Fast SHA-256 is unavailable. Export stopped before publishing; check Windows certutil availability.');f.encoding='BINARY';if(!f.open('r'))throw new Error('Cannot read '+f.fsName);var s;try{s=f.read();}finally{f.close();}return screenPassHashPure(s,true);}
function screenPassSourceFile(path){var f=new File(path);if(!/^([A-Za-z]:|\/)/.test(path)){if(!app.project.file)throw new Error('Save the library first');f=new File(app.project.file.parent.fsName+'/'+path);}return f;}
function screenPassRelativeSource(path){if(!app.project.file)return path;return new File(path).getRelativeURI(app.project.file.parent.absoluteURI);}

// Call the Windows hash utility directly; no shell script or path interpolation.
// Large inputs fail closed if unavailable instead of freezing AE in the ES3 fallback.
function screenPassNativeFileHash(file){
 if($.os.toLowerCase().indexOf('windows')<0||typeof system==='undefined')return null;
 if(file.fsName.indexOf('"')>=0)throw new Error('Unsupported quote in file path');
 try{
  var output=system.callSystem('"'+Folder.system.fsName+'/certutil.exe" -hashfile "'+file.fsName+'" SHA256'),lines=output.split(/[\r\n]+/);
  for(var i=0;i<lines.length;i++){var value=lines[i].replace(/\s/g,'').toLowerCase();if(/^[a-f0-9]{64}$/.test(value))return value;}
 }catch(ignore){}
 return null;
}
function screenPassHash(s,binary){
 if(s.length<8192)return screenPassHashPure(s,binary);
 var file=new File(Folder.temp.fsName+'/screenpass-hash-'+new Date().getTime()+'-'+Math.floor(Math.random()*1000000000)+'.bin');
 file.encoding='BINARY';if(!file.open('w'))throw new Error('Cannot stage export hash input.');
 try{if(!file.write(binary?s:unescape(encodeURIComponent(s))))throw new Error('Cannot stage hash input');file.close();return screenPassFileHash(file);}finally{file.close();if(file.exists)file.remove();}
}
