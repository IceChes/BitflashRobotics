//motorcontrols struct used by multiple code areas


struct MotorControls {
  bool brake_enabled = 0;
  bool failsafe_brake = 0;
  bool active = 0;
  unsigned int brake_timeout = 255;
  int payload = 0;
  int curve_exponent = 1;
  int maximum_speed = 255;
  unsigned long last_active;
};

struct {
  unsigned long timer;
  unsigned long last_timer;
  unsigned long last_packet;
  unsigned long last_heartbeat;
} impulse;


//impulse-specific PWM calculation code
int
calculatePWM(MotorControls _MotorControl) {

  if (_MotorControl.maximum_speed <= 0) {
    return 0;
  } else {
    float _normalized = float(_MotorControl.payload) / float(_MotorControl.maximum_speed);
    float _curved_value = pow(_normalized, _MotorControl.curve_exponent);
    return int(_curved_value * _MotorControl.maximum_speed);
  }
}
