#include <CRC8.h>
#include <bfr_provisions.h>
#include <HardwareSerial.h>

#include "config.h"
#include "functions.h"

MotorControls m1;
MotorControls m2;

//inbound datastream controls
DataStream host(FIREFLY_DEVICE_ADDRESS, IMPULSE_DEVICE_ADDRESS);
PacketData d;
uint8_t packet_code;

//initialize crc
CRC8 crc;



void setup() {


  Serial.begin(115200);
  Serial.setTimeout(50);

  //reset everything to default values
  impulse.timer = 0;
  impulse.last_timer = 0;
  impulse.last_packet = 0;
  impulse.last_heartbeat = 0;


  m1.brake_enabled = 0;
  m1.failsafe_brake = 0;
  m1.active = 0;
  m1.brake_timeout = 255;
  m1.payload = 0;
  m1.curve_exponent = 1;
  m1.maximum_speed = 255;
  m1.last_active = 0;

  m2.brake_enabled = 0;
  m2.failsafe_brake = 0;
  m2.active = 0;
  m2.brake_timeout = 255;
  m2.payload = 0;
  m2.curve_exponent = 1;
  m2.maximum_speed = 255;
  m2.last_active = 0;

  crc.restart();

  host.sendPacket(IMPULSE_OUTBOUND_READY);
}

void loop() {
  impulse.timer = millis();

  if (Serial.available()) {
    if (host.receiveAndAssign(&d, &packet_code)) {

      Serial.println("--");
      Serial.println("Command: " + String(d.command));
      Serial.println("Data 1: " + String(d.data1));
      Serial.println("Data 2: " + String(d.data2));
      Serial.println("CRC: " + String(d.crc));
      Serial.println("-");
      Serial.println("Sent by: " + String(host.ConnectionInfo.their_address));

      impulse.last_packet = impulse.timer;
      //if this was a really complicated or nested switch, i'd use a LUT, but this is just one long-ish thing
      switch (d.command) {
        case IMPULSE_COMMAND_SET_CURVE:
          m1.curve_exponent = d.data1;
          m2.curve_exponent = d.data2;
          break;

        case IMPULSE_COMMAND_SET_BRAKE:
          m1.brake_enabled = d.data1;
          m2.brake_enabled = d.data2;
          break;

        case IMPULSE_COMMAND_SET_FAIL_BRAKE:
          m1.failsafe_brake = d.data1;
          m2.failsafe_brake = d.data2;
          break;

        case IMPULSE_COMMAND_SET_BRAKE_TIMEOUT:
          m1.brake_timeout = d.data1;
          m2.brake_timeout = d.data2;
          break;

        case IMPULSE_COMMAND_SET_MAXIMUM_SPEEDS:
          m1.maximum_speed = d.data1;
          m1.maximum_speed = d.data2;
          break;

        case IMPULSE_COMMAND_CHANNEL_1_FORWARDS:
          m1.payload = d.data1;
          analogWrite(PIN_CHANNEL_1_A, calculatePWM(m1));
          Serial.println(calculatePWM(m1));
          digitalWrite(PIN_CHANNEL_1_B, 0);

          m1.active = true;
          m1.last_active = impulse.timer;
          break;

        case IMPULSE_COMMAND_CHANNEL_1_BACKWARDS:
          m1.payload = d.data1;
          digitalWrite(PIN_CHANNEL_1_A, 0);
          analogWrite(PIN_CHANNEL_1_B, calculatePWM(m1));

          m1.active = true;
          m1.last_active = impulse.timer;
          break;

        case IMPULSE_COMMAND_CHANNEL_2_FORWARDS:
          m2.payload = d.data1;
          analogWrite(PIN_CHANNEL_2_A, calculatePWM(m2));
          digitalWrite(PIN_CHANNEL_2_B, 0);

          m2.active = true;
          m2.last_active = impulse.timer;
          break;

        case IMPULSE_COMMAND_CHANNEL_2_BACKWARDS:
          m2.payload = d.data1;
          digitalWrite(PIN_CHANNEL_2_A, 0);
          analogWrite(PIN_CHANNEL_2_B, calculatePWM(m2));
          Serial.println(calculatePWM(m1));
          m2.active = true;
          m2.last_active = impulse.timer;
          break;

        case IMPULSE_COMMAND_CHANNEL_1_STOP:
          if (m1.brake_enabled && (impulse.timer - m1.last_active > m1.brake_timeout)) {
            digitalWrite(PIN_CHANNEL_1_A, 1);
            digitalWrite(PIN_CHANNEL_1_B, 1);
          } else {
            digitalWrite(PIN_CHANNEL_1_A, 0);
            digitalWrite(PIN_CHANNEL_1_B, 0);
          }
          break;

        case IMPULSE_COMMAND_CHANNEL_2_STOP:
          if (m2.brake_enabled && (impulse.timer - m2.last_active > m2.brake_timeout)) {
            digitalWrite(PIN_CHANNEL_2_A, 1);
            digitalWrite(PIN_CHANNEL_2_B, 1);
          } else {
            digitalWrite(PIN_CHANNEL_2_A, 0);
            digitalWrite(PIN_CHANNEL_2_B, 0);
          }
          break;

        case IMPULSE_COMMAND_STOP_ALL:
          digitalWrite(PIN_CHANNEL_1_A, m1.brake_enabled);
          digitalWrite(PIN_CHANNEL_1_B, m1.brake_enabled);
          digitalWrite(PIN_CHANNEL_2_A, m2.brake_enabled);
          digitalWrite(PIN_CHANNEL_2_B, m2.brake_enabled);
          break;

        case IMPULSE_COMMAND_RESET:
          impulse.timer = 0;
          impulse.last_timer = 0;
          impulse.last_packet = 0;
          impulse.last_heartbeat = 0;


          m1.brake_enabled = 0;
          m1.failsafe_brake = 0;
          m1.active = 0;
          m1.brake_timeout = 255;
          m1.payload = 0;
          m1.curve_exponent = 1;
          m1.maximum_speed = 255;
          m1.last_active = 0;

          m2.brake_enabled = 0;
          m2.failsafe_brake = 0;
          m2.active = 0;
          m2.brake_timeout = 255;
          m2.payload = 0;
          m2.curve_exponent = 1;
          m2.maximum_speed = 255;
          m2.last_active = 0;
          break;
      }
    }
    Serial.println("Packet checker reports: " + String(packet_code));
    if (packet_code != 0) {
      host.sendPacket(IMPULSE_OUTBOUND_ERROR, packet_code);
    }

    if (impulse.timer - impulse.last_heartbeat > 100) {
      host.sendPacket(IMPULSE_OUTBOUND_HEARTBEAT);
    }
  }
  
  if (impulse.timer - impulse.last_packet > USR_SERIAL_SAFETY_TIMEOUT) {
    digitalWrite(PIN_CHANNEL_1_A, m1.brake_enabled);
    digitalWrite(PIN_CHANNEL_1_B, m1.brake_enabled);
    digitalWrite(PIN_CHANNEL_2_A, m2.brake_enabled);
    digitalWrite(PIN_CHANNEL_2_B, m2.brake_enabled);
  }
  
}
