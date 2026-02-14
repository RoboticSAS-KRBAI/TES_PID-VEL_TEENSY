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
// const float LOOP_DT = 0.02; // 50 Hz

// // HWT950TTL on Serial6
// #define HWT_SERIAL Serial6

// /* GLOBALS */
// Servo thruster[NUM_THRUSTERS];

// // PID variables (TUNINGAN TIDAK DIUBAH)
// float kp = 0.8, ki = 0.0, kd = 0.1;
// float setpoint = 0.0;
// float measured_velocity = 0.0;

// float integral = 0.0;
// float last_error = 0.0;

// // GyroZ dari IMU
// float gyroZ = 0.0;

// unsigned long last_time = 0;
// unsigned long last_print_time = 0;
// const unsigned long PRINT_INTERVAL = 500;

// // WitMotion SDK flag
// static volatile char s_cDataUpdate = 0;

// // Baudrate scanning
// static uint32_t c_uiBaud[2] = {9600, 115200};

// /* ===== WITMOTION SDK CALLBACKS ===== */
// static void SensorUartSend(uint8_t *p_data, uint32_t uiSize) {
//   HWT_SERIAL.write(p_data, uiSize);
//   HWT_SERIAL.flush();
// }

// static void Delayms(uint16_t ucMs) {
//   delay(ucMs);
// }

// static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum) {
//   // Set flag ketika ada data gyro baru (register GZ = 0x39)
//   s_cDataUpdate = 1;
// }

// /* ===== AUTO SCAN BAUDRATE ===== */
// static void AutoScanSensor(void) {
//   int i, iRetry;
//   for (i = 0; i < 2; i++) {
//     HWT_SERIAL.begin(c_uiBaud[i]);
//     HWT_SERIAL.flush();
//     iRetry = 2;
//     s_cDataUpdate = 0;
    
//     while (iRetry--) {
//       WitReadReg(AX, 3);
//       delay(100);
//       while (HWT_SERIAL.available()) {
//         WitSerialDataIn(HWT_SERIAL.read());
//       }
//       if (s_cDataUpdate != 0) {
//         Serial.print("HWT950TTL Found at: ");
//         Serial.println(c_uiBaud[i]);
//         return;
//       }
//     }
//   }
//   Serial.println("HWT950TTL NOT FOUND!");
// }

// /* PID (TUNINGAN TIDAK DIUBAH) */
// struct PIDOutput {
//   float p;
//   float i;
//   float d;
//   float total;
// };

// PIDOutput pid_update(float sp, float pv, int pwm_out)
// {
//   float err = sp - pv;
  
//   // Deadband (TIDAK DIUBAH)
//   if (abs(err) < 3.0) {
//     err = 0.0;
//   }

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

// /* THRUSTER (TIDAK DIUBAH) */
// void applyYaw(int pwm) {
//   thruster[0].writeMicroseconds(pwm);
//   thruster[2].writeMicroseconds(pwm);
//   thruster[1].writeMicroseconds(3000 - pwm);
//   thruster[3].writeMicroseconds(3000 - pwm);
//   for (int i = 4; i < 8; i++) thruster[i].writeMicroseconds(PWM_NEUTRAL);
// }

// /* SERIAL (TIDAK DIUBAH) */
// void parseSerial()
// {
//   if (!Serial.available()) return;

//   String cmd = Serial.readStringUntil('\n');
//   cmd.trim();

//   if (cmd == "stop") {
//     setpoint = 0.0;
//     integral = 0.0;
//     last_error = 0.0;
    
//     for (int i = 0; i < NUM_THRUSTERS; i++) {
//       thruster[i].writeMicroseconds(PWM_NEUTRAL);
//     }
    
//     Serial.println("EMERGENCY STOP!");
//     return;
//   }

//   int space_idx = cmd.indexOf(' ');
//   if (space_idx > 0) {
//     String key = cmd.substring(0, space_idx);
//     float val = cmd.substring(space_idx + 1).toFloat();

//     if (key == "sp") {
//       setpoint = val;
//       if (setpoint == 0.0) {
//         integral = 0.0;
//         Serial.println("Integral reset!");
//       }
//     }
//     else if (key == "kp") kp = val;
//     else if (key == "ki") ki = val;
//     else if (key == "kd") kd = val;

//     Serial.println("\n=== UPDATED ===");
//     Serial.print("SP: "); Serial.println(setpoint);
//     Serial.print("KP: "); Serial.println(kp);
//     Serial.print("KI: "); Serial.println(ki);
//     Serial.print("KD: "); Serial.println(kd);
//     Serial.println();
//   }
// }

// /* SETUP */
// void setup()
// {
//   Serial.begin(115200);
//   delay(1000);

//   Serial.println("=== PID Velocity (Yaw Rate from GyroZ HWT950TTL) ===");

//   // Init WitMotion SDK for HWT950TTL
//   WitInit(WIT_PROTOCOL_NORMAL, 0x50);
//   WitSerialWriteRegister(SensorUartSend);
//   WitRegisterCallBack(SensorDataUpdata);
//   WitDelayMsRegister(Delayms);
  
//   Serial.println("Scanning HWT950TTL...");
//   AutoScanSensor();

//   // Init thrusters
//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   // Test gyro reading
//   Serial.println("Testing GyroZ...");
//   delay(1000);
  
//   for (int i = 0; i < 5; i++) {
//     while (HWT_SERIAL.available()) {
//       WitSerialDataIn(HWT_SERIAL.read());
//     }
//     if (s_cDataUpdate) {
//       float testGZ = (float)sReg[GZ] / 32768.0f * 2000.0f;
//       Serial.print("GyroZ: ");
//       Serial.print(testGZ, 2);
//       Serial.println(" deg/s");
//       s_cDataUpdate = 0;
//     } else {
//       Serial.println("Waiting for gyro data...");
//     }
//     delay(200);
//   }

//   last_time = millis();
//   last_print_time = millis();
  
//   Serial.println("\nReady!");
//   Serial.println("Commands: sp <deg/s> | kp/ki/kd <val> | stop");
// }

// /* LOOP */
// void loop()
// {
//   parseSerial();

//   // Terus baca data serial dari HWT950TTL ke SDK
//   while (HWT_SERIAL.available()) {
//     WitSerialDataIn(HWT_SERIAL.read());
//   }

//   // Jika ada data gyro baru dari SDK
//   if (s_cDataUpdate) {
//     // Ambil GyroZ langsung dari register SDK
//     // Rumus: Raw / 32768 * 2000 = deg/s
//     gyroZ = (float)sReg[GZ] / 32768.0f * 2000.0f;
    
//     // Langsung pakai sebagai measured_velocity (yaw rate)
//     // Tidak perlu low-pass filter karena IMU sudah internal filter
//     measured_velocity = gyroZ;
    
//     s_cDataUpdate = 0;
//   }

//   // PID control loop (TIDAK DIUBAH)
//   unsigned long now = millis();
//   if ((now - last_time) >= (LOOP_DT * 1000)) {
//     last_time = now;

//     PIDOutput pid = pid_update(setpoint, measured_velocity, PWM_NEUTRAL);
//     float control = constrain(pid.total, -3.0, 3.0); //-3.0, 3.0

//     int pwm = PWM_NEUTRAL + (control * 22); //21 // control * 20
//     pwm = constrain(pwm, PWM_MIN, PWM_MAX);

//     applyYaw(pwm);

//     // Print
//     if ((now - last_print_time) >= PRINT_INTERVAL) {
//       last_print_time = now;
      
//       Serial.print("GyroZ: "); Serial.print(gyroZ, 2);
//       Serial.print(" | Rate: "); Serial.print(measured_velocity, 2);
//       Serial.print(" | SP: "); Serial.print(setpoint, 2);
//       Serial.print(" | P: "); Serial.print(pid.p, 3);
//       Serial.print(" | I: "); Serial.print(pid.i, 4);
//       Serial.print(" | D: "); Serial.print(pid.d, 4);
//       Serial.print(" | Total: "); Serial.print(pid.total, 3);
//       Serial.print(" | PWM: "); Serial.println(pwm);
//     }
//   }
// }