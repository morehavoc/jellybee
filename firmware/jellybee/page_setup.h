// Wi-Fi setup page, served on the "Jellybee-Setup" access point (and at /wifi).
#pragma once
#include <pgmspace.h>

static const char PAGE_SETUP[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Jellybee setup</title>
<style>
body{margin:0;font:17px/1.4 system-ui,sans-serif;background:#fff8e6;color:#3a2a10}
main{max-width:420px;margin:auto;padding:20px}
h1{font-size:1.6em;margin:.2em 0}
.card{background:#fff;border-radius:16px;padding:16px;box-shadow:0 2px 8px #0001;margin:14px 0}
label{display:block;font-weight:600;margin:12px 0 4px}
input,select,button{width:100%;box-sizing:border-box;font:inherit;padding:12px;border-radius:10px;border:1px solid #d9c49a}
button{background:#f5b400;border:0;font-weight:700;margin-top:16px;color:#3a2a10}
button.link{background:none;color:#a06a00;padding:6px;margin:4px 0 0;font-weight:600}
#msg{margin-top:12px;font-weight:600}
small{color:#7a6540}
</style></head><body><main>
<h1>&#x1F41D; Jellybee setup</h1>
<p><a href="/app">Use Jellybee without Wi-Fi</a> · Keeps your saved network. Open http://192.168.4.1/app in your regular browser and save your access key for home.</p>
<p>Pick your home Wi-Fi so Jellybee can join it. Then you'll find it at <b>http://jellybee.local</b>.</p>
<div class="card">
<label for="pick">Network</label>
<select id="pick"><option value="">Looking for networks...</option></select>
<button class="link" onclick="scan(1)">Look again</button>
<label for="ssid">Network name</label>
<input id="ssid" autocapitalize="none" autocorrect="off" maxlength="32">
<label for="pw">Password</label>
<input id="pw" type="password" maxlength="63">
<label><input type="checkbox" style="width:auto" onclick="pw.type=this.checked?'text':'password'"> show password</label>
<button onclick="save()">Join this network</button>
<div id="msg"></div>
</div>
<small>Jellybee only works on 2.4 GHz Wi-Fi (most home routers offer it).</small>
</main><script>
pick.onchange=()=>{if(pick.value)ssid.value=pick.value};
async function scan(again){
  try{
    const r=await fetch('/api/scan'+(again?'?rescan=1':''));const list=await r.json();
    if(again||!list.length){setTimeout(()=>scan(0),4000)}
    if(!list.length)return;
    list.sort((a,b)=>b.rssi-a.rssi);
    pick.innerHTML='<option value="">Choose...</option>'+list.map(n=>{const o=document.createElement('option');o.value=n.ssid;o.textContent=n.ssid+(n.open?' (open)':'')+'  '+(n.rssi>-60?'▂▄▆':n.rssi>-75?'▂▄':'▂');return o.outerHTML}).join('');
  }catch(e){setTimeout(()=>scan(0),4000)}
}
async function save(){
  msg.textContent='Saving...';
  const h={'Content-Type':'application/json'};const k=localStorage.jbKey;if(k)h.Authorization='Bearer '+k;
  try{
    const r=await fetch('/api/wifi',{method:'POST',headers:h,body:JSON.stringify({ssid:ssid.value,password:pw.value})});
    const j=await r.json();msg.textContent=j.message||j.error;
  }catch(e){msg.textContent='Could not reach Jellybee.'}
}
scan(0);
</script></body></html>)HTML";
