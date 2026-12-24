// The main page: one self-contained file (inline CSS and JS) so it works with no internet.
// Every action calls the REST API with the key kept in this browser's localStorage.
#pragma once
#include <pgmspace.h>

static const char PAGE_MAIN[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Jellybee</title>
<style>
:root{--honey:#f5b400;--deep:#c77d00;--ink:#3a2a10;--soft:#7a6540;--bg:#fff8e6;--card:#fff}
body{margin:0;font:16px/1.45 system-ui,sans-serif;background:var(--bg);color:var(--ink);
 background-image:radial-gradient(circle at 20px 20px,#f5b40014 12px,transparent 13px);background-size:40px 40px}
main{max-width:520px;margin:auto;padding:14px}
header{display:flex;flex-wrap:wrap;align-items:center;gap:10px}
h1{font-size:1.7em;margin:.2em 0;flex:1}
h2{font-size:1.1em;margin:0 0 10px}
nav button{width:auto;margin:0 0 0 6px;padding:8px 12px}
.card{background:var(--card);border-radius:18px;padding:16px;box-shadow:0 2px 10px #0001;margin:12px 0}
.row{display:flex;gap:10px;align-items:center}
.big{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
button{font:inherit;font-weight:700;border:0;border-radius:12px;padding:12px;background:var(--honey);color:var(--ink);cursor:pointer}
button.alt{background:#f1e4c4}
button.warn{background:#e8553e;color:#fff}
button:disabled{opacity:.5}
.big button{font-size:1.5em;padding:18px 0}
input,select{font:inherit;padding:10px;border-radius:10px;border:1px solid #d9c49a;box-sizing:border-box;width:100%;background:#fff}
input[type=color]{height:46px;padding:3px;cursor:pointer}
input[type=range]{padding:0}
label{font-weight:600;display:block;margin:12px 0 4px}
.sw{display:flex;align-items:center;justify-content:space-between;margin:12px 0 4px;font-weight:600}
.sw input{width:auto;transform:scale(1.4)}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:6px 14px}
.stats b{display:block;font-size:1.4em}
small,.soft{color:var(--soft)}
#result{min-height:1.4em;margin-top:10px;font-weight:600}
ul{list-style:none;padding:0;margin:0}
li{padding:8px 0;border-bottom:1px solid #f1e4c4;display:flex;gap:8px}
li .n{font-weight:800;min-width:2.2em;text-align:right}
.bad{color:#c0392b}
.key{font-family:ui-monospace,monospace;font-size:1.1em;word-break:break-all;background:#fff3c4;padding:8px;border-radius:8px}
.hide{display:none}
#lights div{margin:8px 0}#lights small{display:block;padding:8px 10px;border-left:3px solid var(--honey)}
[hidden]{display:none!important}</style></head><body><main>
<header><h1>&#x1F41D; Jellybee</h1>
<nav id="nav" hidden><button class="alt" id="tabHome" onclick="tab('home')">Home</button><button class="alt" id="tabSet" onclick="tab('set')">Settings</button><button class="alt" onclick="tab('debug')">Debug</button></nav></header>

<div class="card hide" id="keyCard">
 <h2>Your key</h2>
 <p>New phone? Get the key here, then authorize this browser.</p>
 <button id="getKey" onclick="getKey()">Get key</button>
 <div hidden id="keyStage"><div class="key" id="keyShow"></div>
 <button id="authorize" onclick="authorize()">Authorize</button></div>
 <p role="status" id="keyMessage"></p>
</div>

<div id="controls" hidden><section id="debug" class="hide">
<h2>Hardware check</h2><p id="readings" style="white-space:pre-line">Waiting for readings…</p>
<button onclick="post('/api/sound/preview',{})">Play chime</button>
<div class="card"><h2>Manual de-jam</h2>
<p>Keep hands clear. Beans may fall. Unplug before touching the wheel.</p>
<label for="moveLevel">One move per press</label>
<select id="moveLevel"><option value="1">1 · Reverse 45°</option><option value="2">2 · Shimmy three times</option><option value="3">3 · Reverse 90° and return</option></select>
<div class="row" style="margin-top:10px"><button id="dejam" disabled onclick="dejamOnce()">De-jam</button>
<button id="jamStop" class="warn" disabled onclick="stopRecovery()">Stop</button></div>
<p id="jamResult" role="status"></p></div>
<div id="bench" class="hide"><p>Empty hopper only. Secure the motor and keep clear.</p>
<button id="jog" onclick="jogMotor()">Turn one pocket</button></div>
</section>
<section id="home">
<div class="card">
 <h2>Give beans</h2>
 <div class="big"><button onclick="give(1)">1</button><button onclick="give(3)">3</button><button onclick="give(5)">5</button></div>
 <div class="row" style="margin-top:10px"><input id="custom" type="number" min="1" max="40" placeholder="How many?" inputmode="numeric">
 <button style="width:7em" onclick="give(+custom.value)">Give</button></div>
 <input id="reason" style="margin-top:10px" maxlength="95" placeholder="What for? (optional)">
 <div id="result"></div>
 <button class="warn hide" id="stopBtn" onclick="post('/api/stop',{})">Stop</button>
</div>
<div class="card">
 <h2>Today</h2>
 <div class="stats">
  <div><b id="sToday">-</b><small>beans today</small></div>
  <div><b id="sLeft">-</b><small>left under the daily cap</small></div>
  <div><b id="sTotal">-</b><small>all time</small></div>
  <div><b id="sVolt">-</b><small>power</small></div>
 </div>
 <p class="soft" id="sLine"></p>
</div>
<div class="card" id="lights"><h2>What the lights mean</h2>
 <div><b><span style="color:#cf7900">●</span> Amber blinking</b> · No further drops after recovery. Check the hopper. If full, the wheel may be stuck.</div>
 <div><b><span style="color:#c63329">●</span> Red pulsing</b> · Jam. Automatic recovery gave up.</div>
 <small>Unplug before clearing the wheel or chute. Both warnings clear after 30 minutes or when dispensing starts again.</small>
 <div><b><span style="color:#2475ce">●</span> Blue chase</b> · Wi-Fi setup. Join Jellybee-Setup.</div>
 <div><b>Slow chase</b> · Ready. <b>Fast chase</b> · Dispensing. <b>Warm flash</b> · Bean detected.</div>
</div>
<div class="card"><h2>Recent</h2><ul id="hist"></ul><small>Kept since the last restart.</small></div>
</section>

<section id="set" class="hide">
<div class="card"><h2>Limits</h2>
 <label for="cap">Daily cap (beans per day)</label><input id="cap" type="number" min="1" max="500" onchange="save({daily_cap:+this.value})">
 <label for="per">Most beans in one go</label><input id="per" type="number" min="1" max="40" onchange="save({per_call_max:+this.value})">
 <small>Apps and AIs get these limits too. Hard limit 40 per go.</small>
</div>
<div class="card"><h2>Sound</h2>
 <label for="vol">Volume <span id="volN"></span></label><input id="vol" type="range" min="0" max="100" oninput="volN.textContent=this.value" onchange="save({volume:+this.value})">
 <div class="sw">Mute<input id="mute" type="checkbox" onchange="save({muted:this.checked})"></div>
 <button class="alt" onclick="post('/api/sound/preview',{})">Play the chime</button>
</div>
<div class="card"><h2>Lights</h2>
 <div class="sw">Lights on<input id="ledon" type="checkbox" onchange="save({leds_on:this.checked})"></div>
 <label for="infinityColor">Infinity symbol</label>
 <input type="color" id="infinityColor" onchange="save({infinity_color:parseInt(this.value.slice(1),16)})">
 <label for="glowColor">Cylinder glow</label>
 <input type="color" id="glowColor" onchange="save({glow_color:parseInt(this.value.slice(1),16)})">
 <label for="bri">Brightness <span id="briN"></span></label><input id="bri" type="range" min="0" max="100" oninput="briN.textContent=this.value" onchange="save({brightness:+this.value})">
</div>
<div class="card"><h2>Webhook</h2>
 <p class="soft">After each dispense Jellybee can tell another service. A Beeminder goal URL
 (https://www.beeminder.com/<i>you</i>/<i>goal</i>) adds a datapoint; any other URL gets a JSON POST.</p>
 <label for="whu">URL (empty = off)</label><input id="whu" type="url" maxlength="200" onchange="save({webhook_url:this.value.trim()})">
 <label for="wht">Token <span id="whtState" class="soft"></span></label>
 <div class="row"><input id="wht" type="password" maxlength="200" placeholder="Beeminder auth token or Bearer token">
 <button class="alt" style="width:6em" onclick="save({webhook_token:wht.value.trim()}).then(()=>wht.value='')">Save</button></div>
 <label for="whv">Value sent</label><select id="whv" onchange="save({webhook_value:this.value})">
 <option value="trigger">1 per dispense</option><option value="beans">Number of beans</option></select>
 <small id="whLast"></small>
</div>
<div class="card"><h2>Time zone</h2>
 <select id="tz" onchange="save({tz:this.value})">
 <option value="EST5EDT,M3.2.0,M11.1.0">US Eastern</option><option value="CST6CDT,M3.2.0,M11.1.0">US Central</option>
 <option value="MST7MDT,M3.2.0,M11.1.0">US Mountain</option><option value="MST7">Arizona</option>
 <option value="PST8PDT,M3.2.0,M11.1.0">US Pacific</option><option value="AKST9AKDT,M3.2.0,M11.1.0">Alaska</option>
 <option value="HST10">Hawaii</option><option value="GMT0BST,M3.5.0/1,M10.5.0">UK</option>
 <option value="CET-1CEST,M3.5.0,M10.5.0/3">Central Europe</option><option value="UTC0">UTC</option></select>
 <small>The day (and the daily cap) starts at midnight here.</small>
</div>
<div class="card"><h2>Key</h2>
 <p><a href="/api/docs" target="_blank" rel="noopener">API reference · REST, webhooks and MCP</a></p>
 <p class="soft">Apps, scripts and AIs use this key (Authorization: Bearer ...).</p>
 <div class="key" id="keyCur"></div>
 <div class="row" style="margin-top:10px"><button class="alt" id="keyToggle" onclick="toggleKey()">Show key</button>
 <button class="alt" onclick="newKey()">Make a new key</button></div>
</div>
<div class="card"><h2>Firmware</h2>
 <p>Version <b id="ver"></b></p>
 <input id="fw" type="file" accept=".bin"><button style="margin-top:10px" onclick="upload()">Update firmware</button>
 <div id="fwMsg" class="soft"></div>
</div>
<div class="card"><h2>Bean counts</h2>
 <p>Clear today, lifetime and local history. Keep Wi-Fi, key and settings.</p>
 <button class="warn" onclick="resetCounts()">Reset bean counts</button>
</div>
<div class="card"><h2>Wi-Fi</h2>
 <p id="wifiNow" class="soft"></p>
 <button class="warn" onclick="forgetWifi()">Forget Wi-Fi</button>
 <small>Jellybee restarts as the open "Jellybee-Setup" network so you can pick a new one.</small>
</div>
<div class="card"><h2>Factory reset</h2>
 <p>Erase Wi-Fi, key, webhook, counts, history and preferences. Keep firmware.</p>
 <button class="warn" onclick="factoryReset()">Factory reset</button>
</div>
</section>
</div></main><script>
const $=id=>document.getElementById(id);
let busy=false,timer=0;
function key(){return activeKey}
async function call(path,opt={}){
  opt.headers=Object.assign({'Authorization':'Bearer '+key()},opt.headers||{});
  const r=await fetch(path,opt);
  let j={};try{j=await r.json()}catch(e){}
  if(r.status==401){askKey();throw new Error('key')}
  j._code=r.status;return j;
}
function post(path,body){return call(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)})}
let jamPending=false;
async function stopRecovery(){
 try{const r=await post('/api/stop',{});if(!r.ok)throw Error();$('jamResult').textContent='Stop requested.'}
 catch{$('jamResult').textContent='Stop unconfirmed. Disconnect power if needed.'}
}
async function dejamOnce(){
 const sel=$('moveLevel');
 if(jamPending||busy||!confirm(sel.selectedOptions[0].textContent+'? Keep clear. Beans may fall.'))return;
 jamPending=true;$('dejam').disabled=true;$('jamStop').disabled=false;
 try{
 const r=await post('/api/dejam',{level:+sel.value,confirm:'DEJAM'});
 if(!r.ok)alert(r.error||'Check history before retrying.');
 else $('jamResult').textContent='Queued…';
 }catch{alert('Response lost. Check history before retrying.')}
 jamPending=false;refresh();
}
async function jogMotor(){
 if(!confirm('Hopper empty and wheel clear? Turn 45°?'))return;
 $('jog').disabled=true;
 try{const j=await post('/api/jog',{});if(j.error)alert(j.error)}
 catch(e){alert('Response lost. Check the wheel before retrying.')}
 setTimeout(refresh,2500)
}
function toggleKey(show=$('keyToggle').textContent==='Show key'){
 $('keyCur').textContent=show?key():key().replace(/./g,'•');
 $('keyToggle').textContent=show?'Hide key':'Show key';
}
document.addEventListener('visibilitychange',()=>{if(document.hidden){toggleKey(false);if(!$("keyStage").hidden){$("keyShow").textContent="";$("keyStage").hidden=true;$("getKey").hidden=false}}});
function tab(t){toggleKey(false);$('debug').classList.toggle('hide',t!='debug');$('home').classList.toggle('hide',t!='home');$('set').classList.toggle('hide',t!='set');if(t=='set')loadSettings()}
let activeKey='';
function remember(k){activeKey=k;try{if(k)localStorage.jbKey=k;else localStorage.removeItem('jbKey')}catch{}}
function askKey(clear=true){
 clearTimeout(timer);if(clear)remember('');tab('home');
 $('controls').hidden=$('nav').hidden=true;
 $('keyCard').classList.remove('hide');$('keyShow').textContent='';
 $('keyStage').hidden=true;$('getKey').hidden=false;$('keyMessage').textContent='';
}
async function getKey(){
 $('getKey').disabled=true;
 try{
  const r=await fetch('/api/claim',{method:'POST',headers:{'X-Jellybee-Key':'get'}});
  const j=await r.json();if(!r.ok||!j.token)throw Error();
  $('keyShow').textContent=j.token;$('keyStage').hidden=false;$('getKey').hidden=true;
  $('keyMessage').textContent='';
 }catch{$('keyMessage').textContent='Open Jellybee in your browser and try again.'}
 finally{$('getKey').disabled=false}
}
async function authorize(k=$('keyShow').textContent){
 if(!k)return askKey();
 $('authorize').disabled=true;
 try{
  const r=await fetch('/api/status',{headers:{Authorization:'Bearer '+k}});
  if(r.status===401){askKey();$('keyMessage').textContent='Please get the current key again.';return}
  if(!r.ok||(await r.json()).name!=='Jellybee')throw Error();
  remember(k);$('keyShow').textContent='';$('keyCard').classList.add('hide');
  $('controls').hidden=$('nav').hidden=false;refresh();
 }catch{askKey(false);$('keyMessage').textContent='Cannot reach Jellybee. Reconnect and reload.'}
 finally{$('authorize').disabled=false}
}
function start(){let k='';try{k=localStorage.jbKey}catch{}authorize(k||'')}
function say(t,bad){const e=$('result');e.textContent=t;e.className=bad?'bad':''}
async function give(n){
  if(!(n>=1)){say('Pick how many beans.',1);return}
  say('Dispensing '+n+'...');
  try{
    const j=await post('/api/dispense',{count:n,reason:$('reason').value,source:'web page'});
    if(j.error){say(j.error,1)}else if(j._code==200){say(j.message,j.status!='ok'&&j.status!='miss')}
    refresh();
  }catch(e){if(e.message!='key')say('Could not reach Jellybee.',1)}
}
function ago(e){
  if(e.time){const d=new Date(e.time);return d.toLocaleTimeString([],{hour:'numeric',minute:'2-digit'})+(d.toDateString()==new Date().toDateString()?'':' '+d.toLocaleDateString())}
  return '';
}
function esc(s){const d=document.createElement('span');d.textContent=s==null?'':s;return d.innerHTML}
async function refresh(){
  clearTimeout(timer);
  try{
    const s=await call('/api/status');
    const diag=s.last?.recovery_attempts==null?[]:[
      'Recovery attempts: '+s.last.recovery_attempts,
      'Triggered by missing drops: '+s.last.no_drop_recoveries,
      'Load samples: '+s.last.load_samples,
      'Lowest 15-sample average: '+(s.last.min_load_mean??'no full window')+' (jam below 64)'];
    $('readings').textContent=[...diag,s.power.sensed?s.power.volts+' V':'Supply voltage unmonitored', 'Beam '+s.beam,'Driver '+s.driver,...(s.bench?[s.jog]:[]),s.busy?'Busy':'Idle','Network '+s.wifi.mode,'Uptime '+s.uptime_s+' s',s.free_heap+' bytes free RAM'].join('\n');
    $('bench').classList.toggle('hide',!s.bench);
    $('dejam').disabled=jamPending||s.busy||s.power.ok===false||s.beam!=='clear';
    $('jamStop').disabled=!jamPending&&!s.busy;
    if(s.last?.source==='Debug')$('jamResult').textContent=s.last.message;
    else if(s.beam==='blocked')$('jamResult').textContent='Beam blocked. Unplug before clearing.';
    else if(!jamPending)$('jamResult').textContent='';
    $('jog').disabled=s.busy||s.power.ok===false;
    $('sToday').textContent=s.today;$('sLeft').textContent=s.left_today;$('sTotal').textContent=s.total;
    $('sVolt').textContent=s.power.sensed?s.power.volts.toFixed(1)+' V':'N/A';$('sVolt').className=s.power.ok===false?'bad':'';
    $('sLine').textContent=(s.power.ok!==false?'':'Needs a USB-C charger that gives 9 V. ')+
      (s.wifi.connected?'Wi-Fi '+s.wifi.ssid+' ('+s.wifi.rssi+' dBm). ':'')+'Firmware '+s.version+'.';
    busy=s.busy;$('stopBtn').classList.toggle('hide',!busy);
    if(s.last&&s.last.status!='running'&&$('result').textContent.startsWith('Dispensing'))say(s.last.message,s.last.status!='ok'&&s.last.status!='miss');
    $('ver').textContent=s.version;$('whLast').textContent='Last webhook: '+s.webhook;
    $('wifiNow').textContent=s.wifi.connected?'Connected to '+s.wifi.ssid+' as '+s.wifi.ip:'Not connected';
    const h=await call('/api/history?limit=15');
    $('hist').innerHTML=h.history.map(e=>'<li><span class="n">'+e.beans+'</span><span>'+esc(e.message)+
      ' <small>'+esc(e.source)+(e.reason?' &middot; '+esc(e.reason):'')+' '+ago(e)+'</small></span></li>').join('')||'<li class="soft">Nothing yet.</li>';
  }catch(e){}
  if(key())timer=setTimeout(refresh,busy?1500:10000);
}
async function loadSettings(){
  try{
    const s=await call('/api/settings');
    $('cap').value=s.daily_cap;$('per').value=s.per_call_max;$('per').max=s.per_call_hard_limit;
    $('vol').value=s.volume;$('volN').textContent=s.volume;$('mute').checked=s.muted;
    const hex=n=>'#'+n.toString(16).padStart(6,'0');
    $('infinityColor').value=hex(s.infinity_color);
    $('glowColor').value=hex(s.glow_color);
    $('bri').value=s.brightness;$('briN').textContent=s.brightness;$('ledon').checked=s.leds_on;
    $('whu').value=s.webhook_url;$('whtState').textContent=s.webhook_token_set?'(set, hidden)':'(none)';$('whv').value=s.webhook_value;
    const tz=$('tz');if(![...tz.options].some(o=>o.value==s.tz)){const o=document.createElement('option');o.value=o.textContent=s.tz;tz.add(o)}
    tz.value=s.tz;toggleKey(false);
  }catch(e){}
}
async function save(o){
  try{const j=await post('/api/settings',o);if(j.error)alert(j.error);else loadSettings()}catch(e){}
}
async function newKey(){
  if(!confirm('Make a new key? Every app, script and AI using the old one will stop working until you give it the new one.'))return;
  const j=await post('/api/token',{});if(j.token){remember(j.token);loadSettings()}
}
async function factoryReset(){
 if(prompt('Erase all Jellybee data and restart in setup mode? Type RESET to confirm. This cannot be undone.')!=='RESET')return;
 try{
  const j=await post('/api/factory/reset',{confirm:'RESET'});
  if(!j.ok){alert(j.error||'Reset not confirmed.');return}
  clearTimeout(timer);remember('');document.querySelector('main').textContent=j.message;
 }catch{alert('Connection lost. If Jellybee-Setup appears, the reset succeeded.')}
}
async function resetCounts(){
 if(!confirm('Reset today and lifetime to zero and erase local history? This cannot be undone.'))return;
 try{
  const j=await post('/api/counts/reset',{confirm:'reset counts'});
  if(j.error){alert(j.error);return}
  $('result').textContent='';await refresh();alert(j.message);
 }catch(e){alert('Check Home to verify the counts.')}
}
async function forgetWifi(){
  if(!confirm('Forget the Wi-Fi network? Jellybee will restart as "Jellybee-Setup".'))return;
  const j=await post('/api/wifi/reset',{});alert(j.message||j.error);
}
function upload(){
  const f=$('fw').files[0];if(!f){$('fwMsg').textContent='Choose a .bin file first.';return}
  const fd=new FormData();fd.append('firmware',f,f.name);
  const x=new XMLHttpRequest();x.open('POST','/update');x.setRequestHeader('Authorization','Bearer '+key());
  x.upload.onprogress=e=>{$('fwMsg').textContent='Uploading '+Math.round(e.loaded*100/e.total)+'%'};
  x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}$('fwMsg').textContent=j.message||j.error||x.status;
    if(x.status==200)setTimeout(()=>location.reload(),15000)};
  x.onerror=()=>{$('fwMsg').textContent='Upload failed.'};
  x.send(fd);
}
start();
</script></body></html>)HTML";
