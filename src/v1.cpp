// #include <Arduino.h>
// #include <Servo.h>
// #include <REG.h>
// #include <wit_c_sdk.h>

// /* CONFIG */
// #define NUM_THRUSTERS 8
// const int thruster_pin[NUM_THRUSTERS] = {0,1,2,3,4,5,6,7};

// const int PWM_NEUTRAL = 1500;
// const int PWM_MIN = 1100;
// const int PWM_MAX = 1900;
// const float LOOP_DT = 0.02;

// /* GLOBALS */
// Servo thruster[NUM_THRUSTERS];

// float kp = 1.0, ki = 0.0, kd = 0.0;
// float setpoint = 0.0;
// float measured_velocity = 0.0;

// float integral = 0.0;
// float last_error = 0.0;

// unsigned long last_time = 0;
// unsigned long last_print_time = 0;
// const unsigned long PRINT_INTERVAL = 500;

// String mode = "yaw";

// extern int16_t sReg[REGSIZE];
// static volatile char s_cDataUpdate = 0;
// const uint32_t c_uiBaud[8] = { 0, 4800, 9600, 19200, 38400, 57600, 115200, 230400 };

// /* CALLBACKS */
// static void SensorUartSend(uint8_t *p_data, uint32_t uiSize) {
//   Serial6.write(p_data, uiSize);
//   Serial6.flush();
// }

// static void Delayms(uint16_t ucMs) {
//   delay(ucMs);
// }

// static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum) {
//   for (int i = 0; i < uiRegNum; i++) {
//     if (uiReg == GX || uiReg == GY || uiReg == GZ) {
//       s_cDataUpdate = 1;
//     }
//     uiReg++;
//   }
// }

// static void AutoScanSensor(void) {
//   int iRetry;
//   for (size_t i = 0; i < sizeof(c_uiBaud) / sizeof(c_uiBaud[0]); i++) {
//     Serial6.begin(c_uiBaud[i]);
//     Serial6.flush();
//     iRetry = 2;
//     s_cDataUpdate = 0;
//     do {
//       WitReadReg(AX, 3);
//       delay(200);
//       while (Serial6.available()) {
//         WitSerialDataIn(Serial6.read());
//       }
//       if (s_cDataUpdate != 0) {
//         Serial.print(c_uiBaud[i]);
//         Serial.print(" baud find sensor\r\n");
//         return;
//       }
//       iRetry--;
//     } while (iRetry);
//   }
//   Serial.print("Cannot find sensor\r\n");
// }

// /* PID */
// struct PIDOutput {
//   float p;
//   float i;
//   float d;
//   float total;
// };

// PIDOutput pid_update(float sp, float pv, int pwm_out)
// {
//   float err = sp - pv;

//   if (pwm_out > PWM_MIN && pwm_out < PWM_MAX) {
//     integral += err * LOOP_DT;
//   }
//   integral = constrain(integral, -10, 10);

//   float derivative = (err - last_error) / LOOP_DT;
//   last_error = err;

//   PIDOutput output;
//   output.p = kp * err;
//   output.i = ki * integral;
//   output.d = kd * derivative;
//   output.total = output.p + output.i + output.d;

//   return output;
// }

// /* THRUSTER */
// void applyYaw(int pwm) {
//   thruster[0].writeMicroseconds(pwm);
//   thruster[2].writeMicroseconds(pwm);
//   thruster[1].writeMicroseconds(3000 - pwm);
//   thruster[3].writeMicroseconds(3000 - pwm);
//   for (int i = 4; i < 8; i++) thruster[i].writeMicroseconds(PWM_NEUTRAL);
// }

// void applyPitch(int pwm) {
//   thruster[4].writeMicroseconds(pwm);
//   thruster[5].writeMicroseconds(pwm);
//   thruster[6].writeMicroseconds(3000 - pwm);
//   thruster[7].writeMicroseconds(3000 - pwm);
//   for (int i = 0; i < 4; i++) thruster[i].writeMicroseconds(PWM_NEUTRAL);
// }

// void applyRoll(int pwm) {
//   thruster[4].writeMicroseconds(pwm);
//   thruster[6].writeMicroseconds(pwm);
//   thruster[5].writeMicroseconds(3000 - pwm);
//   thruster[7].writeMicroseconds(3000 - pwm);
//   for (int i = 0; i < 4; i++) thruster[i].writeMicroseconds(PWM_NEUTRAL);
// }

// /* SERIAL */
// void parseSerial()
// {
//   if (!Serial.available()) return;

//   String cmd = Serial.readStringUntil('\n');
//   cmd.trim();

//   int space_idx = cmd.indexOf(' ');
//   if (space_idx > 0) {
//     String key = cmd.substring(0, space_idx);
//     String val_str = cmd.substring(space_idx + 1);

//     if (key == "mode") {
//       mode = val_str;
//       Serial.print("Mode: "); Serial.println(mode);
//     }
//     else {
//       float val = val_str.toFloat();
//       if (key == "sp") setpoint = val;
//       else if (key == "kp") kp = val;
//       else if (key == "ki") ki = val;
//       else if (key == "kd") kd = val;

//       Serial.println("\n=== UPDATED ===");
//       Serial.print("Mode: "); Serial.println(mode);
//       Serial.print("SP: "); Serial.println(setpoint);
//       Serial.print("KP: "); Serial.println(kp);
//       Serial.print("KI: "); Serial.println(ki);
//       Serial.print("KD: "); Serial.println(kd);
//       Serial.println();
//     }
//   }
// }

// /* SETUP */
// void setup()
// {
//   Serial.begin(115200);
//   delay(1000);

//   Serial.println("=== PID Velocity Test ===");

//   WitInit(WIT_PROTOCOL_NORMAL, 0x50);
//   WitSerialWriteRegister(SensorUartSend);
//   WitRegisterCallBack(SensorDataUpdata);
//   WitDelayMsRegister(Delayms);
  
//   Serial.println("Scanning IMU...");
//   AutoScanSensor();
//   delay(500);

//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   last_time = millis();
//   last_print_time = millis();
  
//   Serial.println("Ready!");
//   Serial.println("Commands: mode yaw/pitch/roll | sp <deg/s> | kp/ki/kd <val>");
// }

// /* LOOP */
// void loop()
// {
//   parseSerial();

//   while (Serial6.available()) {
//     WitSerialDataIn(Serial6.read());
//   }

//   if (s_cDataUpdate) {
//     if (mode == "yaw") {
//       measured_velocity = (float)sReg[GZ] / 32768.0f * 2000.0f;
//     }
//     else if (mode == "pitch") {
//       measured_velocity = (float)sReg[GY] / 32768.0f * 2000.0f;
//     }
//     else if (mode == "roll") {
//       measured_velocity = (float)sReg[GX] / 32768.0f * 2000.0f;
//     }
//     s_cDataUpdate = 0;
//   }

//   unsigned long now = millis();
//   if ((now - last_time) >= (LOOP_DT * 1000)) {
//     last_time = now;

//     PIDOutput pid = pid_update(setpoint, measured_velocity, PWM_NEUTRAL);
//     float control = constrain(pid.total, -3.0, 3.0);

//     int pwm = PWM_NEUTRAL + (control * 20);
//     pwm = constrain(pwm, PWM_MIN, PWM_MAX);

//     if (mode == "yaw") applyYaw(pwm);
//     else if (mode == "pitch") applyPitch(pwm);
//     else if (mode == "roll") applyRoll(pwm);

//     if ((now - last_print_time) >= PRINT_INTERVAL) {
//       last_print_time = now;
      
//       Serial.print(mode);
//       Serial.print(" | SP: "); Serial.print(setpoint, 2);
//       Serial.print(" | PV: "); Serial.print(measured_velocity, 2);
//       Serial.print(" | P: "); Serial.print(pid.p, 2);
//       Serial.print(" | I: "); Serial.print(pid.i, 2);
//       Serial.print(" | D: "); Serial.print(pid.d, 2);
//       Serial.print(" | Total: "); Serial.print(pid.total, 2);
//       Serial.print(" | PWM: "); Serial.println(pwm);
//     }
//   }
// }