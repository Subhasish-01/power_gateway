#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include "controller.h"
PowerGateway ctl;bool enabled=false;ByteQueue commands={};uint32_t drops=0;

void lcdNibble(uint8_t n,bool data) {
 uint8_t b=(n<<4)|8|(data?1:0);
 Wire.beginTransmission(0x27);Wire.write(b|4);Wire.write(b);Wire.endTransmission();delayMicroseconds(50);
}
void lcdByte(uint8_t b,bool data=false) {lcdNibble(b>>4,data);lcdNibble(b&15,data);}
void lcdInit() {
 delay(50);lcdNibble(3,false);delay(5);lcdNibble(3,false);delayMicroseconds(150);
 lcdNibble(3,false);lcdNibble(2,false);lcdByte(0x28);lcdByte(0x0c);lcdByte(6);lcdByte(1);delay(2);
}
void lcdLine(uint8_t row,const char *s) {
 lcdByte(row?0xc0:0x80);for(uint8_t i=0;i<16;++i) {lcdByte(*s?*s++:' ',true);}
}
void statusSPI(uint8_t value) {
 digitalWrite(5,LOW);SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
 SPI.transfer(value);SPI.endTransaction();digitalWrite(5,HIGH);
}

void setup() {
 Serial.begin(115200);analogReadResolution(12);pinMode(25,OUTPUT);analogWrite(25,0);
 pinMode(5,OUTPUT);digitalWrite(5,HIGH);Wire.begin(21,22);SPI.begin(18,19,23,5);lcdInit();
 Serial.println("Power gateway: E=enable D=disable R=reset; pots voltage 0..36V, current 0..6A");
}
void loop() {
 // Bounded receive work prevents a continuous UART stream starving the safety sampler.
 for(uint8_t n=0;n<16&&Serial.available();++n) {uint8_t c=Serial.read();if(c!='\r'&&c!='\n'&&!queue_push(&commands,c)) ++drops;}
 static uint32_t last=0;uint32_t now=millis();
 if(uint32_t(now-last)<100) return;last=now;
 bool reset=false;uint8_t c;
 while(queue_pop(&commands,&c)) {if(c=='E') enabled=true;if(c=='D') enabled=false;if(c=='R') reset=true;}
 ctl.tick(now,analogRead(34)*36.0f/4095,analogRead(35)*6.0f/4095,enabled,reset);
 analogWrite(25,ctl.duty);statusSPI(ctl.state==PowerGateway::FAULT?4:ctl.state==PowerGateway::ON?2:1);
 char line[17];snprintf(line,sizeof(line),"V:%4.1f A:%3.1f",ctl.voltage,ctl.current);lcdLine(0,line);
 snprintf(line,sizeof(line),"S:%d PWM:%u",ctl.state,ctl.duty);lcdLine(1,line);
 // Binary TX frame: A5, state, duty, centivolt low/high, centiamp low/high, CRC8.
 uint16_t v=ctl.voltage*100,a=ctl.current*100;
 uint8_t frame[8]={0xa5,(uint8_t)ctl.state,ctl.duty,(uint8_t)v,(uint8_t)(v>>8),(uint8_t)a,(uint8_t)(a>>8),0};
 frame[7]=crc8(frame,7);
 // Hex text is readable in the simulator; bytes can be decoded by tools/decode.py.
 for(uint8_t i=0;i<8;++i) {if(frame[i]<16) Serial.print('0');Serial.print(frame[i],HEX);Serial.print(' ');}Serial.println();
 Serial.print("fault=");Serial.print(ctl.reason);Serial.print(" rx_drops=");Serial.println(drops);
}
