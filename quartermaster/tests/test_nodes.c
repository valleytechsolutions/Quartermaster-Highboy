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
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t sent[QM_NODE_FRAME_BYTES],destination[6];static size_t sent_length;static bool send_fail;
static bool send(const uint8_t *to,const uint8_t *p,size_t length,void *ctx){(void)ctx;memcpy(sent,p,length);memcpy(destination,to,6);sent_length=length;return !send_fail;}
static const uint8_t core[6]={2,0,0,0,0,1},other[6]={2,0,0,0,0,2};
static void reply(qm_node_t *n,uint32_t now){uint8_t p[212]={0};memcpy(p,"ENOW",4);p[4]=2;p[9]=10;memcpy(p+11,"DELIVERY=2",10);qm_node_receive(n,core,-45,p,sizeof(p),now);}
static void assignment(qm_node_t *n,uint32_t now){const uint8_t p[]={69,78,79,87,5,1,0,1,0,39};qm_node_receive(n,core,-45,p,sizeof(p),now);}
int main(void){
 qm_node_t n;qm_node_init(&n,QM_NODE_JCMK,0x0102030405060708ULL,100);
 qm_node_tick(&n,100,send,NULL);assert(sent_length==212&&!memcmp(sent,"ENOW",4)&&sent[4]==1&&destination[0]==255);
 uint8_t bad[222]={0};memcpy(bad,"ENOW",4);bad[4]=2;bad[9]=255;qm_node_receive(&n,core,-45,bad,212,200);assert(!n.view.count);
 reply(&n,200);assert(n.view.state==QM_NODE_CHOOSE&&n.view.count==1);
 assert(!qm_node_pair(&n,1,201));assert(!qm_node_pair(&n,0,15201));assert(qm_node_pair(&n,0,201));
 const uint8_t range[]={69,78,79,87,5,1,0,1,0,40};qm_node_receive(&n,core,-40,range,sizeof(range),210);assert(!n.assigned);
 qm_node_receive(&n,other,-40,range,sizeof(range),210);assert(!n.assigned);
 assignment(&n,220);assert(n.assigned&&n.view.state==QM_NODE_SCANNING&&qm_node_next_channel(&n)==1);
 assert(!qm_node_observe(&n,core,"outside",200,-45,0));
 assert(qm_node_observe(&n,other,"Test,SSID\n",36,-45,3));assert(n.view.pending==1);
 qm_node_tick(&n,230,send,NULL);assert(sent[4]==16&&sent[5]==2&&sent[6]==0&&sent[7]==0);
 const char *record="02:00:00:00:00:02,Test SSID ,[WPA2_PSK],36,-45,W";
 assert(sent_length==22+strlen(record)&&!memcmp(sent+22,record,strlen(record)));
 assert(sent[8]==8&&sent[15]==1&&sent[16]==1&&sent[20]==strlen(record));
 uint8_t ack[22];memcpy(ack,sent,22);ack[4]=17;ack[6]=1;ack[20]=ack[21]=0;
 qm_node_receive(&n,core,-45,ack,22,240);assert(n.view.pending==1&&!n.view.persisted);
 ack[6]=2;qm_node_receive(&n,other,-45,ack,22,250);assert(n.view.pending==1);
 ack[8]^=1;qm_node_receive(&n,core,-45,ack,22,250);assert(n.view.pending==1);ack[8]^=1;
 qm_node_receive(&n,core,-45,ack,22,250);assert(!n.view.pending&&n.view.persisted==1);
 qm_node_receive(&n,core,-45,ack,22,250);assert(n.view.persisted==1);
 for(unsigned i=0;i<QM_NODE_PENDING;i++)assert(qm_node_observe(&n,other,"bounded",1,-60,0));
 assert(!qm_node_observe(&n,other,"overflow",1,-60,0)&&n.view.dropped==1);
 send_fail=true;qm_node_tick(&n,2000,send,NULL);assert(n.view.radio_errors);
 qm_node_tick(&n,31000,send,NULL);assert(!n.assigned&&!n.paired&&!n.view.pending&&n.view.state==QM_NODE_SEARCHING);
 qm_node_init(&n,QM_NODE_BISCUIT,1,0);assert(n.view.state==QM_NODE_UNSUPPORTED&&!n.assigned);
 qm_node_init(&n,QM_NODE_JCMK,1,0xfffffff0U);send_fail=false;qm_node_tick(&n,0xfffffff0U,send,NULL);reply(&n,0xfffffff1U);assert(qm_node_pair(&n,0,0xfffffff2U));assignment(&n,0xfffffff3U);qm_node_tick(&n,10,send,NULL);assert(n.paired);
 puts("PASS: native JCMK discovery, explicit pairing, assigned ranges, receipt framing, persistence ACKs, bounds, foreign/stale replies, loss and timer wrap; Biscuit fails explicitly");
}
