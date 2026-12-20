// Copyright (c) 2025 HIGH CODE LLC
//
// TentacleOS is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// TentacleOS is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with TentacleOS. If not, see <https://www.gnu.org/licenses/>.

import {icon} from './icons.mjs';
const CONTROL=0x8b, STATUS=0x8c, POLL_MS=750;
const UPLOAD_SITES=['WiGLE','WDGWars','Wardrift'];
const UPLOAD_STATES=['Ready','Preparing','Connecting','Uploading','Awaiting receipt','Accepted','Already received','Failed','Cancelled'];
const UPLOAD_ERRORS=['','Connect Wi-Fi first','Set the device clock','Secure connection failed','API key not accepted','Rate limited; retry later','File exceeds service limit','Service rejected file','Unrecognized service reply','Connection timed out','SD read or receipt save failed','Set API keys in Settings','Upload service busy','Receipt unknown; check service'];
const HOME_ICONS=['wifi','radio','folder','lora','gpio','settings','subghz','bluetooth'];
export const quartermasterSections=Object.freeze(['Wardrive','Recon','Logs','Radio','Hardware','Settings','Stats','Node']);
export const quartermasterKeyLabels=Object.freeze(['WiGLE API Name','WiGLE API Token','WDGWars API Key','Wardrift API Key']);
export const quartermasterControls=Object.freeze({start:0,stop:1,pause:2,quiet:3,baud:4});
export function parseQuartermaster(bytes,page=0){
 if(!(bytes instanceof Uint8Array)||!bytes.length||bytes.length>1024)throw Error('Invalid Quartermaster reply.');
 let value;try{value=JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(bytes));}catch{throw Error('Invalid Quartermaster JSON.');}
 if(!value||Array.isArray(value)||typeof value!=='object')throw Error('Invalid Quartermaster snapshot.');
 if(page===18){
  if(value.version!==1||![0,1].includes(value.busy)||![0,1].includes(value.listing)||![0,1].includes(value.more)||![0,1].includes(value.owner)||
     !Array.isArray(value.logs)||value.logs.length>4||!Number.isInteger(value.site)||value.site<0||value.site>2||
     !Number.isInteger(value.state)||value.state<0||value.state>=UPLOAD_STATES.length||!Number.isInteger(value.error)||value.error<0||value.error>=UPLOAD_ERRORS.length||
     !Number.isInteger(value.list_error)||value.list_error<0||value.list_error>=UPLOAD_ERRORS.length||typeof value.receipt!=='string'||value.receipt.length>63||!/^[a-z0-9_-]*$/i.test(value.receipt))throw Error('Invalid upload status.');
  for(const key of ['cursor','file_id','total','sent','http'])if(!Number.isSafeInteger(value[key])||value[key]<0||value[key]>0xffffffff)throw Error('Invalid upload counter.');
  if(value.total>41943040||value.sent>value.total||(value.http!==0&&value.http<100)||value.http>599)throw Error('Invalid upload progress.');
  for(const row of value.logs)for(const key of ['id','bytes','modified'])if(!row||!Number.isSafeInteger(row[key])||row[key]<0||row[key]>0xffffffff)throw Error('Invalid saved log.');
  return value;
 }
 if(page===17){
  if(value.version!==1||!Number.isInteger(value.present)||value.present<0||value.present>15||
     ![0,1].includes(value.available)||!Number.isInteger(value.sites)||value.sites<0||value.sites>3||typeof value.upload_supported!=='boolean'||
     Object.keys(value).some(key=>!['version','present','available','sites','upload_supported'].includes(key)))throw Error('Invalid upload-key status.');
  return value;
 }
 if(page===0){
  if(value.version!==1)throw Error('Quartermaster needs compatible firmware.');
  for(const key of ['active','running','finishing','paused','quiet','gps','gps_online','storage','wifi','ble','saturated','owner'])
   if(value[key]!==0&&value[key]!==1)throw Error('Invalid Quartermaster state.');
  for(const key of ['wifi_unique','ble_unique','rows','observations','unlocated','alerts','storage_errors','dropped','invalid','elapsed_s','baud','recent_count','alert_pages','quiet_s','gps_errors','alert_suppressed'])
   if(!Number.isSafeInteger(value[key])||value[key]<0||value[key]>0xffffffff)throw Error('Invalid Quartermaster counter.');
  if(value.alert_pages>8||value.recent_count>8||typeof value.message!=='string'||value.message.length>96)throw Error('Invalid Quartermaster summary.');
 }else if(Object.keys(value).length){
  if(typeof value.name!=='string'||value.name.length>34||typeof value.address!=='string'||!/^([0-9a-f]{2}:){5}[0-9a-f]{2}$/i.test(value.address)||
     ![1,2,3].includes(value.source)||!Number.isInteger(value.rssi)||value.rssi< -128||value.rssi>127)throw Error('Invalid Quartermaster observation.');
  if(page<=8 && (!Number.isSafeInteger(value.id)||value.id<1||typeof value.category!=='string'||typeof value.reason!=='string'||value.reason.length>96||![0,1,2].includes(value.confidence)||![0,1].includes(value.located)))throw Error('Invalid Quartermaster alert.');
 }
 if(value.gps){
  for(const key of ['satellites','hdop','speed_kmh','gps_age_ms'])if(!Number.isFinite(value[key])||value[key]<0)throw Error('Invalid GPS quality.');
 }
 if(value.gps||value.located){
  if(!Number.isFinite(value.latitude)||Math.abs(value.latitude)>90||!Number.isFinite(value.longitude)||Math.abs(value.longitude)>180)throw Error('Invalid Quartermaster position.');
 }
 return value;
}
export function createQuartermasterClient(link){
 return {
  async status(page=0){if(!Number.isInteger(page)||page<0||page>18)throw Error('Invalid snapshot page.');return parseQuartermaster(await link.command(0,STATUS,new Uint8Array([page])),page);},
  async upload(action,id=0,site=0){
   if(!['list','start','cancel'].includes(action)||!Number.isInteger(id)||id<0||id>0xffffffff||!Number.isInteger(site)||site<0||site>2)throw Error('Invalid upload action.');
   const payload=new Uint8Array(action==='list'?5:action==='start'?6:1);payload[0]=action==='list'?6:action==='start'?7:8;
   if(action==='start')payload[1]=site;if(action!=='cancel')new DataView(payload.buffer).setUint32(action==='list'?1:2,id,true);
   return parseQuartermaster(await link.command(0,CONTROL,payload),18);
  },
  async setKey(field,value){
   if(!Number.isInteger(field)||field<0||field>3||typeof value!=='string'||value.length>256||
      /[^\x21-\x7e]/.test(value)||(field===0&&value.includes(':')))throw Error('Use a valid key with up to 256 visible characters.');
   const payload=new Uint8Array(2+value.length);payload[0]=5;payload[1]=field;
   for(let i=0;i<value.length;i++)payload[i+2]=value.charCodeAt(i);
   try{return parseQuartermaster(await link.command(0,CONTROL,payload),17);}finally{payload.fill(0);}
  },
  async control(action){if(!Object.hasOwn(quartermasterControls,action))throw Error('Invalid Quartermaster action.');return parseQuartermaster(await link.command(0,CONTROL,new Uint8Array([quartermasterControls[action]])));}
 };
}
export async function showQuartermaster(link,{wait=ms=>new Promise(resolve=>setTimeout(resolve,ms))}={}){
 const client=createQuartermasterClient(link),dialog=document.createElement('dialog');dialog.className='editor-dialog quartermaster-dialog';
 dialog.innerHTML=`<div class="panel-head"><div><h2>Quartermaster</h2><p data-drive>Ready</p><p data-live-alert aria-live="polite"></p><p data-status role="status"></p></div></div>
 <div data-home class="quartermaster-home">${quartermasterSections.map((name,index)=>'<button data-nav="'+name+'">'+icon(HOME_ICONS[index])+'<span>'+name+'</span></button>').join('')}</div>
 <section data-pane="Wardrive" hidden><h3>Wardrive</h3><dl class="details"><div><dt>Wi-Fi / BLE</dt><dd data-counts>—</dd></div><div><dt>Saved / unlocated</dt><dd data-rows>—</dd></div></dl><div class="toolbar"><button data-action="start">Start drive</button><button data-action="stop">Save & stop</button><button data-action="pause">Pause</button></div></section>
 <section data-pane="Recon" hidden><h3>Recon · Drive Alerts</h3><h4>Recent devices</h4><div data-recent></div><h4 data-alert-title>No alerts</h4><p data-alert-name></p><p data-alert-reason></p><p data-alert-detail class="muted"></p><div class="toolbar"><button data-prev>Previous alert</button><button data-next>Next alert</button></div><p class="notice">Received names and identities are evidence, not authenticated identification.</p></section>
 <section data-pane="Logs" hidden><h3>Saved drives</h3><p>Only completed logs with located observations are shown. The current drive keeps recording.</p><div data-logs></div><div class="toolbar"><button data-logs-first>Refresh / first</button><button data-logs-next>Next logs</button></div><label>Upload destination<select data-upload-site><option value="0">WiGLE</option><option value="1">WDGWars</option><option value="2">Wardrift</option></select></label><p data-upload-selection>Select a saved log.</p><div class="toolbar"><button data-upload-start disabled>Upload selected log</button><button data-upload-cancel disabled>Cancel upload</button></div><progress data-upload-progress max="100" value="0" aria-label="Upload progress"></progress><p data-upload-status role="status"></p><p data-upload-error role="alert"></p><p class="notice">Connect Highboy to Wi-Fi before opening Quartermaster. Acceptance confirms receipt; processing and map updates can happen later. Original logs remain on the SD card.</p></section>
 <section data-pane="Radio" hidden><h3>Radio</h3><p>Quartermaster LoRa/RTL-SDR integration is not available yet. Save the drive before using the separate stock radio apps.</p></section>
 <section data-pane="Hardware" hidden><h3>Hardware</h3><dl class="details"><div><dt>GPS</dt><dd data-gps>—</dd></div><div><dt>GPS quality</dt><dd data-gps-quality>—</dd></div><div><dt>Receivers</dt><dd data-radios>—</dd></div></dl><p>Wi-Fi WebUI can hold the Wi-Fi radio; BLE Companion can hold Bluetooth. USB Companion allows both receivers.</p></section>
 <section data-pane="Settings" hidden><h3>Settings</h3><dl class="details"><div><dt>Quiet</dt><dd data-quiet>Off</dd></div><div><dt>GPS baud</dt><dd data-baud>—</dd></div></dl><div class="toolbar"><button data-action="quiet">Quiet</button><button data-action="baud">Next GPS baud</button></div><h4>Keys</h4><p data-key-status>Reading key status…</p><label>Service credential<select data-key-field>${quartermasterKeyLabels.map((name,index)=>'<option value="'+index+'">'+name+'</option>').join('')}</select></label><label>New value<input type="password" data-key-value maxlength="256" autocomplete="off" spellcheck="false" placeholder="Saved values are never returned"></label><div class="toolbar"><button data-key-save>Save key</button><button data-key-remove>Remove key</button></div><p data-key-result role="status"></p><p class="notice">Prefer entering keys on the device or over USB. Host Link authenticates commands but does not encrypt Web/BLE payloads. Keys are stored on the device and are not tested online. Upload a completed drive from Logs.</p></section>
 <section data-pane="Stats" hidden><h3>Current / last drive</h3><dl class="details"><div><dt>Suppressed alerts</dt><dd data-suppressed>0</dd></div><div><dt>Dropped / storage errors</dt><dd data-errors>—</dd></div></dl><p>Historical totals are not available in this port.</p></section>
 <section data-pane="Node" hidden><h3>Node</h3><p>External-node pairing and management are not available in this port.</p></section>
 <div class="toolbar"><button data-home-back hidden>Home · keep recording</button><button data-close>Close Quartermaster</button></div>`;
 const $=selector=>dialog.querySelector(selector);
 let keyBusy=false,removeArmed=false;
 let uploadView=null,selectedLog=null,uploadArmed=false,uploadCancelSent=false,logsSignature='',logsRequested=false;
 let closed=false,closing=false,busy=false,active=false,owner=0,selectedId=0,alerts=[],recent=[],resolveDone;
 const done=new Promise(resolve=>resolveDone=resolve);
 const message=(text,error=false)=>{$('[data-status]').textContent=text;$('[data-status]').classList.toggle('error',error);};
 const section=name=>{
  for(const item of quartermasterSections)$('[data-pane="'+item+'"]').hidden=item!==name;
  $('[data-home]').hidden=!!name;$('[data-home-back]').hidden=!name;
  if(name==='Logs')logsRequested=true;
  removeArmed=false;$('[data-key-remove]').textContent='Remove key';
  if(name!=='Settings')$('[data-key-value]').value='';
  uploadArmed=false;$('[data-upload-start]').textContent='Upload selected log';
 };
 for(const name of quartermasterSections)$('[data-nav="'+name+'"]').onclick=()=>section(name);
 $('[data-home-back]').onclick=()=>section(null);
 const keyStatus=status=>{
  $('[data-key-status]').textContent=quartermasterKeyLabels.map((name,index)=>name+': '+((status.present&(1<<index))?'saved':'not set')).join(' · ');
  $('[data-key-save]').disabled=$('[data-key-remove]').disabled=keyBusy||!status.available;
 };
 const updateKey=async clear=>{
  if(busy||keyBusy||closed)return;
  if(clear&&!removeArmed){removeArmed=true;$('[data-key-remove]').textContent='Confirm removal';return;}
  const field=Number($('[data-key-field]').value||0),value=clear?'':$('[data-key-value]').value;
  if(!clear&&!value){$('[data-key-result]').textContent='Enter a replacement value first.';return;}
  keyBusy=busy=true;removeArmed=false;$('[data-key-remove]').textContent='Remove key';
  $('[data-key-save]').disabled=$('[data-key-remove]').disabled=true;
  try{const status=await client.setKey(field,value);if(!closed){keyStatus(status);$('[data-key-result]').textContent=clear?'Key removed.':'Key saved; not tested online.';}}
  catch{if(!closed)$('[data-key-result]').textContent='Key was not saved. Check the connection and try again.';}
  finally{$('[data-key-value]').value='';keyBusy=busy=false;if(!closed)$('[data-key-save]').disabled=$('[data-key-remove]').disabled=false;}
 };
 $('[data-key-save]').onclick=()=>updateKey(false);$('[data-key-remove]').onclick=()=>updateKey(true);
 $('[data-key-field]').onchange=()=>{removeArmed=false;$('[data-key-remove]').textContent='Remove key';$('[data-key-value]').value='';};
 const renderUpload=view=>{
  uploadView=view;
  const signature=JSON.stringify(view.logs);
  if(signature!==logsSignature){logsSignature=signature;const list=$('[data-logs]');list.replaceChildren();
   for(const row of view.logs){const button=document.createElement('button');button.textContent='Session '+row.id.toString(16).padStart(8,'0')+' · '+Math.ceil(row.bytes/1024)+' KB';
    button.className='quartermaster-log';button.setAttribute('aria-pressed',String(selectedLog?.id===row.id));
    button.onclick=()=>{for(const item of list.children)item.setAttribute('aria-pressed','false');button.setAttribute('aria-pressed','true');selectedLog=row;uploadArmed=false;$('[data-upload-start]').textContent='Upload selected log';$('[data-upload-selection]').textContent='Selected: '+row.id.toString(16).padStart(8,'0');$('[data-upload-start]').disabled=!!uploadView?.busy;};list.append(button);}
  }
  $('[data-upload-start]').disabled=!!view.busy||!selectedLog;
  $('[data-upload-cancel]').disabled=!view.busy||!!view.listing||view.owner!==1;
  $('[data-logs-first]').disabled=!!view.busy;$('[data-logs-next]').disabled=!!view.busy||!view.more;
  $('[data-upload-progress]').value=view.total?Math.min(100,Math.floor(view.sent*100/view.total)):0;
  $('[data-upload-status]').textContent=view.listing?'Reading saved logs…':UPLOAD_SITES[view.site]+': '+UPLOAD_STATES[view.state]+' · '+view.sent+' / '+view.total+' bytes'+(view.http?' · HTTP '+view.http:'')+(view.receipt?' · '+view.receipt:'');
  $('[data-upload-error]').textContent=UPLOAD_ERRORS[view.list_error]||UPLOAD_ERRORS[view.error]||(!view.logs.length?'No completed, located logs on this page.':'');
 };
 const uploadRequest=async(action,id=0,site=0)=>{
  if(busy||closed)return;busy=true;
  try{const view=await client.upload(action,id,site);if(!closed)renderUpload(view);}catch{if(!closed)$('[data-upload-error]').textContent='Upload control unavailable. Check connection or ownership.';}finally{busy=false;}
 };
 $('[data-logs-first]').onclick=()=>uploadRequest('list');
 $('[data-logs-next]').onclick=()=>uploadRequest('list',uploadView?.logs.at(-1)?.id||0);
 $('[data-upload-site]').onchange=()=>{uploadArmed=false;$('[data-upload-start]').textContent='Upload selected log';};
 $('[data-upload-start]').onclick=()=>{
  if(!selectedLog||busy||uploadView?.busy)return;
  if(!uploadArmed){uploadArmed=true;$('[data-upload-start]').textContent='Confirm upload to '+UPLOAD_SITES[Number($('[data-upload-site]').value||0)];return;}
  uploadArmed=false;$('[data-upload-start]').textContent='Upload selected log';return uploadRequest('start',selectedLog.id,Number($('[data-upload-site]').value||0));
 };
 $('[data-upload-cancel]').onclick=()=>uploadRequest('cancel');
 const showAlert=()=>{
  $('[data-live-alert]').textContent=alerts[0]?'Latest alert: '+alerts[0].category:'';
  let index=alerts.findIndex(item=>item.id===selectedId);if(index<0)index=0;
  const alert=alerts[index];selectedId=alert?.id||0;
  $('[data-alert-title]').textContent=alert?alert.category+' · '+(index+1)+' / '+alerts.length:'No alerts';
  $('[data-alert-name]').textContent=alert?.name||'';$('[data-alert-reason]').textContent=alert?.reason||'';
  $('[data-alert-detail]').textContent=alert?alert.address+' · '+(alert.source===1?'Wi-Fi':'BLE')+' · '+alert.rssi+' dBm · '+(alert.located?'GPS saved':'No GPS fix at observation'):'';
  $('[data-prev]').disabled=$('[data-next]').disabled=alerts.length<2;
 };
 const showRecent=()=>{
  const list=$('[data-recent]');list.replaceChildren();
  for(const item of recent){const row=document.createElement('p');row.textContent=(item.name||'(unnamed)')+' · '+item.address+' · '+(item.source===1?'Wi-Fi ch '+item.channel:'BLE')+' · '+item.rssi+' dBm';list.append(row);}
 };
 const render=state=>{
  active=!!state.active;owner=state.owner;
  $('[data-drive]').textContent=(state.finishing?'Saving / preparing':state.running?(state.paused?'Paused':'Recording'):'Stopped')+' · '+state.elapsed_s+' s';
  $('[data-counts]').textContent=state.wifi_unique+' / '+state.ble_unique+(state.saturated?' · cache full':'');
  $('[data-rows]').textContent=state.rows+' / '+state.unlocated;
  $('[data-gps]').textContent=state.gps?state.latitude.toFixed(5)+', '+state.longitude.toFixed(5):state.gps_online?'Waiting for fix':'No GPS data';
  $('[data-radios]').textContent=(state.wifi?'Wi-Fi ready':'Wi-Fi unavailable')+' · '+(state.ble?'BLE ready':'BLE unavailable');
  $('[data-quiet]').textContent=state.quiet?state.quiet_s+' s remaining':'Off';$('[data-baud]').textContent=state.baud;
  $('[data-gps-quality]').textContent=(state.gps?state.satellites+' satellites · HDOP '+state.hdop.toFixed(1)+' · '+state.speed_kmh.toFixed(1)+' km/h · '+state.gps_age_ms+' ms':'No valid fix')+' · '+state.gps_errors+' NMEA errors';
  $('[data-suppressed]').textContent=state.alert_suppressed;
  $('[data-errors]').textContent=state.dropped+' / '+state.storage_errors;
  for(const action of ['start','stop','pause','quiet','baud']){
   const button=$('[data-action="'+action+'"]');
   button.disabled=busy||closing||(state.active&&state.owner!==1)||(action==='start'||action==='baud'?!!state.active:action==='stop'?!state.active:action==='pause'?!state.running||!!state.finishing:false);
  }
  $('[data-action="pause"]').textContent=state.paused?'Resume':'Pause';
  message(state.message,!!state.storage_errors);
 };
 const request=async action=>{
  if(busy||closed)return;busy=true;
  try{const state=await client.control(action);if(!closed)render(state);}catch(error){if(!closed)message(error.message+' · Check receiver ownership or use USB Companion.',true);}finally{busy=false;}
 };
 for(const action of Object.keys(quartermasterControls))$('[data-action="'+action+'"]').onclick=()=>request(action);
 const navigate=delta=>{if(!alerts.length)return;const index=Math.max(0,alerts.findIndex(item=>item.id===selectedId));selectedId=alerts[(index+delta+alerts.length)%alerts.length].id;showAlert();};
 $('[data-prev]').onclick=()=>navigate(-1);$('[data-next]').onclick=()=>navigate(1);
 const close=()=>{closing=true;if((!active||owner!==1)&&!(uploadView?.busy&&uploadView.owner===1)&&!busy){dialog.close();return;}message('Saving and releasing receivers before closing…');};
 $('[data-close]').onclick=close;dialog.addEventListener('cancel',event=>{event.preventDefault();close();});
 const disconnected=()=>{$('[data-key-value]').value='';dialog.close();};link.addEventListener?.('disconnected',disconnected);
 dialog.addEventListener('close',()=>{$('[data-key-value]').value='';closed=true;link.removeEventListener?.('disconnected',disconnected);dialog.remove();resolveDone();},{once:true});
 document.body.append(dialog);dialog.showModal();
 void(async()=>{
  while(!closed){
   if(!busy){busy=true;
    try{
     if(closing&&uploadView?.busy&&uploadView.owner===1&&!uploadCancelSent){await client.upload('cancel');uploadCancelSent=true;}
     const state=closing&&active&&owner===1?await client.control('stop'):await client.status();if(closed)break;
     const next=[];for(let page=1;page<=state.alert_pages;page++){const alert=await client.status(page);if(alert.id)next.push(alert);}
     const devices=[];for(let index=0;index<state.recent_count;index++){const item=await client.status(9+index);if(item.address)devices.push(item);}
     try{const keys=await client.status(17);if(closed)break;keyStatus(keys);}
     catch{if(!closed){$('[data-key-status]').textContent='Key storage unavailable; drive status remains live.';$('[data-key-save]').disabled=$('[data-key-remove]').disabled=true;}}
     try{const upload=await client.status(18);if(!closed){renderUpload(upload);if(logsRequested&&!upload.busy&&!closing){logsRequested=false;renderUpload(await client.upload('list'));}}}catch{if(!closed)$('[data-upload-error]').textContent='Upload status unavailable; recording status remains live.';}
     if(closed)break;alerts=next;recent=devices;busy=false;render(state);showAlert();showRecent();
     if(closing&&(!state.active||state.owner!==1)&&!(uploadView?.busy&&uploadView.owner===1)){
      if(state.owner===1&&state.storage_errors){closing=false;message('Save incomplete. Review the errors and session files before closing.',true);}
      else{dialog.close();break;}
     }
    }catch(error){if(!closed){message(error.message+' · Retry Save & stop if a drive was running.',true);closing=false;}}
    finally{busy=false;}
   }
   await wait(POLL_MS);
  }
 })();
 await done;
}
