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

#include "qm_core.h"
#include "qm_storage.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
static unsigned raised;
static bool alert(const qm_alert_t *,void *) { raised++; return true; }
static qm_core_t core;
static void observe(qm_observation_t &o,uint32_t when) { o.received_ms=when; assert(qm_core_observe(&core,&o)); }
int main() {
  qm_config_t config; qm_config_defaults(&config);
  assert(config.categories&(1UL<<QM_KARR_CATEGORY)); assert(config.repeat_after_s==900);
  qm_core_init(&core,&config); core.alert=alert; qm_core_start(&core,1);
  qm_observation_t karr={}; karr.source=QM_BLE; karr.rssi=-60; karr.mac[0]=2;
  const uint8_t ad[]={12,9,'Q','T',' ','A','B','1','2','3','4','5','6'};
  memcpy(karr.adv,ad,sizeof(ad)); karr.adv_length=sizeof(ad);
  observe(karr,100); assert(raised==0); observe(karr,200); assert(raised==0);
  observe(karr,501); assert(raised==1); observe(karr,700); assert(raised==1);
  observe(karr,900701); assert(raised==1); observe(karr,901102); assert(raised==2);
  assert(qm_core_ignore_alert(&core,core.view.alerts[0].id));
  observe(karr,1801200); observe(karr,1801700); assert(raised==2);
  qm_core_quiet(&core,UINT32_MAX-100); assert(core.view.quiet);
  qm_core_tick(&core,100); assert(core.view.quiet); qm_core_tick(&core,599900); assert(!core.view.quiet);
  qm_core_init(&core,&config); core.alert=alert; qm_core_start(&core,1); raised=0;
  for (unsigned i=0;i<16;i++) { karr.mac[5]=(uint8_t)i; observe(karr,1000+i*1000); observe(karr,1500+i*1000); }
  assert(raised==15 && core.view.alert_suppressed==1);
  karr.mac[5]=20; observe(karr,30000); observe(karr,30500); assert(raised==15);
  observe(karr,400000); observe(karr,400500); assert(raised==16);
  qm_core_init(&core,&config); core.alert=alert; qm_core_start(&core,1); raised=0;
  karr.rssi=-110; observe(karr,100);
  karr.rssi=-60; observe(karr,600); assert(raised==0);
  observe(karr,1001); assert(raised==1);
  // Continuous observations without a signature do not establish absence.
  karr.adv_length=0;
  for (uint32_t t=2000;t<1000000;t+=10000) observe(karr,t);
  karr.adv_length=sizeof(ad); observe(karr,1000000); observe(karr,1000500); assert(raised==1);
  karr.received_ms=900000; assert(!qm_core_observe(&core,&karr)); assert(core.view.invalid==1);
  qm_wire_t wire={}; qm_wire_seal(&wire); wire.version=1;
  wire.crc=qm_crc32(&wire,sizeof(wire)-sizeof(wire.crc)); assert(!qm_wire_valid(&wire));
  qm_radio_event_t event={}; event.kind=1; event.received_ms=1000;
  event.lora.length=13; event.lora.bytes[0]=0x40; event.lora.bytes[1]=0x12;
  assert(qm_lora_decode(&event.lora,1));
  config.categories=1UL<<18; qm_core_init(&core,&config); core.alert=alert; raised=0; qm_core_start(&core,1);
  qm_core_radio_alert(&core,&event); qm_core_radio_alert(&core,&event); assert(raised==1);
  event.received_ms=1000001; qm_core_radio_alert(&core,&event); assert(raised==1);
  qm_lora_packet_t packet={}; packet.length=13; packet.bytes[0]=0x40;
  packet.bytes[1]=0x12; packet.bytes[2]=0x34; packet.bytes[3]=0x56; packet.bytes[4]=0x26;
  assert(qm_lora_decode(&packet,1)); assert(packet.source==0x26563412 && packet.header_valid);
  packet.bytes[5]=15; assert(!qm_lora_decode(&packet,1)); packet.bytes[5]=0;
  for (unsigned n=0;n<12;n++) { packet.length=n; assert(!qm_lora_decode(&packet,1)); }
  packet.length=23; packet.bytes[0]=0; assert(qm_lora_decode(&packet,1));
  packet.bytes[0]=1; assert(!qm_lora_decode(&packet,1));
  packet.length=17; packet.bytes[0]=0xff; packet.bytes[4]=1;
  assert(qm_lora_decode(&packet,3)); packet.length=16; assert(!qm_lora_decode(&packet,3));
  qm_sdr_decoder_t decoder; qm_sdr_view_t view; qm_sdr_reset(&decoder,&view);
  view.sample_rate=1024000;
  uint8_t iq[8192];
  for (unsigned i=0;i<4096;i++) { double phase=6.283185307179586*i*23/256;
    iq[2*i]=(uint8_t)(127.5+65*cos(phase)); iq[2*i+1]=(uint8_t)(127.5+65*sin(phase)); }
  qm_sdr_iq(&decoder,&view,iq,7); qm_sdr_iq(&decoder,&view,iq+7,sizeof(iq)-7);
  assert(view.blocks==1 && view.peak_offset_hz==92000); assert(view.peak_dbfs>-7 && view.peak_dbfs<-5);
  const uint8_t frame[]={0x8d,0x40,0x62,0x1d,0x58,0xc3,0x82,0xd6,0x90,0xc8,0xac,0x28,0x63,0xa7};
  assert(qm_adsb_crc(frame,14)==0); assert(qm_adsb_frame(&view,frame,123));
  assert(view.aircraft[0].icao==0x40621d && view.aircraft[0].altitude_ft==38000);
  for (unsigned i=0;i<112;i++) { uint8_t bad[14]; memcpy(bad,frame,14); bad[i/8]^=1U<<(i%8); assert(!qm_adsb_frame(&view,bad,123)); }
  qm_sdr_reset(&decoder,&view); view.sample_rate=2000000; view.mode=1;
  memset(iq,127,sizeof(iq)); const unsigned pulses[]={0,2,7,9};
  for (unsigned i=0;i<4;i++) iq[2*(32+pulses[i])]=250;
  for (unsigned i=0;i<112;i++) iq[2*(32+16+2*i+((frame[i/8]>>(7-i%8))&1 ? 0 : 1))]=250;
  for (unsigned i=0;i<sizeof(iq);i+=7) qm_sdr_iq(&decoder,&view,iq+i,sizeof(iq)-i<7 ? sizeof(iq)-i : 7);
  assert(view.messages==1 && view.aircraft_count==1 && view.aircraft[0].icao==0x40621d);
  puts("PASS: current alert gates/rearm/quiet/bursts, LoRa length/header bounds, FFT frequency/level, ADS-B CRC + IQ chunk boundaries");
}
