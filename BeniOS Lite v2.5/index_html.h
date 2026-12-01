#pragma once
#include <Arduino.h>
// Viewer page: shows the ESP32-drawn framebuffer and sends mouse/keyboard back.
static const char INDEX_HTML[] PROGMEM = R"BENI(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"><title>BeniOS Lite</title>
<style>html,body{margin:0;height:100%;background:#02091c;overflow:hidden}
body{display:flex;align-items:center;justify-content:center}
canvas{image-rendering:pixelated;image-rendering:crisp-edges;box-shadow:0 0 60px #1e7bff55;touch-action:none;outline:0;cursor:default}
#s{position:fixed;right:8px;top:6px;font:12px system-ui;color:#6fb5ff;opacity:.8}</style></head><body>
<canvas id=c width=480 height=272 tabindex=0></canvas><div id=s></div><div style="position:fixed;left:8px;top:6px;font:12px system-ui;color:#6fb5ff"><button id=pic style="background:#1e7bff;color:#fff;border:0;border-radius:6px;padding:4px 10px;cursor:pointer;opacity:.8">Picture</button> <span id=bgst></span></div>
<script>
const P=[0x04122e,0x061a3f,0x0b2a66,0x0e3c94,0x1556c4,0x1e7bff,0x4796ff,0x6fb5ff,0xa9d3ff,0xe8f2ff,0xffffff,0x8aa0c0,0x3a4a66,0xe5484d,0xf5c542,0x3ecf8e],W=480,H=272,cv=document.getElementById('c'),cx=cv.getContext('2d'),st=document.getElementById('s');
const img=cx.createImageData(16,16),u32=new Uint32Array(img.data.buffer);
const pal=P.map(v=>0xff000000|((v&255)<<16)|(v&0xff00)|(v>>16));
function fit(){const k=Math.min(innerWidth/W,innerHeight/H),i=k>=1?Math.floor(k):k;cv.style.width=W*i+'px';cv.style.height=H*i+'px'}
addEventListener('resize',fit);fit();
let ver=0,q=[],off=0;
function apply(b){const d=new DataView(b.buffer),n=d.getUint16(4,true);ver=d.getUint32(0,true);let o=6;
 for(let t=0;t<n;t++){const tx=b[o],ty=b[o+1];o+=2;
  for(let r=0;r<16;r++)for(let i=0;i<8;i++){const v=b[o++];u32[r*16+i*2]=pal[v>>4];u32[r*16+i*2+1]=pal[v&15]}
  cx.putImageData(img,tx*16,ty*16)}}
async function tick(){
 if(playing){setTimeout(tick,400);return}
 const e=q.splice(0,q.length).join(',');
 try{const r=await fetch('/fb?v='+ver+(e?'&e='+encodeURIComponent(e):''),{cache:'no-store'});apply(new Uint8Array(await r.arrayBuffer()));const vu=r.headers.get('X-Beni-Video');if(vu&&!playing)openVideo(decodeURIComponent(vu));st.textContent='';off=0}
 catch(x){st.textContent='reconnecting...';off=1}
 setTimeout(tick,off?500:(q.length?0:40))}

let playing=false,vbox=null;
function openVideo(u){playing=true;vbox=document.createElement('div');
 vbox.style.cssText='position:fixed;inset:0;background:#000d;z-index:9;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:10px';
 const v=document.createElement('video');v.controls=true;v.autoplay=true;v.style.cssText='max-width:94vw;max-height:80vh;background:#000;border-radius:8px';
 v.src=(typeof base!=='undefined'?base:'')+'/vid?url='+encodeURIComponent(u);
 const b=document.createElement('button');b.textContent='Close video (back to BeniOS)';b.style.cssText='background:#1e7bff;color:#fff;border:0;border-radius:8px;padding:8px 16px;cursor:pointer;font:14px system-ui';
 const m=document.createElement('div');m.style.cssText='color:#a9d3ff;font:13px system-ui';m.textContent='Streaming through the ESP32 - low bitrate files work best. Buffering is normal.';
 v.onerror=()=>m.textContent='Cannot play this link (needs a direct .mp4/.webm file the browser can decode).';
 b.onclick=()=>{v.pause();v.removeAttribute('src');v.load();vbox.remove();playing=false;q.push('v')};
 vbox.append(v,m,b);document.body.append(vbox)}

function pickBg(){const i=document.createElement('input');i.type='file';i.accept='image/*';
 i.onchange=async()=>{const f=i.files[0];if(!f)return;const note=document.getElementById('bgst');note.textContent='converting...';
  try{const im=await createImageBitmap(f),c=document.createElement('canvas');c.width=480;c.height=272;const g=c.getContext('2d');
   const k=Math.max(480/im.width,272/im.height),w=im.width*k,h=im.height*k;g.drawImage(im,(480-w)/2,(272-h)/2,w,h);
   const d=g.getImageData(0,0,480,272).data,rb=1440,sz=54+rb*272,b=new Uint8Array(sz),v=new DataView(b.buffer);
   b[0]=66;b[1]=77;v.setUint32(2,sz,true);v.setUint32(10,54,true);v.setUint32(14,40,true);v.setInt32(18,480,true);v.setInt32(22,272,true);v.setUint16(26,1,true);v.setUint16(28,24,true);v.setUint32(34,rb*272,true);
   for(let y=0;y<272;y++)for(let x=0;x<480;x++){const s=((271-y)*480+x)*4,o=54+y*rb+x*3;b[o]=d[s+2];b[o+1]=d[s+1];b[o+2]=d[s]}
   const fd=new FormData();fd.append('f',new Blob([b],{type:'image/bmp'}),'pic'+(Date.now()%100000)+'.bmp');
   note.textContent='uploading to SD...';const r=await fetch((typeof base!=='undefined'?base:'')+'/upload',{method:'POST',body:fd});
   note.textContent=r.ok?'background set!':'failed: '+await r.text()}catch(e){note.textContent='failed (is the SD card in?)'}
  setTimeout(()=>note.textContent='',5000)};i.click()}
function mv(e){const r=cv.getBoundingClientRect(),x=Math.floor((e.clientX-r.left)*W/r.width),y=Math.floor((e.clientY-r.top)*H/r.height),t='m'+x+':'+y;
 if(q.length&&q[q.length-1][0]=='m')q[q.length-1]=t;else q.push(t)}
cv.addEventListener('pointermove',mv);
cv.addEventListener('pointerdown',e=>{cv.setPointerCapture(e.pointerId);mv(e);q.push('d');e.preventDefault()});
cv.addEventListener('pointerup',e=>{mv(e);q.push('u')});
cv.addEventListener('contextmenu',e=>e.preventDefault());
cv.addEventListener('wheel',e=>{q.push('w'+(e.deltaY>0?1:-1));e.preventDefault()},{passive:false});
const SP={Backspace:8,Enter:13,Escape:27,Tab:9,ArrowUp:38,ArrowDown:40,ArrowLeft:37,ArrowRight:39,PageUp:33,PageDown:34,Home:36,End:35,Delete:46};
addEventListener('keydown',e=>{if(e.metaKey||(e.ctrlKey&&!e.altKey&&!e.getModifierState('AltGraph')))return;
 if(e.key.length==1){q.push('k'+e.key.charCodeAt(0));e.preventDefault()}else if(SP[e.key]){q.push('s'+SP[e.key]);e.preventDefault()}});
addEventListener('paste',e=>{const t=(e.clipboardData.getData('text')||'').slice(0,200);for(const ch of t)q.push('k'+ch.charCodeAt(0));e.preventDefault()});
document.getElementById('pic').onclick=pickBg;cv.focus();tick();
</script></body></html>)BENI";
