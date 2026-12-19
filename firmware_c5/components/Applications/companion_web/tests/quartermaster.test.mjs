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
 await assert.rejects(client.status(17));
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
