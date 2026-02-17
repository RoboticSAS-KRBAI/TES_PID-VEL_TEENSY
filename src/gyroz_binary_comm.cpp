// #include <Arduino.h>
// #include <Servo.h>

// #include <REG.h>
// #include <wit_c_sdk.h>

// /* ================= CONFIG ================= */
// #define NUM_THRUSTERS 8
// const int thruster_pin[NUM_THRUSTERS] = {0,1,2,3,4,5,6,7};

// const int PWM_NEUTRAL = 1500;
// const int PWM_MIN = 1250;
// const int PWM_MAX = 1750;

// #define IMU_SERIAL Serial6
// const float LOOP_DT = 0.02f; // 50 Hz

// /* ================= BINARY ================= */
// #define TX_HEADER 0xA55A
// #define RX_HEADER 0x5AA5

// struct TelemetryPacket {
//   uint16_t header;
//   uint32_t t_ms;
//   float yaw_rate;
//   uint16_t pwm_applied;
// } __attribute__((packed));

// struct CommandPacket {
//   uint16_t header;
//   int16_t pwm_yaw;
// } __attribute__((packed));

// /* ================= GLOBAL ================= */
// Servo thruster[NUM_THRUSTERS];

// volatile bool gyro_updated = false;
// float gyro_z = 0.0;
// float filtered_yaw = 0.0;

// /* Moving Average */
// #define MA_WIN 20
// float yaw_buf[MA_WIN];
// int yaw_idx = 0;
// bool yaw_full = false;

// unsigned long last_loop = 0;
// int pwm_cmd = PWM_NEUTRAL;

// /* ================= FILTER ================= */
// float updateMA(float v)
// {
//   yaw_buf[yaw_idx++] = v;
//   if (yaw_idx >= MA_WIN) {
//     yaw_idx = 0;
//     yaw_full = true;
//   }

//   int n = yaw_full ? MA_WIN : yaw_idx;
//   float sum = 0;
//   for (int i = 0; i < n; i++) sum += yaw_buf[i];
//   return sum / n;
// }

// /* ================= IMU ================= */
// void SensorDataUpdate(uint32_t reg, uint32_t num)
// {
//   for (uint32_t i = 0; i < num; i++) {
//     if (reg == GZ) {
//       gyro_z = sReg[GZ] / 32768.0f * 2000.0f; // deg/s
//       gyro_updated = true;
//     }
//     reg++;
//   }
// }

// void SensorUartSend(uint8_t *data, uint32_t len) {
//   IMU_SERIAL.write(data, len);
// }

// void DelayMs(uint16_t ms) { delay(ms); }

// /* ================= THRUSTER ================= */
// void applyYaw(int pwm)
// {
//   pwm = constrain(pwm, PWM_MIN, PWM_MAX);

//   thruster[0].writeMicroseconds(pwm);
//   thruster[2].writeMicroseconds(pwm);
//   thruster[1].writeMicroseconds(3000 - pwm);
//   thruster[3].writeMicroseconds(3000 - pwm);

//   for (int i = 4; i < 8; i++)
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
// }

// /* ================= SETUP ================= */
// void setup()
// {
//   Serial.begin(115200);
//   IMU_SERIAL.begin(115200);
//   delay(500);

//   WitInit(WIT_PROTOCOL_NORMAL, 0x50);
//   WitSerialWriteRegister(SensorUartSend);
//   WitRegisterCallBack(SensorDataUpdate);
//   WitDelayMsRegister(DelayMs);
//   WitSetContent(RSW_GYRO);
//   WitSetOutputRate(RRATE_100HZ);

//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   last_loop = millis();
// }

// /* ================= LOOP ================= */
// void loop()
// {
//   while (IMU_SERIAL.available())
//     WitSerialDataIn(IMU_SERIAL.read());

//   /* RECEIVE COMMAND */
//   if (Serial.available() >= sizeof(CommandPacket)) {
//     CommandPacket cmd;
//     Serial.readBytes((uint8_t*)&cmd, sizeof(cmd));
//     if (cmd.header == RX_HEADER) {
//       pwm_cmd = cmd.pwm_yaw;
//     }
//   }

//   unsigned long now = millis();
//   if (now - last_loop >= LOOP_DT * 1000) {
//     last_loop = now;

//     if (gyro_updated) {
//       gyro_updated = false;

//       float ma = updateMA(gyro_z);
//       const float alpha = 0.3f;
//       filtered_yaw = alpha * ma + (1 - alpha) * filtered_yaw;

//       applyYaw(pwm_cmd);

//       TelemetryPacket tx;
//       tx.header = TX_HEADER;
//       tx.t_ms = now;
//       tx.yaw_rate = filtered_yaw;
//       tx.pwm_applied = pwm_cmd;

//       Serial.write((uint8_t*)&tx, sizeof(tx));
//     }
//   }
// }
