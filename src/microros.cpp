// #include <Arduino.h>
// #include <Servo.h>
// #include <ModbusMaster.h>
// #include <micro_ros_platformio.h>
// #include <rcl/rcl.h>
// #include <rclc/rclc.h>
// #include <rclc/executor.h>

// // Custom message (Sesuai dengan header yang di-include)
// #include <auv_interfaces/msg/pid_vel.h>

// // =============================================
// //  KONFIGURASI - EDIT DI SINI, UPLOAD ULANG
// // =============================================
// constexpr bool PID_ENABLED = true;
// constexpr float SETPOINT = 30.0f;
// constexpr float KP = 0.8f;
// constexpr float KI = 0.0f;
// constexpr float KD = 0.1f;
// constexpr float DEADBAND = 3.0f;
// constexpr float INTEGRAL_MIN = -10.0f;
// constexpr float INTEGRAL_MAX =  10.0f;
// constexpr float CONTROL_MIN = -3.0f;
// constexpr float CONTROL_MAX =  3.0f;
// constexpr int   PWM_NEUTRAL = 1500;
// constexpr int   PWM_MIN     = 1100;
// constexpr int   PWM_MAX     = 1900;
// constexpr float PWM_SCALE   = 22.0f;
// constexpr float         LOOP_DT             = 0.02f;   
// constexpr unsigned long COMPASS_INTERVAL_MS = 20;
// constexpr unsigned long PUBLISH_INTERVAL_MS = 100;      

// // =============================================
// //  HARDWARE
// // =============================================
// #define NUM_THRUSTERS 8
// static const int thruster_pin[NUM_THRUSTERS] = {0,1,2,3,4,5,6,7};
// #define DE_RE 20

// Servo thruster[NUM_THRUSTERS];
// ModbusMaster nodemod;

// // =============================================
// //  PID STATE
// // =============================================
// static float integral   = 0.0f;
// static float last_error = 0.0f;

// // =============================================
// //  COMPASS / YAW STATE
// // =============================================
// static float yaw_current      = 0.0f;
// static float yaw_previous     = 0.0f;
// static float measured_velocity = 0.0f;

// static unsigned long last_time         = 0;
// static unsigned long last_compass_time = 0;
// static unsigned long last_publish_time = 0;

// // =============================================
// //  MICRO-ROS
// // =============================================
// static rcl_publisher_t publisher;
// static auv_interfaces__msg__PIDVel msg;
// static rclc_support_t support;
// static rcl_allocator_t allocator;
// static rcl_node_t node;

// // =============================================
// //  RS485 CALLBACKS
// // =============================================
// void preTransmission() {
//   digitalWrite(DE_RE, HIGH);
//   delayMicroseconds(50);
// }

// void postTransmission() {
//   delayMicroseconds(50);
//   digitalWrite(DE_RE, LOW);
// }

// // =============================================
// //  ANGLE HELPER
// // =============================================
// float angleDifference(float current, float previous) {
//   float diff = current - previous;
//   if (diff > 180.0f)  diff -= 360.0f;
//   if (diff < -180.0f) diff += 360.0f;
//   return diff;
// }

// // =============================================
// //  COMPASS UPDATE
// // =============================================
// void updateCompass() {
//   uint8_t result = nodemod.readHoldingRegisters(0xDE, 1);
//   if (result != nodemod.ku8MBSuccess) return;

//   int16_t raw = nodemod.getResponseBuffer(0);
//   yaw_previous = yaw_current;

//   yaw_current = -(raw / 10.0f);
//   if (yaw_current < 0.0f)    yaw_current += 360.0f;
//   if (yaw_current >= 360.0f) yaw_current -= 360.0f;

//   unsigned long now = millis();
//   float dt = (now - last_compass_time) / 1000.0f;

//   if (dt > 0.001f && last_compass_time > 0) {
//     float delta_yaw = angleDifference(yaw_current, yaw_previous);
//     float yaw_rate  = delta_yaw / dt;

//     if (fabsf(yaw_rate) <= 500.0f) {
//       const float alpha = 0.3f;
//       measured_velocity = alpha * yaw_rate + (1.0f - alpha) * measured_velocity;
//     }
//   }

//   last_compass_time = now;
// }

// // =============================================
// //  PID
// // =============================================
// struct PIDResult {
//   float p, i, d, total;
// };

// PIDResult pidUpdate(float sp, float pv, int pwm_out) {
//   float err = sp - pv;
//   if (fabsf(err) < DEADBAND) err = 0.0f;
//   if (pwm_out > PWM_MIN && pwm_out < PWM_MAX) {
//     integral += err * LOOP_DT;
//   }
//   integral = constrain(integral, INTEGRAL_MIN, INTEGRAL_MAX);
//   float derivative = (err - last_error) / LOOP_DT;
//   last_error = err;
//   PIDResult r;
//   r.p     = KP * err;
//   r.i     = KI * integral;
//   r.d     = KD * derivative;
//   r.total = r.p + r.i + r.d;
//   return r;
// }

// // =============================================
// //  THRUSTER
// // =============================================
// void applyYaw(int pwm) {
//   thruster[0].writeMicroseconds(pwm);
//   thruster[2].writeMicroseconds(pwm);
//   thruster[1].writeMicroseconds(3000 - pwm);
//   thruster[3].writeMicroseconds(3000 - pwm);
//   for (int i = 4; i < NUM_THRUSTERS; i++) {
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }
// }

// // =============================================
// //  PUBLISH
// // =============================================
// void publishPIDVel(const PIDResult& pid, float control, int pwm) {
//   msg.timestamp         = millis() / 1000.0f;
//   msg.setpoint          = SETPOINT;
//   msg.measured_velocity = measured_velocity;
//   msg.error             = SETPOINT - measured_velocity;
//   msg.p_term            = pid.p;
//   msg.i_term            = pid.i;
//   msg.d_term            = pid.d;
//   msg.control_output    = control;
//   msg.pwm_output        = (int16_t)pwm;
//   msg.yaw               = yaw_current;
//   msg.kp                = KP;
//   msg.ki                = KI;
//   msg.kd                = KD;

//   // Menambahkan casting void untuk menghilangkan warning unused result
//   (void) rcl_publish(&publisher, &msg, NULL);
// }

// // =============================================
// //  SETUP
// // =============================================
// void setup() {
//   Serial7.begin(9600, SERIAL_8N1);
//   delay(1000);

//   pinMode(DE_RE, OUTPUT);
//   digitalWrite(DE_RE, LOW);
//   nodemod.begin(0x00, Serial7);
//   nodemod.preTransmission(preTransmission);
//   nodemod.postTransmission(postTransmission);

//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   // FIX 1: Gunakan fungsi transport yang spesifik untuk Serial
//   set_microros_serial_transports(Serial);

//   allocator = rcl_get_default_allocator();
//   rclc_support_init(&support, 0, NULL, &allocator);
//   rclc_node_init_default(&node, "pid_vel_node", "", &support);

//   // FIX 2: Ganti 'your_package' menjadi 'auv_interfaces'
//   rclc_publisher_init_default(
//     &publisher,
//     &node,
//     ROSIDL_GET_MSG_TYPE_SUPPORT(auv_interfaces, msg, PIDVel),
//     "pid_vel");

//   last_time         = millis();
//   last_compass_time = millis();
//   last_publish_time = millis();
// }

// // =============================================
// //  LOOP
// // =============================================
// void loop() {
//   unsigned long now = millis();

//   if ((now - last_compass_time) >= COMPASS_INTERVAL_MS) {
//     updateCompass();
//   }

//   if ((now - last_time) >= (unsigned long)(LOOP_DT * 1000)) {
//     last_time = now;
//     int pwm;
//     PIDResult pid = {0, 0, 0, 0};
//     float control = 0.0f;

//     if (PID_ENABLED) {
//       pid     = pidUpdate(SETPOINT, measured_velocity, PWM_NEUTRAL);
//       control = constrain(pid.total, CONTROL_MIN, CONTROL_MAX);
//       pwm     = PWM_NEUTRAL + (int)(control * PWM_SCALE);
//       pwm     = constrain(pwm, PWM_MIN, PWM_MAX);
//     } else {
//       pwm = PWM_NEUTRAL;
//     }

//     applyYaw(pwm);

//     if ((now - last_publish_time) >= PUBLISH_INTERVAL_MS) {
//       last_publish_time = now;
//       publishPIDVel(pid, control, pwm);
//     }
//   }
// }