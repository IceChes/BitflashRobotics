// Code comments written by me, formatted by Gemma 4, and edited by me again.

#ifndef BFR_PROVISIONS_H
#define BFR_PROVISIONS_H

#include <Arduino.h>
#include <CRC8.h>

#define EXPECTED_START 255

#define PACKET_START 0
#define PACKET_COMMAND 1
#define PACKET_DATA1 2
#define PACKET_DATA2 3
#define PACKET_CRC 4



// Firefly
#define FIREFLY_DEVICE_ADDRESS 0
#define FIREFLY_INBOUND_COMMAND_MAXIMUM 255  // [currently undefined]
#define FIREFLY_OUTBOUND_COMMAND_MAXIMUM 255  // [currently undefined]
// Firefly's inbound and outbound commands section is empty.
// It is the primary control device, so it sends and receives the data outlined elsewhere.

// Impulse
#define IMPULSE_DEVICE_ADDRESS 1
#define IMPULSE_INBOUND_COMMAND_MAXIMUM 10
#define IMPULSE_OUTBOUND_COMMAND_MAXIMUM 1
// Commands Impulse can receive
#define IMPULSE_COMMAND_SET_CURVE 0
#define IMPULSE_COMMAND_SET_BRAKE 1
#define IMPULSE_COMMAND_SET_BRAKE_TIMEOUT 2
#define IMPULSE_COMMAND_SET_FAIL_BRAKE 3
#define IMPULSE_COMMAND_SET_MAXIMUM_SPEEDS 4
#define IMPULSE_COMMAND_CHANNEL_1_FORWARDS 5
#define IMPULSE_COMMAND_CHANNEL_1_BACKWARDS 6
#define IMPULSE_COMMAND_CHANNEL_2_FORWARDS 7
#define IMPULSE_COMMAND_CHANNEL_2_BACKWARDS 8
#define IMPULSE_COMMAND_CHANNEL_1_STOP 9
#define IMPULSE_COMMAND_CHANNEL_2_STOP 10
#define IMPULSE_COMMAND_STOP_ALL 11
#define IMPULSE_COMMAND_RESET 12
// Commands Impulse can send
#define IMPULSE_OUTBOUND_READY 0
#define IMPULSE_OUTBOUND_ERROR 1
#define IMPULSE_OUTBOUND_HEARTBEAT 2
// Error codes Impulse can throw (remember that 0-5 are reserved for global packet errors)
// [there's nothing here]
// Info codes Impulse can send (remember that 0 is reserved for global alive signals)
// [there's nothing here]


/*
 * The master device registry is an array indexed by the sequential device ID system.
 * Each index contains a 2-item array.
 * Item 0 is the max command value a device is able to receive, and item 1 is the max command value a device can send.
 */
extern uint8_t bfr_master_registry[][2];

/*
 * This is the finished PacketData struct.
 * It contains a finished packet.
 */

struct PacketData {
  uint8_t command;
  uint8_t data1;
  uint8_t data2;
  uint8_t crc;  //crc8 checksum
};



/*
 * This is the PacketInput class. It makes it easier to handle incoming data streams as objects.
 */

class DataStream {
private:

  /*
   * This is a pointer for the serial port associated with the input data stream.
   * If there's no HardwareSerial port, it can be set to nullptr to use the default Serial port.
   */

  HardwareSerial* _serial;

  /*
   * This is the PacketControls struct.
   * It contains all of the variables and information related to handling incoming packets.
   *
   * received_data : The current byte being received through Serial.read() (or hwSerial.read()).
   * start_chain   : A bool which indicates that a start byte has been received.
   *                 Helps receiveAndAssign() start looking for the rest of the data.
   * num_bytes     : An index for which bytes have been received.
   * packet        : The incoming data's temporary storage array.
   */

  struct PacketControls {
    uint8_t received_data;  //raw received serial data
    bool start_chain;       //whether or not the start packet was received
    int num_bytes = 0;      //the number of bytes received so far
    uint8_t packet[5];      //the actual packet
  } _p;

public:

  /*
   * Class constructor which passes the data stream's associated serial port.
   * Defaults to nullptr if nothing is passed, using the default Serial port.
   */

  DataStream(uint8_t _their_address, uint8_t _my_address, HardwareSerial* _port = nullptr);

  struct {
    uint8_t their_address;
    uint8_t my_address;
  } ConnectionInfo;

  /*
   * void packetBad();
   * A helper function that runs an unfinished packet through all of the checks it
   * has to go through before it is assigned to a PacketData struct.
   * You probably won't use this, it's used by receiveAndAssign().
   *
   * Returns GLOBAL_PACKET_ERROR_NONE (0) if everything is okay. Otherwise returns:
   *
   * GLOBAL_PACKET_ERROR_WRONG_ADDRESS (1)
   * Packet was not addressed to the address given in assign().
   *_CHANNEL_1_
   * GLOBAL_PACKET_ERROR_OUT_OF_RANGE (2)
   * Device does not have a corresponding command value for the command received.
   *
   * GLOBAL_PACKET_ERROR_BAD_CRC (3)
   * All of the data is valid, but the CRC checksum doesn't seem to match up with the
   * one expected.
   *
   * GLOBAL_PACKET_ERROR_OTHER_PACKET (4)
   * Something else went wrong (catch-all, shouldn't happen).
   */

  int packetBad();

  /*
   * bool receiveAndAssign(PacketData* d, uint8_t* return_code, HardwareSerial* serialPort);
   * The primary function for receiving data into a packet. Returns true and
   * assigns the packet information to the passed PacketData item when a finished
   * and good packet is received.
   *
   * PacketData* d         : A reference to the PacketData struct to assign new packets to.
   * uint8_t* return_code  : A reference to a return code value to assign the current status
   *                         of the data collection. The following return codes can be
   *                         assigned to return_code based on what is going on:
   *
   * GLOBAL_PACKET_ERROR_NONE (0)         : No error.
   * GLOBAL_PACKET_ERROR_WRONG_ADDRESS (1): Packet was not addressed to the address
   *                                        given in assign().
   * GLOBAL_PACKET_ERROR_OUT_OF_RANGE (2) : Device does not have a corresponding command
   *                                        value for the command received.
   * GLOBAL_PACKET_ERROR_BAD_CRC (3)      : All of the data is valid, but the CRC
   *                                        checksum doesn't seem to match up with the
   *                                        one expected.
   * GLOBAL_PACKET_ERROR_OTHER_PACKET (4) : Something else went wrong with the
   *                                        packetBad() function (catch-all,
   *                                        shouldn't happen).
   *
   * HardwareSerial* serialPort : An optional parameter which allows the user to pass
   *                              on a HardwareSerial port. If this parameter is not
   *                              passed (or nullptr is passed), the default
   *                              Serial.read() will be used for reading new data.
   */

  bool receiveAndAssign(PacketData* _d, uint8_t* return_code);

  /*
   * sendPacket(uint8_t id, uint8_t command, uint8_t payload, HardwareSerial* serialPort)
   * The primary function for sending a packet. Automatically adds the preceding
   * start byte and calculates/appends the CRC checksum. Returns the CRC checksum
   * of the sent packet.
   * uint8_t id       : The device ID of the target.
   * uint8_t command   : The command value to send to the target.
   * uint8_t payload   : The payload value to send to the target.
   */
  uint8_t sendPacket(uint8_t _command, uint8_t _data1 = 0, uint8_t _data2 = 0);

};

#endif
