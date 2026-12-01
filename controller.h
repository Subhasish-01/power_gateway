#ifndef POWER_CONTROLLER_H
#define POWER_CONTROLLER_H
#include "support.h"
class PowerGateway {
public:
 enum State { OFF, RAMP, ON, FAULT };
 State state=OFF; uint8_t duty=0;const char *reason="none"; uint32_t samples=0;
 float voltage=0,current=0;
private:
 uint32_t rampAt_=0;
 void trip(const char *why) {state=FAULT;duty=0;reason=why;}
public:
 void tick(uint32_t now,float volts,float amps,bool enable,bool reset) {
  voltage=volts;current=amps;++samples;
  if(state==FAULT) {
   if(reset&&volts>=19&&volts<=29&&amps<3.5f) {state=OFF;reason="none";}
   return;
  }
  if(!enable) {state=OFF;duty=0;return;}
  if(volts<18) {trip("UNDERVOLT");return;}
  if(volts>30) {trip("OVERVOLT");return;}
  if(amps>4) {trip("OVERCURRENT");return;}
  if(state==OFF) {state=RAMP;duty=0;rampAt_=now;}
  if(state==RAMP) {
   uint32_t elapsed=uint32_t(now-rampAt_);
   if(elapsed>=2000) {duty=180;state=ON;}
   else duty=(uint8_t)(elapsed*180UL/2000UL);
  }
 }
};
#endif
