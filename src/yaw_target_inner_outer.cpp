// #include <Servo.h>
// #include <Arduino.h>
// #include <ModbusMaster.h>

// /* ================= CONFIG ================= */
// #define NUM_THRUSTERS 8
// const int thruster_pin[NUM_THRUSTERS] = {0,1,2,3,4,5,6,7};

// const int PWM_NEUTRAL = 1500;
// const int PWM_MIN = 1250;
// const int PWM_MAX = 1750;
// const float LOOP_DT = 0.02; // 50 Hz

// // Deadband values for forward and reverse
// const int DB_FORWARD[4] = {1518, 1518, 1520, 1520};
// const int DB_REVERSE[4] = {1476, 1476, 1476, 1476};

// const float CONTROL_DEADZONE = 1.5;

// #define DE_RE 20  // RS485 direction pin

// /* ================= GLOBALS ================= */
// Servo thruster[NUM_THRUSTERS];
// ModbusMaster nodemod;

// // PID Inner Loop (rate)
// float kp_rate = 4.0, ki_rate = 0.0, kd_rate = 0.0;
// float integral_rate = 0.0;
// float last_error_rate = 0.0;

// // Outer Loop (angle)
// float kp_angle = 2.0;

// // Thruster PWM values
// int thruster_pwm[NUM_THRUSTERS] = {1500,1500,1500,1500,1500,1500,1500,1500};

// // Compass
// float yaw_current = 0.0;
// float yaw_previous = 0.0;
// float yaw_rate = 0.0;

// // Moving average for yaw_rate
// #define YAW_MA_WINDOW 50
// float yaw_rate_buffer[YAW_MA_WINDOW] = {0};
// int yaw_rate_idx = 0;
// bool yaw_rate_full = false;
// float yaw_rate_ma = 0.0;

// // Timing
// unsigned long last_time = 0;
// unsigned long last_compass_time = 0;
// unsigned long last_print_time = 0;
// const unsigned long COMPASS_INTERVAL = 10;
// const unsigned long PRINT_INTERVAL = 50; // 20 Hz

// // Setpoint
// float setpoint_angle = 0.0;
// float measured_velocity = 0.0;
// float err_angle = 0.0;
// float err_rate = 0.0;

// /* ================= RS485 ================= */
// void preTransmission() { digitalWrite(DE_RE,HIGH); delayMicroseconds(10);}
// void postTransmission() { delayMicroseconds(10); digitalWrite(DE_RE,LOW); }

// /* ============== ANGLE WRAP ============== */
// float angleDifference(float target, float current) {
//   float diff = target - current;
//   if (diff > 180.0) diff -= 360.0;
//   else if (diff < -180.0) diff += 360.0;
//   return diff;
// }

// /* =========== MOVING AVERAGE ============ */
// float updateYawRateMA(float new_rate) {
//   yaw_rate_buffer[yaw_rate_idx] = new_rate;
//   yaw_rate_idx++;
//   if (yaw_rate_idx >= YAW_MA_WINDOW) { yaw_rate_idx = 0; yaw_rate_full = true; }
//   int count = yaw_rate_full ? YAW_MA_WINDOW : yaw_rate_idx;
//   float sum = 0.0;
//   for(int i=0;i<count;i++) sum += yaw_rate_buffer[i];
//   return sum/count;
// }

// /* =========== UPDATE COMPASS ============ */
// void updateCompass() {
//   uint8_t result = nodemod.readHoldingRegisters(0xDE,1);
//   if(result==nodemod.ku8MBSuccess) {
//     yaw_previous = yaw_current;
//     int16_t raw = nodemod.getResponseBuffer(0);
//     yaw_current = -raw/10.0f;
//     if(yaw_current<0) yaw_current +=360.0f;
//     if(yaw_current>=360) yaw_current -=360.0f;

//     unsigned long now = millis();
//     float dt = (now - last_compass_time)/1000.0f;
//     if(dt>0.001 && last_compass_time>0){
//       float delta_yaw = angleDifference(yaw_current, yaw_previous);
//       yaw_rate = delta_yaw/dt;
//       if(abs(yaw_rate)>500) yaw_rate = measured_velocity;
//       else {
//         yaw_rate_ma = updateYawRateMA(yaw_rate);
//         const float alpha = 0.3;
//         measured_velocity = alpha*yaw_rate_ma + (1.0-alpha)*measured_velocity;
//       }
//     }
//     last_compass_time = now;
//   }
// }

// /* ================= PID INNER LOOP ================= */
// struct PIDOutput { float p,i,d,total; };

// PIDOutput pid_rate_update(float sp, float pv) {
//   err_rate = sp - pv;
//   integral_rate += err_rate*LOOP_DT;
//   integral_rate = constrain(integral_rate,-50,50); // safer anti-windup

//   // derivative smoothing
//   static float last_derivative = 0;
//   float derivative = (err_rate - last_error_rate)/LOOP_DT;
//   const float d_alpha = 0.2; // smoothing factor
//   derivative = d_alpha*derivative + (1-d_alpha)*last_derivative;
//   last_derivative = derivative;

//   last_error_rate = err_rate;

//   PIDOutput out;
//   out.p = kp_rate*err_rate;
//   out.i = ki_rate*integral_rate;
//   out.d = kd_rate*derivative;
//   out.total = out.p + out.i + out.d;
//   return out;
// }

// /* =============== THRUSTER ================= */
// void applyYaw(int control) {
//   int pwm[4];
//   for(int i=0;i<4;i++){
//     float c = control;
//     if(i==1 || i==3) c = -control; // kanan dibalik
//     if(abs(c)<CONTROL_DEADZONE) pwm[i]=PWM_NEUTRAL;
//     else if(c>0) pwm[i]=DB_FORWARD[i]+c;
//     else pwm[i]=DB_REVERSE[i]+c;
//     pwm[i]=constrain(pwm[i],PWM_MIN,PWM_MAX);
//     thruster[i].writeMicroseconds(pwm[i]);
//     thruster_pwm[i]=pwm[i];
//   }
//   for(int i=4;i<8;i++){
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//     thruster_pwm[i]=PWM_NEUTRAL;
//   }
// }

// /* ============ SERIAL PARSER ============ */
// void parseSerial() {
//   if(!Serial.available()) return;
//   String cmd = Serial.readStringUntil('\n'); cmd.trim();

//   if(cmd=="stop") {
//     setpoint_angle=0; integral_rate=0; last_error_rate=0;
//     for(int i=0;i<NUM_THRUSTERS;i++) thruster[i].writeMicroseconds(PWM_NEUTRAL);
//     Serial.println("STOP_OK"); return;
//   }

//   if(cmd.startsWith("sp ")) setpoint_angle=cmd.substring(3).toFloat();
//   else if(cmd.startsWith("kp ")) kp_rate=cmd.substring(3).toFloat();
//   else if(cmd.startsWith("ki ")) ki_rate=cmd.substring(3).toFloat();
//   else if(cmd.startsWith("kd ")) kd_rate=cmd.substring(3).toFloat();

//   Serial.println("OK");
// }

// /* ================= SETUP ================= */
// void setup() {
//   Serial.begin(115200);
//   Serial7.begin(115200,SERIAL_8N1);
//   delay(1000);

//   pinMode(DE_RE,OUTPUT); digitalWrite(DE_RE,LOW);

//   nodemod.begin(0x50,Serial7);
//   nodemod.preTransmission(preTransmission);
//   nodemod.postTransmission(postTransmission);

//   for(int i=0;i<NUM_THRUSTERS;i++){
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   last_time = millis();
//   last_compass_time = millis();
//   last_print_time = millis();
// }

// /* ================= LOOP ================= */
// void loop() {
//   parseSerial();
//   unsigned long now = millis();

//   if(now - last_compass_time >= COMPASS_INTERVAL) updateCompass();

//   if(now - last_time >= LOOP_DT*1000){
//     last_time = now;

//     // OUTER LOOP: target yaw rate
//     err_angle = angleDifference(setpoint_angle, yaw_current);
//     float target_rate = kp_angle*err_angle;

//     // INNER LOOP: PID rate control
//     PIDOutput pid = pid_rate_update(target_rate, measured_velocity);
//     int pwm = PWM_NEUTRAL + pid.total;
//     pwm = constrain(pwm,PWM_MIN,PWM_MAX);

//     // Apply to thrusters
//     applyYaw(pwm);

//     // Print JSON
//     if(now - last_print_time >= PRINT_INTERVAL){
//       last_print_time = now;
//       Serial.print("{");
//       Serial.print("\"yaw\":"); Serial.print(yaw_current,1); Serial.print(",");
//       Serial.print("\"velocity\":"); Serial.print(measured_velocity,2); Serial.print(",");
//       Serial.print("\"setpoint\":"); Serial.print(setpoint_angle,2); Serial.print(",");
//       Serial.print("\"err_angle\":"); Serial.print(err_angle,2); Serial.print(",");
//       Serial.print("\"err_rate\":"); Serial.print(err_rate,2); Serial.print(",");
//       Serial.print("\"pwm\":"); Serial.print(pwm); Serial.print(",");
//       Serial.print("\"thrusters\":[");
//       for(int i=0;i<8;i++){ Serial.print(thruster_pwm[i]); if(i<7) Serial.print(","); }
//       Serial.println("]}");
//     }
//   }
// }