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

const CONTROL=0x8b, STATUS=0x8c, POLL_MS=750;
export const quartermasterControls=Object.freeze({start:0,stop:1,pause:2,quiet:3,baud:4});
export function parseQuartermaster(bytes,page=0){
 if(!(bytes instanceof Uint8Array)||!bytes.length||bytes.length>1024)throw Error('Invalid Quartermaster reply.');
 let value;try{value=JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(bytes));}catch{throw Error('Invalid Quartermaster JSON.');}
 if(!value||Array.isArray(value)||typeof value!=='object')throw Error('Invalid Quartermaster snapshot.');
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
  async status(page=0){if(!Number.isInteger(page)||page<0||page>16)throw Error('Invalid snapshot page.');return parseQuartermaster(await link.command(0,STATUS,new Uint8Array([page])),page);},
  async control(action){if(!Object.hasOwn(quartermasterControls,action))throw Error('Invalid Quartermaster action.');return parseQuartermaster(await link.command(0,CONTROL,new Uint8Array([quartermasterControls[action]])));}
 };
}
export async function showQuartermaster(link,{wait=ms=>new Promise(resolve=>setTimeout(resolve,ms))}={}){
 const client=createQuartermasterClient(link),dialog=document.createElement('dialog');dialog.className='editor-dialog';
 dialog.innerHTML='<div class="panel-head"><div><h2>Quartermaster</h2><p>Wardriving · GPS · received-evidence alerts</p></div></div><dl class="details"><div><dt>Drive</dt><dd data-drive>Ready</dd></div><div><dt>Wi-Fi / BLE</dt><dd data-counts>—</dd></div><div><dt>Saved / unlocated</dt><dd data-rows>—</dd></div><div><dt>GPS</dt><dd data-gps>—</dd></div><div><dt>GPS quality</dt><dd data-gps-quality>—</dd></div><div><dt>Suppressed alerts</dt><dd data-suppressed>0</dd></div><div><dt>Receivers</dt><dd data-radios>—</dd></div><div><dt>Quiet</dt><dd data-quiet>Off</dd></div><div><dt>GPS baud</dt><dd data-baud>—</dd></div><div><dt>Dropped / errors</dt><dd data-errors>—</dd></div></dl><div class="toolbar"><button data-action="start">Start drive</button><button data-action="stop">Save & stop</button><button data-action="pause">Pause</button><button data-action="quiet">Quiet</button><button data-action="baud">Next GPS baud</button></div><h3>Recent devices</h3><div data-recent></div><h3 data-alert-title>No alerts</h3><p data-alert-name></p><p data-alert-reason></p><p data-alert-detail class="muted"></p><div class="toolbar"><button data-prev>Previous alert</button><button data-next>Next alert</button></div><p class="notice">Sessions are saved under /sdcard/quartermaster. Names and identities are received evidence, not authenticated identification. Wi-Fi WebUI can hold the Wi-Fi radio; BLE Companion can hold Bluetooth. Use USB Companion for both receivers.</p><p data-status role="status"></p><button data-close>Close</button>';
 const $=selector=>dialog.querySelector(selector);
 let closed=false,closing=false,busy=false,active=false,owner=0,selectedId=0,alerts=[],recent=[],resolveDone;
 const done=new Promise(resolve=>resolveDone=resolve);
 const message=(text,error=false)=>{$('[data-status]').textContent=text;$('[data-status]').classList.toggle('error',error);};
 const showAlert=()=>{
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
 const close=()=>{closing=true;if((!active||owner!==1)&&!busy){dialog.close();return;}message('Saving and releasing receivers before closing…');};
 $('[data-close]').onclick=close;dialog.addEventListener('cancel',event=>{event.preventDefault();close();});
 const disconnected=()=>dialog.close();link.addEventListener?.('disconnected',disconnected);
 dialog.addEventListener('close',()=>{closed=true;link.removeEventListener?.('disconnected',disconnected);dialog.remove();resolveDone();},{once:true});
 document.body.append(dialog);dialog.showModal();
 void(async()=>{
  while(!closed){
   if(!busy){busy=true;
    try{
     const state=closing&&active&&owner===1?await client.control('stop'):await client.status();if(closed)break;
     const next=[];for(let page=1;page<=state.alert_pages;page++){const alert=await client.status(page);if(alert.id)next.push(alert);}
     const devices=[];for(let index=0;index<state.recent_count;index++){const item=await client.status(9+index);if(item.address)devices.push(item);}
     if(closed)break;alerts=next;recent=devices;busy=false;render(state);showAlert();showRecent();
     if(closing&&(!state.active||state.owner!==1)){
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
