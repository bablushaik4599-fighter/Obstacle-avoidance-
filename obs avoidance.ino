#include <NewPing.h> // For the ultrasonic sensor
#include <SoftwareSerial.h> // Facilitates communication b/w Arduino and Pixhawk
#include "C:\Users\bablu\Downloads\mavlink\mavlink\common\mavlink.h"

#define MAX_DISTANCE 70

// Define the sensor pins for front, back, left, and right
SoftwareSerial mySerial(10, 11); // RX, TX
NewPing sonar_B(2, 3, MAX_DISTANCE); // Back sensor
NewPing sonar_F(4, 5, MAX_DISTANCE); // Front sensor
NewPing sonar_L(6, 7, MAX_DISTANCE); // Left sensor
NewPing sonar_R(8, 9, MAX_DISTANCE); // Right sensor

unsigned long HeartbeatTime = 0;
int OUTPUT_PITCH = 0;
int OUTPUT_ROLL = 0;
int TRIG_PITCH = 0;
int TRIG_ROLL = 0;
int FRONT_SENSOR = 0;
int BACK_SENSOR = 0;
int LEFT_SENSOR = 0;
int RIGHT_SENSOR = 0;
int PITCH_BACK = 0;
int PITCH_FRONT = 0;
int ROLL_LEFT = 0;
int ROLL_RIGHT = 0;

void setup() {
  Serial.begin(9600); // Monitor output
  mySerial.begin(57600); // Communication with Pixhawk
  Serial.println(" Setup complete, starting loop...");
}

void loop() {
  // Heartbeat
  if ((millis() - HeartbeatTime) > 1000) {
    HeartbeatTime = millis();
    PIX_HEART_BEAT();
    Serial.println("Heartbeat sent to Pixhawk.");
  }

  // Read sensor values
  FRONT_SENSOR = sonar_F.ping_cm();
  BACK_SENSOR = sonar_B.ping_cm();
  LEFT_SENSOR = sonar_L.ping_cm();
  RIGHT_SENSOR = sonar_R.ping_cm();

  TRIG_PITCH = FRONT_SENSOR + BACK_SENSOR;
  TRIG_ROLL = LEFT_SENSOR + RIGHT_SENSOR;

  // Print sensor values for debugging
  Serial.print("Front Sensor: ");
  Serial.print(FRONT_SENSOR);
  Serial.print(" cm, Back Sensor: ");
  Serial.print(BACK_SENSOR);
  Serial.print(" cm, Left Sensor: ");
  Serial.print(LEFT_SENSOR);
  Serial.print(" cm, Right Sensor: ");
  Serial.print(RIGHT_SENSOR);
  Serial.println(" cm");

  // Calculate and send data
  OUTPUT_DATA();
}

void CALCULATE_PITCH() {
  // Calculate pitch based on front and back sensors
  if (BACK_SENSOR != 0 && BACK_SENSOR < MAX_DISTANCE) {
    PITCH_FRONT = 1500 - 30 - ((70 - BACK_SENSOR) * 6);
    OUTPUT_PITCH = PITCH_FRONT;
    Serial.print("Calculated Pitch Front: ");
    Serial.println(PITCH_FRONT);
  } else if (FRONT_SENSOR != 0 && FRONT_SENSOR < MAX_DISTANCE) {
    PITCH_BACK = 1500 + 30 + ((70 - FRONT_SENSOR) * 6);
    OUTPUT_PITCH = PITCH_BACK;
    Serial.print("Calculated Pitch Back: ");
    Serial.println(PITCH_BACK);
  } else {
    OUTPUT_PITCH = 1500;
    Serial.println("No obstacles detected, pitch neutral.");
  }
}

void CALCULATE_ROLL() {
  // Calculate roll based on left and right sensors
  if (LEFT_SENSOR != 0 && LEFT_SENSOR < MAX_DISTANCE) {
    ROLL_RIGHT = 1500 - 30 - ((70 - LEFT_SENSOR) * 6);
    OUTPUT_ROLL = ROLL_RIGHT;
    Serial.print("Calculated Roll Right: ");
    Serial.println(ROLL_RIGHT);
  } else if (RIGHT_SENSOR != 0 && RIGHT_SENSOR < MAX_DISTANCE) {
    ROLL_LEFT = 1500 + 30 + ((70 - RIGHT_SENSOR) * 6);
    OUTPUT_ROLL = ROLL_LEFT;
    Serial.print("Calculated Roll Left: ");
    Serial.println(ROLL_LEFT);
  } else {
    OUTPUT_ROLL = 1500;
    Serial.println("No obstacles detected, roll neutral.");
  }
}

void OUTPUT_DATA() {
  CALCULATE_PITCH();
  CALCULATE_ROLL();
  SEND_DATA(OUTPUT_PITCH, OUTPUT_ROLL);
}

// Mavlink heartbeat
void PIX_HEART_BEAT() {
  mavlink_message_t msg;
  uint8_t buf[MAVLINK_MAX_PACKET_LEN];
  uint16_t len;

  mavlink_msg_heartbeat_pack(255, 0, &msg, MAV_TYPE_QUADROTOR, MAV_AUTOPILOT_GENERIC, 0, 1, 0);
  len = mavlink_msg_to_send_buffer(buf, &msg);

  mySerial.write(buf, len);
}

void SEND_DATA(int P, int R) {
  mavlink_message_t msg;
  uint8_t buf[MAVLINK_MAX_PACKET_LEN];
  uint16_t len;


  if (TRIG_ROLL != 0 || TRIG_PITCH != 0)
 {
  if (TRIG_PITCH != 0) {
    mavlink_msg_rc_channels_override_pack(255, 0, &msg, 1, 0, 0, P, 0, 0, 0, 0, 0, 0);
  } 
  else
  {
    mavlink_msg_rc_channels_override_pack(255, 0, &msg, 1, 0, R, 0, 0, 0, 0, 0, 0, 0);
  }
 }
 else  {
    mavlink_msg_rc_channels_override_pack(255, 0, &msg, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0);
  }
 
  len = mavlink_msg_to_send_buffer(buf, &msg);
  mySerial.write(buf, len);

  Serial.print("Data sent to Pixhawk: ");
  Serial.print("Pitch: ");
  Serial.print(P);
  Serial.print(", Roll: ");
  Serial.println(R);
}
