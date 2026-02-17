// #include <Arduino.h>
// #include <Servo.h>
// #include <REG.h>
// #include <wit_c_sdk.h>

// /* ================= CONFIG ================= */
// #define NUM_THRUSTERS 8
// const int thruster_pin[NUM_THRUSTERS] = {0, 1, 2, 3, 4, 5, 6, 7};

// // HWT905 Connection
// #define HWT_SERIAL Serial6

// // ===== DEAD BAND DATA =====
// const int PWM_REVERSE_START = 1476;
// const int PWM_FORWARD_START = 1518;
// const int PWM_NEUTRAL = 1500;
// const int PWM_MIN = 1250;
// const int PWM_MAX = 1750;
// const float LOOP_DT = 0.01; // 100 Hz

// /* ================= GLOBALS ================= */
// Servo thruster[NUM_THRUSTERS];

// // PID Variables
// float kp = 0.0, ki = 0.0, kd = 0.0;
// float setpoint = 0.0;
// float measured_velocity = 0.0; // GyroZ
// float yaw_current = 0.0;       // Euler Yaw

// float integral = 0.0;
// float last_error = 0.0;
// float err = 0.0;

// // moving average
// #define MA_LEN 100                  // panjang moving average
// float ma_buffer[MA_LEN] = {0};
// int ma_index = 0;
// float measured_velocity_ma = 0;   // hasil moving average

// int thruster_pwm[NUM_THRUSTERS] = {1500, 1500, 1500, 1500, 1500, 1500, 1500, 1500};

// // WitMotion SDK
// static volatile char s_cDataUpdate = 0;
// static uint32_t c_uiBaud[2] = {115200, 9600};

// // Timing
// unsigned long last_time = 0;
// unsigned long last_print_time = 0;
// const unsigned long PRINT_INTERVAL = 50; 

// /* ================= CALLBACKS ================= */
// static void SensorUartSend(uint8_t *p_data, uint32_t uiSize) {
//   HWT_SERIAL.write(p_data, uiSize);
//   HWT_SERIAL.flush();
// }
// static void Delayms(uint16_t ucMs) { delay(ucMs); }
// static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum) { s_cDataUpdate = 1; }

// static void AutoScanSensor(void) {
//   int i, iRetry;
//   for (i = 0; i < 2; i++) {
//     HWT_SERIAL.begin(c_uiBaud[i]); HWT_SERIAL.flush();
//     iRetry = 2; s_cDataUpdate = 0;
//     while (iRetry--) {
//       WitReadReg(AX, 3); delay(100);
//       while (HWT_SERIAL.available()) WitSerialDataIn(HWT_SERIAL.read());
//       if (s_cDataUpdate != 0) return;
//     }
//   }
// }

// /* ================= LOGIC ================= */
// float angleDifference(float target, float current) {
//   float diff = target - current;
//   if (diff > 180.0) diff -= 360.0;
//   else if (diff < -180.0) diff += 360.0;
//   return diff;
// }

// struct PIDOutput { float p; float i; float d; float total; };

// PIDOutput pid_update(float sp, float pv, int pwm_out) {
//   err = angleDifference(sp, pv); 
//   // if (abs(err) < 0.5) err = 0.0; // Deadband sensor

//   if (pwm_out > PWM_MIN && pwm_out < PWM_MAX) integral += err * LOOP_DT;
//   integral = constrain(integral, -50, 50);

//   float derivative = (err - last_error) / LOOP_DT;
//   last_error = err;

//   PIDOutput output;
//   output.p = kp * err;
//   output.i = ki * integral;
//   output.d = kd * derivative;
//   output.total = output.p + output.i + output.d;
//   return output;
// }

// void applyYaw(int pwm) {
//   thruster_pwm[0] = pwm;
//   thruster_pwm[2] = pwm;
//   thruster_pwm[1] = 3000 - pwm;
//   thruster_pwm[3] = 3000 - pwm;
  
//   thruster[0].writeMicroseconds(pwm);
//   thruster[2].writeMicroseconds(pwm);
//   thruster[1].writeMicroseconds(3000 - pwm);
//   thruster[3].writeMicroseconds(3000 - pwm);

//   for (int i = 4; i < 8; i++) {
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//     thruster_pwm[i] = PWM_NEUTRAL;
//   }
// }

// void parseSerial() {
//   if (!Serial.available()) return;
//   String cmd = Serial.readStringUntil('\n');
//   cmd.trim();
  
//   if (cmd == "stop") {
//     setpoint = 0.0;   //
//     integral = 0; 
//     last_error = 0;
//     for(int i=0; i<NUM_THRUSTERS; i++) {
//       thruster[i].writeMicroseconds(PWM_NEUTRAL);
//       thruster_pwm[i] = PWM_NEUTRAL;
//     }
//     return;
//   }
  
//   // Format manual: "kp 4.0"
//   if (cmd.startsWith("sp ")) setpoint = cmd.substring(3).toFloat();
//   else if (cmd.startsWith("kp ")) kp = cmd.substring(3).toFloat();
//   else if (cmd.startsWith("ki ")) ki = cmd.substring(3).toFloat();
//   else if (cmd.startsWith("kd ")) kd = cmd.substring(3).toFloat();
// }

// /* ================= SETUP ================= */
// void setup() {
//   Serial.begin(115200);
//   delay(1000);
  
//   WitInit(WIT_PROTOCOL_NORMAL, 0x50);
//   WitSerialWriteRegister(SensorUartSend);
//   WitRegisterCallBack(SensorDataUpdata);
//   WitDelayMsRegister(Delayms);
//   AutoScanSensor();

//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }
//   last_time = millis();
//   last_print_time = millis();
// }

// /* ================= LOOP ================= */
// void loop() {
//   parseSerial();
//   while (HWT_SERIAL.available()) WitSerialDataIn(HWT_SERIAL.read());

//   // Update Global Variables langsung dari Register (tidak nunggu flag)
//   // Register sReg otomatis diupdate oleh background function WitSerialDataIn
//   yaw_current = (float)sReg[Yaw] / 32768.0f * 180.0f;
//   measured_velocity = -(float)sReg[GZ] / 32768.0f * 2000.0f; 

//   // --- Moving Average ---
//   ma_buffer[ma_index] = measured_velocity;
//   ma_index = (ma_index + 1) % MA_LEN;

//   float sum = 0;
//   for (int i = 0; i < MA_LEN; i++) sum += ma_buffer[i];
//   measured_velocity_ma = sum / MA_LEN;



//   unsigned long now = millis();
//   if ((now - last_time) >= (LOOP_DT * 1000)) {
//     last_time = now;

//     PIDOutput pid = pid_update(setpoint, measured_velocity_ma, PWM_NEUTRAL);
    
//     int pwm;
//     float control = pid.total;
//     if (control > 0.0) pwm = PWM_FORWARD_START + control;
//     else if (control < -0.0) pwm = PWM_REVERSE_START + control;
//     else pwm = PWM_NEUTRAL;
    
//     pwm = constrain(pwm, PWM_MIN, PWM_MAX);
//     applyYaw(pwm);

//     if ((now - last_print_time) >= PRINT_INTERVAL) {
//       last_print_time = now;
      
//       // JSON Format: {"yaw":10.0, "velocity":0.5, ...}
//       Serial.print("{");
//       Serial.print("\"yaw\":"); Serial.print(yaw_current, 1); Serial.print(",");
//       Serial.print("\"velocity\":"); Serial.print(measured_velocity_ma, 2); Serial.print(","); // Pastikan key ini sama dengan Python
//       Serial.print("\"setpoint\":"); Serial.print(setpoint, 2); Serial.print(",");
//       Serial.print("\"error\":"); Serial.print(err, 2); Serial.print(",");
//       Serial.print("\"p\":"); Serial.print(pid.p, 3); Serial.print(",");
//       Serial.print("\"i\":"); Serial.print(pid.i, 4); Serial.print(",");
//       Serial.print("\"d\":"); Serial.print(pid.d, 4); Serial.print(",");
//       Serial.print("\"total\":"); Serial.print(pid.total, 3); Serial.print(",");
//       Serial.print("\"pwm\":"); Serial.print(pwm); Serial.print(",");
//       Serial.print("\"thrusters\":[");
//       for (int i = 0; i < 8; i++) {
//         Serial.print(thruster_pwm[i]);
//         if (i < 7) Serial.print(",");
//       }
//       Serial.println("]}");
//     }
//   }
// }