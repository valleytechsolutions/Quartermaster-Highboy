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

import test from 'node:test';
import assert from 'node:assert/strict';
import {createQuartermasterClient,parseQuartermaster,showQuartermaster} from '../src/quartermaster.mjs';
const encode=value=>new TextEncoder().encode(JSON.stringify(value));
const state={version:1,active:0,running:0,finishing:0,paused:0,quiet:0,gps:0,gps_online:0,storage:1,wifi:1,ble:0,saturated:0,owner:1,wifi_unique:0,ble_unique:0,rows:0,observations:0,unlocated:0,alerts:0,storage_errors:0,dropped:0,invalid:0,elapsed_s:0,baud:9600,recent_count:0,alert_pages:0,quiet_s:0,gps_errors:0,alert_suppressed:0,message:'Ready'};
test('Quartermaster validates states, bounds, GPS and received strings',()=>{
 assert.deepEqual(parseQuartermaster(encode(state)),state);
 assert.throws(()=>parseQuartermaster(encode({...state,version:2})));
 assert.throws(()=>parseQuartermaster(encode({...state,alert_pages:9})));
 assert.throws(()=>parseQuartermaster(encode({...state,gps:1,latitude:95,longitude:0})));
 assert.throws(()=>parseQuartermaster(new Uint8Array([255])));
 const alert={name:'<img src=x> "quoted"',address:'02:00:00:00:00:01',source:2,rssi:-55,id:3,category:'Watchlist',reason:'Received name',confidence:2,located:0};
 assert.deepEqual(parseQuartermaster(encode(alert),1),alert);
});
test('Quartermaster routes controls and paging through the common transport',async()=>{
 const calls=[];const link={command:async(category,op,payload)=>{calls.push([category,op,...payload]);return encode(state);}};
 const client=createQuartermasterClient(link);
 for(const action of ['start','stop','pause','quiet','baud'])await client.control(action);
 await client.status();
 assert.deepEqual(calls,[[0,0x8b,0],[0,0x8b,1],[0,0x8b,2],[0,0x8b,3],[0,0x8b,4],[0,0x8c,0]]);
 await assert.rejects(client.control('invalid'));
 await assert.rejects(client.status(18));
});

class Element extends EventTarget {
 constructor(){super();this.nodes=new Map();this.classList={toggle(){}};this.textContent='';}
 querySelector(selector){if(!this.nodes.has(selector))this.nodes.set(selector,new Element());return this.nodes.get(selector);}
 close(){this.closed=true;this.dispatchEvent(new Event('close'));}
 showModal(){} remove(){} replaceChildren(){} append(){}
}
const turn=()=>new Promise(resolve=>setImmediate(resolve));
async function modal({owner=1,active=1,disconnect=false,saveFailure=false}={}){
 const previous=globalThis.document,dialog=new Element(),commands=[],waiters=[];
 globalThis.document={createElement:()=>dialog,body:{append(){}}};
 let current={...state,active,running:active,owner};
 const link=new EventTarget();link.command=async(_category,op,payload)=>{
  commands.push([op,payload[0]]);
  if(op===0x8b&&payload[0]===1)current={...current,active:0,running:0,storage_errors:saveFailure?1:0};
  if(op===0x8c&&payload[0]===17)return encode({version:1,present:0,available:1,sites:0,upload_supported:false});
  return encode(current);
 };
 try{
  const done=showQuartermaster(link,{wait:()=>new Promise(resolve=>waiters.push(resolve))});
  await turn();
  if(disconnect)link.dispatchEvent(new Event('disconnected'));
  else dialog.querySelector('[data-close]').onclick();
  for(const resolve of waiters.splice(0))resolve();
  if(saveFailure){await turn();assert.ok(!dialog.closed);assert.match(dialog.querySelector('[data-status]').textContent,/Save incomplete/);dialog.querySelector('[data-close]').onclick();}
  await done;
  return commands;
 }finally{globalThis.document=previous;for(const resolve of waiters)resolve();}
}
test('closing the Companion owner saves before dismissing',async()=>{
 const commands=await modal();assert.ok(commands.some(([op,action])=>op===0x8b&&action===1));
});
test('closing a native-owned drive only closes its read-only view',async()=>{
 const commands=await modal({owner:0});assert.ok(commands.every(([op])=>op!==0x8b));
});
test('disconnect dismisses the view without sending commands on a lost link',async()=>{
 const commands=await modal({disconnect:true});assert.ok(commands.every(([op])=>op!==0x8b));
});
test('a failed save remains visible until explicitly dismissed',async()=>{
 await modal({saveFailure:true});
});

test('keys are validated, sent through the shared route and never returned',async()=>{
 const status={version:1,present:3,available:1,sites:1,upload_supported:false};
 let last,payloadRef;
 const client=createQuartermasterClient({command:async(category,operation,payload)=>{
  last=[category,operation,...payload];payloadRef=payload;return encode(status);
 }});
 assert.deepEqual(await client.setKey(1,'fixture-token'),status);
 assert.deepEqual(last.slice(0,4),[0,0x8b,5,1]);assert.equal(new TextDecoder().decode(new Uint8Array(last.slice(4))),'fixture-token');
 assert.ok(payloadRef.every(byte=>byte===0));
 await client.setKey(1,'');assert.deepEqual(last,[0,0x8b,5,1]);
 for(const [field,value] of [[4,'key'],[0,'bad:name'],[1,'bad\nkey'],[2,'x'.repeat(257)]])await assert.rejects(client.setKey(field,value));
 assert.throws(()=>parseQuartermaster(encode({...status,token:'must-not-return'}),17));
 assert.throws(()=>parseQuartermaster(encode({...status,upload_supported:true}),17));
 const failed=createQuartermasterClient({command:async(_c,_o,payload)=>{payloadRef=payload;throw Error('offline');}});
 await assert.rejects(failed.setKey(2,'fixture-key'));assert.ok(payloadRef.every(byte=>byte===0));
});

test('home navigation leaves a running drive active; key cancellation clears the form',async()=>{
 const previous=globalThis.document,dialog=new Element(),commands=[],waiters=[];
 globalThis.document={createElement:()=>dialog,body:{append(){}}};
 const link=new EventTarget();link.command=async(_category,op,payload)=>{
  commands.push([op,...payload]);
  if(op===0x8c&&payload[0]===17)return encode({version:1,present:0,available:1,sites:0,upload_supported:false});
  return encode({...state,active:1,running:1,owner:0});
 };
 try{
  const done=showQuartermaster(link,{wait:()=>new Promise(resolve=>waiters.push(resolve))});await turn();
  for(const name of ['Wardrive','Recon','Logs','Radio','Hardware','Settings','Stats','Node']){
   dialog.querySelector('[data-nav="'+name+'"]').onclick();
   assert.equal(dialog.querySelector('[data-pane="'+name+'"]').hidden,false);
   dialog.querySelector('[data-home-back]').onclick();
  }
  dialog.querySelector('[data-key-value]').value='fixture-secret';dialog.querySelector('[data-home-back]').onclick();
  assert.equal(dialog.querySelector('[data-key-value]').value,'');
  assert.ok(commands.every(([op])=>op!==0x8b));dialog.querySelector('[data-close]').onclick();await done;
 }finally{globalThis.document=previous;for(const resolve of waiters)resolve();}
});

test('key form saves, confirms removal and clears failed drafts without stopping a drive',async()=>{
 const previous=globalThis.document,dialog=new Element(),commands=[],waiters=[];
 globalThis.document={createElement:()=>dialog,body:{append(){}}};
 let present=0,fail=false;
 const keyState=()=>({version:1,present,available:1,sites:present?1:0,upload_supported:false});
 const link=new EventTarget();link.command=async(_category,op,payload)=>{
  commands.push([op,...payload]);
  if(op===0x8b&&payload[0]===5){
   if(fail)throw Error('fixture-secret must not reach the UI');
   present=payload.length>2?4:0;return encode(keyState());
  }
  if(op===0x8c&&payload[0]===17)return encode(keyState());
  return encode({...state,active:1,running:1,owner:0});
 };
 try{
  const done=showQuartermaster(link,{wait:()=>new Promise(resolve=>waiters.push(resolve))});await turn();
  dialog.querySelector('[data-nav="Settings"]').onclick();
  dialog.querySelector('[data-key-field]').value='2';dialog.querySelector('[data-key-value]').value='fixture-secret';
  await dialog.querySelector('[data-key-save]').onclick();assert.equal(present,4);
  assert.equal(dialog.querySelector('[data-key-value]').value,'');assert.match(dialog.querySelector('[data-key-result]').textContent,/saved/);
  await dialog.querySelector('[data-key-remove]').onclick();assert.equal(present,4);
  await dialog.querySelector('[data-key-remove]').onclick();assert.equal(present,0);
  fail=true;dialog.querySelector('[data-key-value]').value='fixture-secret';
  await dialog.querySelector('[data-key-save]').onclick();assert.equal(dialog.querySelector('[data-key-value]').value,'');
  assert.doesNotMatch(dialog.querySelector('[data-key-result]').textContent,/fixture-secret/);
  assert.ok(commands.every(([op,action])=>op!==0x8b||action===5));
  link.dispatchEvent(new Event('disconnected'));await done;
 }finally{globalThis.document=previous;for(const resolve of waiters)resolve();}
});

test('unavailable key storage does not freeze live drive status',async()=>{
 const previous=globalThis.document,dialog=new Element(),waiters=[];
 globalThis.document={createElement:()=>dialog,body:{append(){}}};
 const link=new EventTarget();link.command=async(_category,op,payload)=>{
  if(op===0x8c&&payload[0]===17)throw Error('Key storage unavailable');
  return encode({...state,active:1,running:1,owner:0,wifi_unique:6});
 };
 try{
  const done=showQuartermaster(link,{wait:()=>new Promise(resolve=>waiters.push(resolve))});await turn();
  assert.equal(dialog.querySelector('[data-counts]').textContent,'6 / 0');
  assert.match(dialog.querySelector('[data-key-status]').textContent,/unavailable/);
  assert.equal(dialog.querySelector('[data-key-save]').disabled,true);
  dialog.querySelector('[data-close]').onclick();await done;
 }finally{globalThis.document=previous;for(const resolve of waiters)resolve();}
});
