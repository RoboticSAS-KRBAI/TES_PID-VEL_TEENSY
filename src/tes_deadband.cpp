// #include <Arduino.h>
// #include <Servo.h>

// /* ================= CONFIG ================= */
// #define NUM_THRUSTERS 8
// const int thruster_pin[NUM_THRUSTERS] = {0,1,2,3,4,5,6,7};

// #define TEST_THRUSTER 0   // GANTI 0..7
// #define PWM_NEUTRAL 1500
// #define PWM_MIN 1450
// #define PWM_MAX 1550
// #define PWM_STEP 2
// #define HOLD_MS 2000

// Servo thruster[NUM_THRUSTERS];

// /* ========== TELEMETRY ========== */
// struct DeadbandPacket {
//   uint32_t t_ms;
//   int16_t pwm;
// } __attribute__((packed));

// void sendTelemetry(int pwm)
// {
//   DeadbandPacket pkt;
//   pkt.t_ms = millis();
//   pkt.pwm  = pwm;
//   Serial.write((uint8_t*)&pkt, sizeof(pkt));
// }

// void setup()
// {
//   Serial.begin(115200);
//   delay(1000);

//   for (int i = 0; i < NUM_THRUSTERS; i++) {
//     thruster[i].attach(thruster_pin[i]);
//     thruster[i].writeMicroseconds(PWM_NEUTRAL);
//   }

//   delay(2000);
// }

// /* ================= LOOP ================= */
// void loop()
// {
//   int input = Serial.parseInt();

//   if(input == 1){
//     // ---------- REVERSE ----------
//     // for (int pwm = PWM_NEUTRAL; pwm >= PWM_MIN; pwm -= PWM_STEP) {\
//     //   Serial.println(pwm);
//     //   thruster[TEST_THRUSTER].writeMicroseconds(pwm);
//     //   // sendTelemetry(pwm);
//     //   delay(HOLD_MS);
//     // }

//     // thruster[TEST_THRUSTER].writeMicroseconds(PWM_NEUTRAL);
//     // delay(2000);

//     // ---------- FORWARD ----------
//     for (int pwm = PWM_NEUTRAL; pwm <= PWM_MAX; pwm += PWM_STEP) {
//       Serial.println(pwm);
//       thruster[TEST_THRUSTER].writeMicroseconds(pwm);
//       // sendTelemetry(pwm);
//       delay(HOLD_MS);
//     }

//     thruster[TEST_THRUSTER].writeMicroseconds(PWM_NEUTRAL);

//     // while (1); // STOP
//   }

//   input = 0;
//   // delay(2000);
//   // // ---------- REVERSE ----------
//   // for (int pwm = PWM_NEUTRAL; pwm >= PWM_MIN; pwm -= PWM_STEP) {\
//   //   Serial.println(pwm);
//   //   thruster[TEST_THRUSTER].writeMicroseconds(pwm);
//   //   // sendTelemetry(pwm);
//   //   delay(HOLD_MS);
//   // }

//   // thruster[TEST_THRUSTER].writeMicroseconds(PWM_NEUTRAL);
//   // delay(2000);

//   // // ---------- FORWARD ----------
//   // for (int pwm = PWM_NEUTRAL; pwm <= PWM_MAX; pwm += PWM_STEP) {
//   //   Serial.println(pwm);
//   //   thruster[TEST_THRUSTER].writeMicroseconds(pwm);
//   //   // sendTelemetry(pwm);
//   //   delay(HOLD_MS);
//   // }

//   // thruster[TEST_THRUSTER].writeMicroseconds(PWM_NEUTRAL);

//   // while (1); // STOP
// }
