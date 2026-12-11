#include "bfr_provisions.h"

uint8_t bfr_master_registry[][2] ={
  {FIREFLY_INBOUND_COMMAND_MAXIMUM, FIREFLY_OUTBOUND_COMMAND_MAXIMUM},
  {IMPULSE_INBOUND_COMMAND_MAXIMUM, IMPULSE_OUTBOUND_COMMAND_MAXIMUM}
};

//checks to see if some number equals a packet error alias

DataStream::DataStream(uint8_t _their_address, uint8_t _my_address, HardwareSerial* _port){
  _serial = _port;
  ConnectionInfo.their_address = _their_address;
  ConnectionInfo.my_address = _my_address;
}


int DataStream::packetBad() {
  CRC8 crc;

  crc.add(_p.packet, 4);
  int crc_value = crc.calc();
  crc.restart();
  if (
    _p.packet[PACKET_START] == EXPECTED_START && _p.packet[PACKET_COMMAND] <= bfr_master_registry[ConnectionInfo.my_address][0] && _p.packet[PACKET_COMMAND] <= bfr_master_registry[ConnectionInfo.their_address][1] && _p.packet[PACKET_CRC] == crc_value) {
    return 0;  //no error
  }
  else if (_p.packet[PACKET_COMMAND] > bfr_master_registry[ConnectionInfo.my_address][0]) {
    return 1;
  }
  else if (_p.packet[PACKET_COMMAND] > bfr_master_registry[ConnectionInfo.their_address][1]){
    return 2;
  }
  else if (_p.packet[PACKET_CRC] != crc_value){
    return crc_value;
  }
  else{
    return 3;
  }
}

//function that looks for serial data and builds a packet with it
bool DataStream::receiveAndAssign(PacketData* _d, uint8_t* return_code) {
 
  if (return_code != nullptr) {
    *return_code = 0;
  }

  if (_serial == nullptr) {
    _p.received_data = Serial.parseInt();

  } else {
    _p.received_data = _serial->read();
  }

  //if got start bit
  if (_p.received_data == EXPECTED_START && !_p.start_chain) {
    Serial.println("got start");

    _p.packet[0] = _p.received_data;
    _p.start_chain = true;  //start the chain
  } else if (_p.start_chain) {

    _p.num_bytes++;
    _p.packet[_p.num_bytes] = _p.received_data;
  }

  if (_p.num_bytes >= 4) {   //if we have enough bytes, calculate the checksum
    _p.start_chain = false;  //whether or not the start packet was received
    _p.num_bytes = 0;        //the number of bytes received so far
    int packet_status = packetBad();
    *return_code = packet_status;

    if (!packet_status && _d != nullptr) {  //if there is no error, continue

      _d->command = _p.packet[PACKET_COMMAND];
      _d->data1 = _p.packet[PACKET_DATA1];
      _d->data2 = _p.packet[PACKET_DATA2];
      _d->crc = _p.packet[PACKET_CRC];

      return true;
    } else {
      return false;
    }
  } else {
    return false;
  }
}


uint8_t DataStream::sendPacket(byte _command, byte _data1, byte _data2) {
  CRC8 crc;

  uint8_t packet[5] = { 255, _command, _data1, _data2};

  crc.add(packet, 4);
  packet[4] = crc.calc();

  if (_serial == nullptr) {
    Serial.write(packet, sizeof(packet));
  } else {
    _serial->write(packet, sizeof(packet));
  }

  return packet[4];
}

