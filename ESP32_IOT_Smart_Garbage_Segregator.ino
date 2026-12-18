#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL37VUE_S4l"
#define BLYNK_TEMPLATE_NAME "ultrasonic"
#define BLYNK_AUTH_TOKEN "BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

/* -------- PINS -------- */
#define IR_PIN     13
#define BUZZER     12
#define RAIN_PIN   35
#define SERVO_PIN  14

// Stepper ULN2003
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 33

// Ultrasonic BOX 1
#define TRIG1 5
#define ECHO1 18

// Ultrasonic BOX 2
#define TRIG2 17
#define ECHO2 16

char ssid[] = "WIFI_NAME";
char pass[] = "WIFI_PASSWORD";

BlynkTimer timer;
Servo flap;

bool atWet = false;
int currentPosition = 0;   // Track current degree (0 or 180)

/* -------- STEPPER CONTROL -------- */

void stepMotor(int a, int b, int c, int d) {
  digitalWrite(IN1, a);
  digitalWrite(IN2, b);
  digitalWrite(IN3, c);
  digitalWrite(IN4, d);
  delay(3);
}

// Rotate to specific degree (0 or 180)
// 8 step half-step sequence
int seq[8][4] = {
  {1,0,0,0},
  {1,1,0,0},
  {0,1,0,0},
  {0,1,1,0},
  {0,0,1,0},
  {0,0,1,1},
  {0,0,0,1},
  {1,0,0,1}
};

void rotateToDegree(int targetDegree) {

  if (currentPosition == targetDegree) return;

  int steps = 2048;   // 180 degree for 28BYJ-48 in half-step mode
  int dir = (targetDegree > currentPosition) ? 1 : -1;

  for (int i = 0; i < steps; i++) {

    static int stepIndex = 0;

    stepIndex += dir;

    if (stepIndex > 7) stepIndex = 0;
    if (stepIndex < 0) stepIndex = 7;

    digitalWrite(IN1, seq[stepIndex][0]);
    digitalWrite(IN2, seq[stepIndex][1]);
    digitalWrite(IN3, seq[stepIndex][2]);
    digitalWrite(IN4, seq[stepIndex][3]);

    delay(2);
  }

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  currentPosition = targetDegree;
}
/* -------- ULTRASONIC -------- */

int getDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 0;

  return duration * 0.034 / 2;
}

void readUltrasonic() {

  int d1 = getDistance(TRIG1, ECHO1);
  int d2 = getDistance(TRIG2, ECHO2);

  Blynk.virtualWrite(V0, d1);
  Blynk.virtualWrite(V1, d2);

  if (d1 > 0 && d1 < 10)
    Blynk.logEvent("box1_full", "Box 1 is Full");

  if (d2 > 0 && d2 < 10)
    Blynk.logEvent("box2_full", "Box 2 is Full");
}

/* -------- SETUP -------- */

void setup() {

  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);

  flap.attach(SERVO_PIN);
  flap.write(0);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, readUltrasonic);

  Serial.println("SYSTEM READY");
}

/* -------- LOOP -------- */

void loop() {

  Blynk.run();
  timer.run();

  if (digitalRead(IR_PIN) == LOW) {

    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);

    int rain = analogRead(RAIN_PIN);

    // -------- STEPPER DEGREE CONTROL --------

if (rain > 2000) {
  rotateToDegree(180);   // Wet
} else {
  rotateToDegree(0);     // Dry
}

    delay(500);

    // -------- SERVO ACTION --------

    flap.write(90);
    delay(1200);
    flap.write(0);

    delay(2000);
  }
}