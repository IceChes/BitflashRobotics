#include <bfr_provisions.h>
#include <Bluepad32.h>
#include <Servo.h>
#include <CRC8.h>
#include <HardwareSerial.h>

#include "config.h"
#include "functions.h"

//data checksum item
CRC8 crc_1;
CRC8 crc_2;


HardwareSerial DriverSerial(1);     //motor drivers are to be connected to the driver port
HardwareSerial AccessorySerial(0);  //accessory modules are to be connected to the accessory port

Servo weapon_control;

//MAC addresses
//uint8_t controller_mac[6] = { 0xF2, 0x8D, 0x95, 0xD5, 0x01, 0xE6 };  //stadia
//uint8_t controller_mac[6] = { 0xC8, 0x3F, 0x26, 0x8D, 0xE6, 0x28 }; //xbox

//data controls
DataStream driver(IMPULSE_DEVICE_ADDRESS, FIREFLY_DEVICE_ADDRESS, &DriverSerial);
DataStream accessory(IMPULSE_DEVICE_ADDRESS, FIREFLY_DEVICE_ADDRESS, &AccessorySerial);



uint8_t driver_return_code;
uint8_t accessory_return_code;


//input data structs
PacketData d_driver;
PacketData d_accessory;





void setup() {


  robot.driver_address = IMPULSE_DEVICE_ADDRESS;
  robot.acc_address = IMPULSE_DEVICE_ADDRESS;

  Serial.begin(115200);
  Serial.println("INFO: Serial initialized.");

  //serial setup
  digitalWrite(PIN_SNAP_1_RX, 0);
  digitalWrite(PIN_SNAP_1_TX, 0);
  digitalWrite(PIN_SNAP_2_RX, 0);
  digitalWrite(PIN_SNAP_2_TX, 0);
  Serial.begin(115200);
  Serial.println("BLUEPAD: Activating bluepad...");
  BP32.setup(&onConnectedController, &onDisconnectedController);
  Serial.println("BLUEPAD: Controller should be connected.");

  delay(3000);
  DriverSerial.begin(115200, SERIAL_8N1, 9, 10);
  AccessorySerial.begin(115200, SERIAL_8N1, PIN_SNAP_2_RX, PIN_SNAP_2_TX);


  //impulse setup
  if (robot.current_drive_mode == IMPULSE) {
    if (USER_IMPULSE_RESET_ON_BOOT) {
      driver.sendPacket(IMPULSE_COMMAND_RESET);
    }

    driver.sendPacket(IMPULSE_COMMAND_SET_CURVE, USER_IMPULSE_CURVE_LEVEL);

    if (USER_IMPULSE_BRAKE) {
      driver.sendPacket(IMPULSE_COMMAND_SET_BRAKE, true, true);
      driver.sendPacket(IMPULSE_COMMAND_SET_BRAKE_TIMEOUT, USER_BRAKE_TIMEOUT, USER_BRAKE_TIMEOUT);
    } else {
      driver.sendPacket(IMPULSE_COMMAND_SET_BRAKE, false, false);
    }

    if (USER_IMPULSE_BRAKE_ON_STOP) {
      driver.sendPacket(IMPULSE_COMMAND_SET_FAIL_BRAKE, true, true);
    } else {
      driver.sendPacket(IMPULSE_COMMAND_SET_FAIL_BRAKE, false, false);
    }
  }
}





void loop() {



  //update timer
  firefly.main_timer = millis();







  //process the controller data if there is new controller data.
  stadia.data_updated = BP32.update();
  if (stadia.data_updated) {
    processControllers();
  }



  //Motor inverts
  //eventually want to optimize this to integrate with the invert buttn
  if (USER_INVERT_MOTOR_1) {
    stadia.inv_ls = map(stadia.ls, 509, -509, -509, 509);
  } else {
    stadia.inv_ls = stadia.ls;
  }

  if (USER_INVERT_MOTOR_2) {
    stadia.inv_rs = map(stadia.rs, 509, -509, -509, 509);
  } else {
    stadia.inv_rs = stadia.rs;
  }


  //Impulse driver handling
  if (robot.current_drive_mode == IMPULSE) {
    if (stadia.used_ls > 100 && firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_1_FORWARDS, map(stadia.used_ls, 100, 509, 0, USER_MOTOR_1_MAXIMUM_SPEED));
    } else if (stadia.used_ls < -100 && firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_1_BACKWARDS, map(stadia.used_ls, -100, -509, 0, USER_MOTOR_1_MAXIMUM_SPEED));
    } else if (firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_1_STOP);
    }

    if (stadia.used_rs > 100 && firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_2_FORWARDS, map(stadia.used_rs, 100, 509, 0, USER_MOTOR_2_MAXIMUM_SPEED));
    } else if (stadia.used_rs < -100 && firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_2_BACKWARDS, map(stadia.used_rs, -100, -509, 0, USER_MOTOR_2_MAXIMUM_SPEED));
    } else if (firefly.driver_alive) {
      driver.sendPacket(IMPULSE_COMMAND_CHANNEL_2_STOP);
    }

    if (firefly.main_timer - firefly.last_driver_heartbeat > 1000) {
      firefly.driver_alive = false;
    } else {
      firefly.driver_alive = true;
    }
  }


  //inversion handling. this logic will work regardless of what esc is selected
  if (robot.inverted) {
    stadia.used_ls = stadia.inv_rs;
    stadia.used_rs = stadia.inv_ls;
    if (stadia.dpad_state == 1) {
      robot.inverted = false;
      rumble(200, 255, 0, myControllers[0]);
      firefly.last_button_press = firefly.main_timer;
    }
  } else if (!robot.inverted) {
    stadia.used_ls = map(stadia.inv_ls, -509, 509, 509, -509);
    stadia.used_rs = map(stadia.inv_rs, -509, 509, 509, -509);
    if (stadia.dpad_state == 2) {
      robot.inverted = true;
      rumble(200, 0, 255, myControllers[0]);
      firefly.last_button_press = firefly.main_timer;
    }
  }



  if (robot.current_weapon_mode == BRUSHLESS) {
    if (robot.target_esc_value > robot.esc_value && (firefly.main_timer - firefly.last_esc_update_time > 1)) {
      robot.esc_value += USER_WEAPON_RATE_LIMIT;
      firefly.last_esc_update_time = firefly.main_timer;
    } else if (robot.target_esc_value < robot.esc_value && (firefly.main_timer - firefly.last_esc_update_time > 1)) {
      robot.esc_value -= USER_WEAPON_RATE_LIMIT;
      firefly.last_esc_update_time = firefly.main_timer;
    }

    //Toggle the throttle lock if A is pressed.
    if (stadia.rb && (firefly.main_timer - firefly.last_button_press > 200)) {
      robot.weapon_locked = !robot.weapon_locked;
      rumble(200, 255, 0, myControllers[0]);
      firefly.last_button_press = firefly.main_timer;
    }

    //If the throttle is locked, just make the target ESC value the current ESC value
    if (robot.weapon_locked) {
      robot.target_esc_value = robot.esc_value;
    } else {  //Otherwise, map RT as usual.
      robot.target_esc_value = map(stadia.rt, 0, 1020, 1000, USER_WEAPON_MAXIMUM_SPEED);
    }

    weapon_control.write(PIN_ESC, robot.esc_value);
  }



  if ((firefly.main_timer - firefly.last_debug_update > USER_DEBUG_UPDATE_INTERVAL) && USER_VERBOSE_LOGGING) {
    if (stadia.controller_connected) {
      Serial.println("INFO: Controller connected.");
      Serial.println("INFO: Inversion status: " + String(robot.inverted));
      Serial.println("INFO: Weapon interlock status: " + String(robot.weapon_locked));
    } else {
      Serial.println("WARN: Controller not connected!");
    }
    firefly.last_debug_update = firefly.main_timer;
  }
}