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

#include "qm_node.h"
#include <stdio.h>
#include <string.h>
#define QM_NODE_TEXT_BYTES 200U
#define QM_NODE_TEXT_FRAME 212U
#define QM_NODE_RETRY_MS 1500U
#define QM_NODE_MAX_ATTEMPTS 4U
/* Native JCMK channel indices are a wire contract, not the SDK channel table. */
static const uint8_t CHANNELS[QM_NODE_CHANNELS] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,
 36,40,44,48,52,56,60,64,100,112,116,120,124,128,132,136,140,144,149,153,157,161,165,169,173,177};
static const uint8_t BROADCAST[6]={255,255,255,255,255,255};
static uint64_t get(const uint8_t *p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;i++)v|=(uint64_t)p[i]<<(8*i);return v;}
static void put(uint8_t *p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(uint8_t)(v>>(8*i));}
static void note(qm_node_t *n,unsigned state,const char *message){n->view.state=state;snprintf(n->view.message,sizeof(n->view.message),"%s",message);}
const char *qm_node_state_name(unsigned state){
 static const char *const names[]={"Off","Searching","Choose core","Awaiting assignment","Scanning","Stopping","Error","Unavailable"};
 return state<sizeof(names)/sizeof(names[0])?names[state]:"Unknown";
}
bool qm_node_mac_valid(const uint8_t mac[6]){return mac && !(mac[0]&1) && (mac[0]|mac[1]|mac[2]|mac[3]|mac[4]|mac[5]);}
void qm_node_init(qm_node_t *n,unsigned kind,uint64_t session,uint32_t now){
 memset(n,0,sizeof(*n));n->session=session?session:1;n->now=now;n->next_hello=now;
 n->view.version=1;n->view.kind=kind;n->view.owner=2;
 if(kind!=QM_NODE_JCMK){note(n,QM_NODE_UNSUPPORTED,"Biscuit native C5 contract unavailable");return;}
 note(n,QM_NODE_SEARCHING,"Searching for JCMK cores");
}
bool qm_node_pair(qm_node_t *n,unsigned index,uint32_t now){
 if(n->paired||index>=n->view.count||now-n->candidate_ms[index]>15000U)return false;
 memcpy(n->view.core,n->view.candidates[index],6);n->paired=true;n->last_contact=now;
 n->next_hello=n->next_heartbeat=now;note(n,QM_NODE_WAITING,"Waiting for channel assignment");return true;
}
static void remove_pending(qm_node_t *n,unsigned index){
 if(index+1<n->view.pending)memmove(n->pending+index,n->pending+index+1,(n->view.pending-index-1)*sizeof(n->pending[0]));
 n->view.pending--;
}
void qm_node_receive(qm_node_t *n,const uint8_t source[6],int8_t rssi,const uint8_t *p,size_t size,uint32_t now){
 if(n->view.kind!=QM_NODE_JCMK||!qm_node_mac_valid(source)||!p||size<5||size>QM_NODE_FRAME_BYTES||memcmp(p,"ENOW",4))return;
 if(n->paired&&memcmp(n->view.core,source,6))return;
 if(p[4]==2){
   if(size!=QM_NODE_TEXT_FRAME||get(p+9,2)!=10||memcmp(p+11,"DELIVERY=2",10)){n->view.invalid++;return;}
   if(n->paired){n->last_contact=now;return;}
   unsigned i=0;while(i<n->view.count&&memcmp(n->view.candidates[i],source,6))i++;
   if(i==QM_NODE_CORES)return;
   if(i==n->view.count)n->view.count++;
   memcpy(n->view.candidates[i],source,6);n->view.rssi[i]=rssi;n->candidate_ms[i]=now;
   note(n,QM_NODE_CHOOSE,"Select the core to pair");return;
 }
 if(!n->paired)return;
 if(p[4]==5){
   if(size!=10||!p[7]||p[7]>24||p[6]>=p[7]||p[8]>p[9]||p[9]>=QM_NODE_CHANNELS){n->view.invalid++;return;}
   n->last_contact=now;n->first=p[8];n->last=p[9];
   if(!n->assigned||n->cursor<n->first||n->cursor>n->last)n->cursor=n->first;
   n->assigned=true;note(n,QM_NODE_SCANNING,"Passive scan / core supplies GPS");return;
 }
 if(p[4]==17){
   if(size!=22||p[5]!=2||p[7]||get(p+20,2)||get(p+8,8)!=n->session||p[6]<1||p[6]>9){n->view.invalid++;return;}
   uint32_t sequence=(uint32_t)get(p+16,4);
   for(unsigned i=0;i<n->view.pending;i++)if(n->pending[i].sequence==sequence){
     n->last_contact=now;
     if(p[6]==1)return; /* Transport receipt is not SD persistence. */
     if(p[6]==2||p[6]==3)n->view.persisted++;else n->view.rejected++;
     remove_pending(n,i);return;
   }
 }
}
static bool text_send(qm_node_t *n,unsigned type,const uint8_t *destination,qm_node_send_t send,void *ctx){
 uint8_t frame[QM_NODE_TEXT_FRAME]={0};memcpy(frame,"ENOW",4);frame[4]=type;put(frame+5,n->sequence,4);
 return send(destination,frame,sizeof(frame),ctx);
}
void qm_node_tick(qm_node_t *n,uint32_t now,qm_node_send_t send,void *ctx){
 n->now=now;if(!send||n->view.kind!=QM_NODE_JCMK)return;
 if(n->paired&&now-n->last_contact>QM_NODE_LEASE_MS){
   n->paired=n->assigned=false;n->view.dropped+=n->view.pending;n->view.pending=0;
   n->view.count=0;memset(n->view.core,0,6);note(n,QM_NODE_SEARCHING,"Core timed out / select to reconnect");n->next_hello=now;
 }
 if((int32_t)(now-n->next_hello)>=0){
   if(!text_send(n,1,n->paired?n->view.core:BROADCAST,send,ctx))n->view.radio_errors++;
   n->next_hello=now+(n->paired?10000U:1000U);
 }
 if(!n->paired)return;
 if((int32_t)(now-n->next_heartbeat)>=0){
   if(!text_send(n,3,n->view.core,send,ctx))n->view.radio_errors++;
   n->next_heartbeat=now+3000U;
 }
 if(!n->assigned)return;
 for(unsigned i=0;i<n->view.pending;i++){
   qm_node_packet_t *packet=&n->pending[i];if((int32_t)(now-packet->next_ms)<0)continue;
   if(packet->attempts>=QM_NODE_MAX_ATTEMPTS){n->view.dropped++;remove_pending(n,i);return;}
   if(send(n->view.core,packet->bytes,packet->length,ctx))n->view.sent++;else n->view.radio_errors++;
   packet->attempts++;packet->next_ms=now+QM_NODE_RETRY_MS;return;
 }
}
bool qm_node_observe(qm_node_t *n,const uint8_t bssid[6],const char *ssid,uint8_t channel,int8_t rssi,unsigned auth){
 if(!n->assigned||!qm_node_mac_valid(bssid)||!ssid)return false;
 bool allowed=false;for(unsigned i=n->first;i<=n->last;i++)if(CHANNELS[i]==channel)allowed=true;
 if(!allowed)return false;
 n->view.observed++;
 if(n->view.pending>=QM_NODE_PENDING){n->view.dropped++;return false;}
 /* Observation fields are CSV-like. Replace control bytes and commas in names. */
 char name[33];unsigned len=0;while(len<32&&ssid[len]){unsigned char c=(unsigned char)ssid[len];name[len]=(c<32||c==127||c==',')?' ':c;len++;}name[len]=0;
 static const char *const security[]={"[OPEN]","[WEP]","[WPA_PSK]","[WPA2_PSK]","[WPA_WPA2_PSK]","[WPA2_ENTERPRISE]","[WPA3_PSK]","[WPA2_WPA3_PSK]"};
 const char *sec=auth<sizeof(security)/sizeof(security[0])?security[auth]:"[UNDEFINED]";
 qm_node_packet_t *packet=&n->pending[n->view.pending];memset(packet,0,sizeof(*packet));
 int count=snprintf((char *)packet->bytes+22,QM_NODE_TEXT_BYTES,"%02X:%02X:%02X:%02X:%02X:%02X,%s,%s,%u,%d,W",bssid[0],bssid[1],bssid[2],bssid[3],bssid[4],bssid[5],name,sec,channel,rssi);
 if(count<=0||count>=(int)QM_NODE_TEXT_BYTES)return false;
 if(++n->sequence==0)++n->sequence;
 packet->sequence=n->sequence;packet->length=22+count;packet->next_ms=n->now;
 memcpy(packet->bytes,"ENOW",4);packet->bytes[4]=16;packet->bytes[5]=2;
 put(packet->bytes+8,n->session,8);put(packet->bytes+16,n->sequence,4);put(packet->bytes+20,count,2);
 n->view.pending++;return true;
}
uint8_t qm_node_next_channel(qm_node_t *n){
 if(!n->assigned||n->view.pending)return 0;
 uint8_t ch=CHANNELS[n->cursor];n->cursor=n->cursor==n->last?n->first:n->cursor+1;
 n->view.channel=ch;return ch;
}
