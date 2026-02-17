// #include <Servo.h>
// #include <REG.h>
// #include <wit_c_sdk.h>
// #include <stdint.h>
// #include <math.h>
// #undef TEMP
// #include <Wire.h>
// #include "MS5837.h"
// #define ACC_UPDATE 0x01

// // Removed micro-ROS includes and message headers; replaced with Serial JSON telemetry

// #include <ModbusMaster.h>

// #define DE_RE 20

// ModbusMaster nodemod;

// void preTransmission()
// {
//     digitalWrite(DE_RE, HIGH);
//     delayMicroseconds(50);
// }

// void postTransmission()
// {
//     delayMicroseconds(50);
//     digitalWrite(DE_RE, LOW);
// }

// // Variables untuk sensor / control (keaslian dipertahankan)
// float gyro_yaw_raw = 0.0;
// float compass_yaw_raw = 0.0;
// float gyro_rate = 0.0;
// float dt = 0.01;
// unsigned long last_time = 0;

// float yaw = 0.0, last_yaw = 0.0, delta_yaw = 0.0;
// float pitch = 0.0, last_pitch = 0.0, delta_pitch = 0.0;
// float roll = 0.0, last_roll = 0.0, delta_roll = 0.0;
// float depth = 0.0, last_depth = 0.0, delta_depth = 0.0;
// float set_point_yaw = 0, set_point_pitch = 0, set_point_roll = 0, set_point_depth = 0;
// float error_yaw = 0, error_pitch = 0, error_roll = 0, error_depth = 0;
// bool is_stable_roll = true, is_stable_pitch = true, is_stable_yaw = true, is_stable_depth = true;
// float thrust_dpr[4], thrust_ssy[4];
// float t_yaw = 0, camera_yaw = 0;
// int yawIndex = 0;
// float min_pwm = 1470.0, max_pwm = 1530.0; 
// float constrain_boost = 150.0;
// float pwm_thruster[10] = {1500.0, 1500.0, 1500.0, 1500.0, 1500.0, 1500.0, 1500.0, 1500.0, 1500.0, 1500.0};

// // PID coefficients
// float kp_yaw = 0, ki_yaw = 0, kd_yaw = 0;
// float kp_pitch = 1000, ki_pitch = 0, kd_pitch = 0;
// float kp_roll = 0, ki_roll = 0, kd_roll = 0;
// float kp_depth = 0, ki_depth = 0, kd_depth = 0;
// float kp_camera = 0, ki_camera = 0, kd_camera = 0;

// String class_name = "None";
// int camera_error = 0;
// String status = "pitch";

// byte pin_thruster[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
// Servo thruster[10];
// MS5837 sensor;

// static volatile char s_cDataUpdate = 0;
// const uint32_t c_uiBaud[8] = {0, 4800, 9600, 19200, 38400, 57600, 115200, 230400};
// float sqrt2 = sqrt(2);

// // Modified PID class to expose p/i/d terms
// class PID
// {
// public:
//     PID(float kp, float ki, float kd)
//         : kp(kp), ki(ki), kd(kd), integral(0), last_error(0), last_p(0), last_i(0), last_d(0) {}

//     float calculate(float error)
//     {
//         float d_error = (error - last_error) / max(dt, 1e-6f);

//         last_p = kp * error;
//         integral += ki * error * dt;
//         last_i = integral;
//         last_d = kd * d_error;

//         last_error = error;

//         return last_p + last_i + last_d;
//     }

//     float last_p;
//     float last_i;
//     float last_d;

// private:
//     float kp, ki, kd;
//     float integral;
//     float last_error;
// };

// // SSY and DPR controllers unchanged
// class SSYController
// {
// public:
//     float d;
//     SSYController(float distance) { d = distance; }
//     void control(float Fx, float Fy, float tau, float thrust[4])
//     {
//         float M[4][4] = {
//             {-0.5f / sqrt2, 0.5f / sqrt2, d / 4.0f, 0.25f},
//             {0.5f / sqrt2, 0.5f / sqrt2, -d / 4.0f, -0.25f},
//             {0.5f / sqrt2, 0.5f / sqrt2, -d / 4.0f, 0.25f},
//             {-0.5f / sqrt2, 0.5f / sqrt2, d / 4.0f, -0.25f}};
//         float F[4] = {Fx, Fy, 0, tau};
//         for (int i = 0; i < 4; i++)
//         {
//             thrust[i] = 0;
//             for (int j = 0; j < 4; j++)
//             {
//                 thrust[i] += M[i][j] * F[j];
//             }
//         }
//     }
// };

// class DPRController
// {
// public:
//     float Lx, Ly;
//     DPRController(float lx, float ly) : Lx(lx), Ly(ly) {}
//     void control(float control_depth, float control_pitch, float control_roll, float thrust[4])
//     {
//         float A[3][4] = {
//             {Ly, -Ly, Ly, -Ly},
//             {Lx, Lx, -Lx, -Lx},
//             {1, 1, 1, 1}};
//         float desired_control[3] = {control_depth, control_pitch, control_roll};
//         for (int i = 0; i < 4; i++)
//         {
//             thrust[i] = 0;
//             for (int j = 0; j < 3; j++)
//             {
//                 thrust[i] += A[j][i] * desired_control[j];
//             }
//         }
//     }
// };

// SSYController ssyController(1.0);
// DPRController dprController(0.5, 0.5);

// float calculate_heading_error(float current, float target)
// {
//   float diff = current - target;
//   if (diff > 180.0) diff -= 360.0;
//   else if (diff < -180.0) diff += 360.0;
//   return diff;
// }

// bool generate_is_stable(float thresh, float error)
// {
//     return (-thresh <= error) && (error <= thresh);
// }

// // Existing callbacks for modbus / sensor library still functional
// bool receive_status = false;
// void status_callback_dummy() {} // kept placeholder if needed

// static void SensorUartSend(uint8_t *p_data, uint32_t uiSize)
// {
//     Serial6.write(p_data, uiSize);
//     Serial6.flush();
// }

// static void Delayms(uint16_t ucMs)
// {
//     delay(ucMs);
// }

// static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum)
// {
//     for (uint32_t i = 0; i < uiRegNum; i++)
//     {
//         if (uiReg == AZ)
//         {
//             s_cDataUpdate |= ACC_UPDATE;
//         }
//         uiReg++;
//     }
// }

// static void AutoScanSensor(void)
// {
//     int iRetry;
//     for (size_t i = 0; i < sizeof(c_uiBaud) / sizeof(c_uiBaud[0]); i++)
//     {
//         Serial6.begin(115200);
//         Serial6.flush();
//         iRetry = 2;
//         s_cDataUpdate = 0;
//         do
//         {
//             WitReadReg(AX, 3);
//             delay(200);
//             while (Serial6.available())
//             {
//                 WitSerialDataIn(Serial6.read());
//             }
//             if (s_cDataUpdate != 0)
//             {
//                 Serial.print(c_uiBaud[i]);
//                 Serial.print(" baud find sensor\r\n\r\n");
//                 return;
//             }
//             iRetry--;
//         } while (iRetry);
//     }
//     Serial.print("Cannot find sensor\r\n");
// }

// // Telemetry: build JSON and send on Serial
// void sendTelemetry(PID &p_pid)
// {
//   // Compose JSON for yaw axis PID as example (extend as needed)
//   float total = p_pid.last_p + p_pid.last_i + p_pid.last_d;

//   Serial.print("{");

//   // status
//   Serial.print("\"status\":\""); Serial.print(status); Serial.print("\",");

//   // attitude
//   Serial.print("\"attitude\":{");
//   Serial.print("\"yaw\":"); Serial.print(yaw,3); Serial.print(",");
//   Serial.print("\"pitch\":"); Serial.print(pitch,3); Serial.print(",");
//   Serial.print("\"roll\":"); Serial.print(roll,3);
//   Serial.print("},");

//   // depth
//   Serial.print("\"depth\":"); Serial.print(depth,3); Serial.print(",");

//   // setpoint
//   Serial.print("\"setpoint\":{");
//   Serial.print("\"yaw\":"); Serial.print(set_point_yaw,3); Serial.print(",");
//   Serial.print("\"pitch\":"); Serial.print(set_point_pitch,3); Serial.print(",");
//   Serial.print("\"roll\":"); Serial.print(set_point_roll,3); Serial.print(",");
//   Serial.print("\"depth\":"); Serial.print(set_point_depth,3);
//   Serial.print("},");

//   // error
//   Serial.print("\"error\":{");
//   Serial.print("\"yaw\":"); Serial.print(error_yaw,3); Serial.print(",");
//   Serial.print("\"pitch\":"); Serial.print(error_pitch,3); Serial.print(",");
//   Serial.print("\"roll\":"); Serial.print(error_roll,3); Serial.print(",");
//   Serial.print("\"depth\":"); Serial.print(error_depth,3);
//   Serial.print("},");

//   // pid
//   Serial.print("\"pid\":{");

//   Serial.print("\"yaw\":{");
//   Serial.print("\"kp\":"); Serial.print(kp_yaw,6); Serial.print(",");
//   Serial.print("\"ki\":"); Serial.print(ki_yaw,6); Serial.print(",");
//   Serial.print("\"kd\":"); Serial.print(kd_yaw,6);
//   Serial.print("},");

//   Serial.print("\"pitch\":{");
//   Serial.print("\"kp\":"); Serial.print(kp_pitch,6); Serial.print(",");
//   Serial.print("\"ki\":"); Serial.print(ki_pitch,6); Serial.print(",");
//   Serial.print("\"kd\":"); Serial.print(kd_pitch,6);
//   Serial.print("},");

//   Serial.print("\"roll\":{");
//   Serial.print("\"kp\":"); Serial.print(kp_roll,6); Serial.print(",");
//   Serial.print("\"ki\":"); Serial.print(ki_roll,6); Serial.print(",");
//   Serial.print("\"kd\":"); Serial.print(kd_roll,6);
//   Serial.print("},");

//   Serial.print("\"depth\":{");
//   Serial.print("\"kp\":"); Serial.print(kp_depth,6); Serial.print(",");
//   Serial.print("\"ki\":"); Serial.print(ki_depth,6); Serial.print(",");
//   Serial.print("\"kd\":"); Serial.print(kd_depth,6);
//   Serial.print("}");

//   Serial.print("},");

//   // total
//   Serial.print("\"total\":"); Serial.print(total,6); Serial.print(",");

//   // thrusters
//   Serial.print("\"thrusters\":[");
//   for (int i = 0; i < 10; i++) {
//       Serial.print((int)pwm_thruster[i]);
//       if (i < 9) Serial.print(",");
//   }
//   Serial.print("]");

//   Serial.println("}");
// }

// /* ============ SERIAL PARSER ============ */
// void parseSerial()
// {
//     if (!Serial.available()) return;

//     String cmd = Serial.readStringUntil('\n');
//     cmd.trim();

//     // ===== STATUS COMMAND =====
//     if (cmd.startsWith("status "))
//     {
//         status = cmd.substring(7);
//         status.replace("\r", "");
//         status.replace("\n", "");
//         status.trim();

//         Serial.print("STATUS_SET: ");
//         Serial.println(status);
//     }

//     // ===== SETPOINT =====
//     else if (cmd.startsWith("sp_yaw "))
//         set_point_yaw = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("sp_depth "))
//         set_point_depth = cmd.substring(10).toFloat();
    
//     else if (cmd.startsWith("sp_pitch "))
//         set_point_pitch = cmd.substring(10).toFloat();
      
//     else if (cmd.startsWith("sp_roll "))
//         set_point_roll = cmd.substring(10).toFloat();

//     // ===== PID TUNING =====
//     else if (cmd.startsWith("kp_yaw "))
//         kp_yaw = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("ki_yaw "))
//         ki_yaw = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("kd_yaw "))
//         kd_yaw = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("kp_pitch "))
//         kp_pitch = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("ki_pitch "))
//         ki_pitch = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("kd_pitch "))
//         kd_pitch = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("kp_roll "))
//         kp_roll = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("ki_roll "))
//         ki_roll = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("kd_roll "))
//         kd_roll = cmd.substring(10).toFloat();
    
//     else if (cmd.startsWith("kp_depth "))
//         kp_depth = cmd.substring(10).toFloat();

//     else if (cmd.startsWith("ki_depth "))
//         ki_depth = cmd.substring(10).toFloat();
    
//     else if (cmd.startsWith("kd_depth "))
//         kd_depth = cmd.substring(10).toFloat();

//     else
//         Serial.println("UNKNOWN_CMD");

//     Serial.println("OK");
// }

// void setup()
// {
//     // Host telemetry serial at 115200
//     Serial.begin(115200);

//     // Initialize sensor communication
//     pinMode(DE_RE, OUTPUT);
//     digitalWrite(DE_RE, LOW); // RX mode
//     Serial7.begin(115200, SERIAL_8N1); // COMPASS / Modbus at 115200 per request

//     nodemod.begin(0x50, Serial7);
//     nodemod.preTransmission(preTransmission);
//     nodemod.postTransmission(postTransmission);

//     Serial6.begin(115200); // Pitch & Roll sensors
//     WitInit(WIT_PROTOCOL_NORMAL, 0x50);
//     WitSerialWriteRegister(SensorUartSend);
//     WitRegisterCallBack(SensorDataUpdata);
//     WitDelayMsRegister(Delayms);
//     AutoScanSensor();

//     for (int i = 0; i < 10; i++)
//     {
//         if (!thruster[i].attach(pin_thruster[i]))
//         {
//             Serial.printf("Failed to attach thruster %d\n", i);
//         }
//         thruster[i].writeMicroseconds(1500);
//     }

//     Wire.begin();
//     int attempts = 0;
//     while (!sensor.init() && attempts < 5)
//     {
//         Serial.println("Init failed! Retrying...");
//         delay(1000);
//         attempts++;
//     }
//     if (attempts >= 5)
//     {
//         Serial.println("Failed to initialize depth sensor after 5 attempts");
//     }
//     else
//     {
//         sensor.setModel(MS5837::MS5837_30BA);
//         sensor.setFluidDensity(997);
//         Serial.println("Depth sensor initialized successfully");
//     }

//     last_time = millis();
//     Serial.println("Setup completed (Serial JSON telemetry, 115200, target 100Hz)");
// }

// void run_control_loop()
// {
//     unsigned long current_time = millis();
//     dt = (current_time - last_time) / 1000.0f;
//     if (dt <= 0) dt = 0.01f;
//     last_time = current_time;

//     delta_depth = fabs(last_depth - depth);
//     delta_roll = fabs(last_roll - roll);
//     delta_pitch = fabs(last_pitch - pitch);
//     delta_yaw = fabs(last_yaw - yaw);

//     uint8_t result = nodemod.readHoldingRegisters(0xDE, 1);

//     if (result == nodemod.ku8MBSuccess)
//     {
//         int16_t raw = nodemod.getResponseBuffer(0);
//         yaw = raw / 10.0f;
//         yaw = -yaw;
//         if (yaw < 0) yaw += 360.0f;
//         if (yaw >= 360.0) yaw -= 360.0f;
//     }

//     while (Serial6.available())
//     {
//         WitSerialDataIn(Serial6.read());
//     }

//     if (s_cDataUpdate & ACC_UPDATE)
//     {
//         pitch = sReg[AY] / 32768.0f * 16.0f;
//         roll = sReg[AX] / 32768.0f * 16.0f;
//         s_cDataUpdate &= ~ACC_UPDATE;
//     }

//     sensor.read();
//     depth = sensor.depth();

//     if (fabs(depth) > 10) depth = last_depth;
//     if (delta_depth > 1) depth = last_depth;
//     if (delta_roll > 0.4) roll = last_roll;
//     if (delta_pitch > 0.3) pitch = last_pitch;

//     error_yaw = calculate_heading_error(yaw, set_point_yaw);
//     error_pitch = set_point_pitch - pitch;
//     error_roll = set_point_roll - roll;
//     error_depth = set_point_depth - depth;

//     is_stable_roll = generate_is_stable(0, error_roll);
//     is_stable_pitch = generate_is_stable(0, error_pitch);
//     is_stable_yaw = generate_is_stable(0, error_yaw);
//     is_stable_depth = generate_is_stable(0.05, error_depth);

//     error_roll = is_stable_roll ? 0 : error_roll;
//     error_pitch = is_stable_pitch ? 0 : error_pitch;
//     error_yaw = is_stable_yaw ? 0 : error_yaw;
//     error_depth = is_stable_depth ? 0 : error_depth;

//     PID pid_yaw(kp_yaw, ki_yaw, kd_yaw);
//     PID pid_roll(kp_roll, ki_roll, kd_roll);
//     PID pid_pitch(kp_pitch, ki_pitch, kd_pitch);
//     PID pid_depth(kp_depth, ki_depth, kd_depth);
//     PID pid_camera(kp_camera, ki_camera, kd_camera);

//     float yaw_out = pid_yaw.calculate(error_yaw);
//     float camera_out = pid_camera.calculate(camera_error);

//     t_yaw = -3 + ((yaw_out - (-500)) / (500 - (-500))) * (3 - (-3));
//     camera_yaw = -3 + ((camera_out - (-500)) / (500 - (-500))) * (3 - (-3));

//     // Control logic based on status
//     if (status == "stop") {
//         ssyController.control(0, 0, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(0), pid_pitch.calculate(0), pid_roll.calculate(0), thrust_dpr);
//     } 
//     else if (status == "all") {
//         ssyController.control(0, 0.5, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "all_boost") {
//         ssyController.control(0, 2, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "backward") {
//         ssyController.control(0, -2, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "all_slow") {
//         ssyController.control(0, 1, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "last") {
//         ssyController.control(0, 2, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "last_slow") {
//         ssyController.control(0, 1, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "pitch") {
//         ssyController.control(0, 0, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(0), pid_pitch.calculate(error_pitch), pid_roll.calculate(0), thrust_dpr);
//     }
//     else if (status == "roll") {
//         ssyController.control(0, 0, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(0), pid_pitch.calculate(0), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "yaw") {
//         ssyController.control(0, 0, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(0), pid_pitch.calculate(0), pid_roll.calculate(0), thrust_dpr);
//     }
//     else if (status == "depth") {
//         ssyController.control(0, 0, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(0), pid_roll.calculate(0), thrust_dpr);
//     }
//     else if (status == "dpr") {
//         ssyController.control(0, 0, 0, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "dpr_ssy") {
//         ssyController.control(0, 0, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "camera") {
//         ssyController.control(0, 1, camera_yaw, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "camera_sway") {
//         ssyController.control((camera_yaw * 0.5), 0, (camera_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "camera_yaw") {
//         ssyController.control(0, 0, (camera_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "camera_sway_forward") {
//         ssyController.control(-(camera_yaw * 0.5), 1, (t_yaw * 0.5), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "sway_right_forward") {
//         ssyController.control(-3, 1, (t_yaw + 2), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "sway_left_forward") {
//         ssyController.control(3, 2, (t_yaw - 2), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "sway_right") {
//         ssyController.control(-3, 0, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "sway_left") {
//         ssyController.control(3, 0.4, (t_yaw), thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "yaw_right") {
//         ssyController.control(0, 0, -0.3, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }
//     else if (status == "yaw_left") {
//         ssyController.control(0, 0, 0.3, thrust_ssy);
//         dprController.control(pid_depth.calculate(error_depth), pid_pitch.calculate(error_pitch), pid_roll.calculate(-error_roll), thrust_dpr);
//     }

//     pwm_thruster[0] = constrain(1500 - (thrust_ssy[1] * 500.0), min_pwm, max_pwm);
//     pwm_thruster[1] = constrain(1500 - (thrust_ssy[0] * 500.0), min_pwm, max_pwm);
//     pwm_thruster[2] = constrain(1500 - (thrust_ssy[3] * 500.0), min_pwm, max_pwm);
//     pwm_thruster[3] = constrain(1500 - (thrust_ssy[2] * 500.0), min_pwm, max_pwm);
//     pwm_thruster[4] = constrain(1500 - thrust_dpr[2], min_pwm, max_pwm); // +
//     pwm_thruster[5] = constrain(1500 - thrust_dpr[1], min_pwm, max_pwm);
//     pwm_thruster[6] = constrain(1500 + thrust_dpr[0], min_pwm, max_pwm);
//     pwm_thruster[7] = constrain(1500 + thrust_dpr[3], min_pwm, max_pwm); // -
//     pwm_thruster[8] = constrain(1500 - (thrust_ssy[1] * constrain_boost), (1500.0 - constrain_boost), (1500.0 + constrain_boost));
//     pwm_thruster[9] = constrain(1500 - (thrust_ssy[0] * constrain_boost), (1500.0 - constrain_boost), (1500.0 + constrain_boost));

//     for (int i = 0; i < 10; i++)
//     {
//         thruster[i].writeMicroseconds((int)pwm_thruster[i]);
//     }

//     // Save last sensor values for delta calculations
//     last_depth = depth;
//     last_roll = roll;
//     last_pitch = pitch;
//     last_yaw = yaw;

//     // Small delay handled by main loop timing
//     delay(1);
// }

// void loop()
// {
//     static unsigned long last_loop = 0;
//     const unsigned long interval_ms = 10; // 100 Hz

//     unsigned long now = millis();
//     if (now - last_loop >= interval_ms)
//     {
//         last_loop = now;
//         // run control & telemetry
//         run_control_loop();

//         // Create a PID instance only to fetch terms for telemetry (as used in control)
//         PID pid_yaw(kp_yaw, ki_yaw, kd_yaw);
//         PID pid_pitch(kp_pitch, ki_pitch, kd_pitch);
//         PID pid_roll(kp_roll, ki_roll, kd_roll);
//         PID pid_depth(kp_depth, ki_depth, kd_depth);

        
//         pid_yaw.calculate(error_yaw); // populate last_p/last_i/last_d for telemetry
//         sendTelemetry(pid_yaw);
//         pid_depth.calculate(error_depth); // populate last_p/last_i/last_d for telemetry
//         sendTelemetry(pid_depth);
//         pid_roll.calculate(error_roll); // populate last_p/last_i/last_d for telemetry
//         sendTelemetry(pid_roll);
//         pid_pitch.calculate(error_pitch); // populate last_p/last_i/last_d for telemetry
//         sendTelemetry(pid_pitch);
//     }

//     // Optional: handle incoming serial commands (not implemented here)
//     parseSerial();
// }