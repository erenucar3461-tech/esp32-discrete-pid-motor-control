#include <Arduino.h>

// 1: Sadece ESP32 ile gercek zamanli motor modeli simulasyonu
// 0: Fiziksel enkoderli DC motor ve surucu baglantisi
#define HIL_SIMULATION_MODE 1

const int ENC_A_PIN = 34;
const int ENC_B_PIN = 35;
const int PWM_PIN   = 25;
const int IN1_PIN   = 26;
const int IN2_PIN   = 27;

const int PWM_FREQ = 20000;
const int PWM_RES  = 8;

const float Ts = 0.01f; // Ornekleme suresi: 10 ms (100 Hz)
float Kp = 1.8f;
float Ki = 6.5f;
float Kd = 0.04f;

float setpoint_rpm = 150.0f;
float measured_rpm = 0.0f;
float integral_sum = 0.0f;
float prev_error   = 0.0f;

volatile long encoder_ticks = 0;
const float PULSES_PER_REV = 360.0f;

unsigned long last_control_ms = 0;
unsigned long last_step_ms    = 0;

void IRAM_ATTR encoderISR() {
  if (digitalRead(ENC_B_PIN) == HIGH) {
    encoder_ticks = encoder_ticks + 1;
  } else {
    encoder_ticks = encoder_ticks - 1;
  }
}

void setup() {
  Serial.begin(115200);

#if !HIL_SIMULATION_MODE
  pinMode(ENC_A_PIN, INPUT_PULLUP);
  pinMode(ENC_B_PIN, INPUT_PULLUP);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);

  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);

  ledcAttach(PWM_PIN, PWM_FREQ, PWM_RES);
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), encoderISR, RISING);
#endif

  last_control_ms = millis();
  last_step_ms    = millis(); 
}

void loop() {
  unsigned long now = millis();

  if (now - last_step_ms >= 4000) {
    last_step_ms = now;
    setpoint_rpm = (setpoint_rpm < 200.0f) ? 250.0f : 120.0f;
  }

  if (now - last_control_ms >= (unsigned long)(Ts * 1000)) {
    last_control_ms = now;

#if HIL_SIMULATION_MODE
    static float sim_rpm = 0.0f;
    static float last_pwm = 0.0f;
    const float K_motor = 1.2f;
    const float tau = 0.25f;
    sim_rpm += (Ts / tau) * (K_motor * last_pwm - sim_rpm);
    measured_rpm = sim_rpm;
#else
    noInterrupts();
    long ticks = encoder_ticks;
    encoder_ticks = 0;
    interrupts();
    measured_rpm = (ticks / PULSES_PER_REV) * (60.0f / Ts);
#endif

    float error = setpoint_rpm - measured_rpm;

    integral_sum += error * Ts;
    integral_sum = constrain(integral_sum, -40.0f, 40.0f);

    float derivative = (error - prev_error) / Ts;
    prev_error = error;

    float control_signal = (Kp * error) + (Ki * integral_sum) + (Kd * derivative);
    int pwm_out = constrain((int)control_signal, 0, 255);

#if HIL_SIMULATION_MODE
    last_pwm = (float)pwm_out;
#else
    ledcWrite(PWM_PIN, pwm_out);
#endif

    Serial.print("Setpoint_RPM:");
    Serial.print(setpoint_rpm);
    Serial.print(",Measured_RPM:");
    Serial.print(measured_rpm);
    Serial.print(",PWM_Output:");
    Serial.println(pwm_out);
  }
}