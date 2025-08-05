#include <HTTPClient.h>

#define BLYNK_TEMPLATE_ID "TMPL61MMZh6jE"
#define BLYNK_TEMPLATE_NAME "Smart Dustbin"
#define BLYNK_AUTH_TOKEN "FpLS3hpabvZ6P49vkFMlajFdauFFm_0i"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "RAISUL";
char pass[] = "RAISUL256";

BlynkTimer timer;
Servo servo;

// Ultrasonic for lid
#define trigPinLid 25
#define echoPinLid 26

// Ultrasonic for bin level
#define trigPinBin 33
#define echoPinBin 32

// LED & Buzzer pins
#define redLED 12
#define greenLED 14
#define buzzer 27

bool autoOpen = false;
bool manualOpen = false;
unsigned long lastBuzzerTime = 0;

void setup() {
  Blynk.begin(auth, ssid, pass);

  // Servo
  servo.attach(13);
  servo.write(0);
  autoOpen = false;

  // Sensors
  pinMode(trigPinLid, OUTPUT);
  pinMode(echoPinLid, INPUT);
  pinMode(trigPinBin, OUTPUT);
  pinMode(echoPinBin, INPUT);

  // LED & Buzzer
  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  digitalWrite(redLED, LOW);
  digitalWrite(greenLED, HIGH);
  digitalWrite(buzzer, LOW);

  // Run sensor every second
  timer.setInterval(1000L, readSensors);
}

void loop() {
  Blynk.run();
  timer.run();
}

int getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  return duration * 0.034 / 2;
}

void sendToMongo(int bL, bool aO, bool mO) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin("https://smart-dustbin-two.vercel.app/api/store");  // server's URL
    http.addHeader("Content-Type", "application/json");

    String json = "{\"binLevel\":" + String(bL) + ",\"autoOpen\":" + String(aO ? "true" : "false") + ",\"manualOpen\":" + String(mO ? "true" : "false") + "}";

    int httpResponseCode = http.POST(json);

    if (httpResponseCode > 0) {
      Serial.println("Data sent to MongoDB successfully.");
    } else {
      Serial.print("Failed to send data. HTTP response code: ");
      Serial.println(httpResponseCode);
    }

    http.end();
  }
}

void readSensors() {
  int personDistance = getDistance(trigPinLid, echoPinLid);
  delay(50);
  int binDistance = getDistance(trigPinBin, echoPinBin);

  int binLevel = map(binDistance, 16, 3, 0, 100);
  binLevel = constrain(binLevel, 0, 100);

  // Send bin level to Blynk
  Blynk.virtualWrite(V0, binLevel);

  // LED indicator
  if (binLevel > 80) {
    digitalWrite(redLED, HIGH);
    digitalWrite(greenLED, LOW);

    // Buzzer logic
    if (millis() - lastBuzzerTime >= 5000) {
      digitalWrite(buzzer, HIGH);
      delay(300);
      digitalWrite(buzzer, LOW);
      lastBuzzerTime = millis();
    }
  } else {
    digitalWrite(redLED, LOW);
    digitalWrite(greenLED, HIGH);
    digitalWrite(buzzer, LOW);
  }

  // Automatic lid control
  if (!manualOpen) {
    if (personDistance > 0 && personDistance <= 10) {
      servo.write(150);
      Blynk.virtualWrite(V1, 1);
      autoOpen = true;
      delay(2000);
    } else {
      servo.write(0);
      Blynk.virtualWrite(V1, 0);
      autoOpen = false;
    }
  }

  sendToMongo(binLevel, autoOpen, manualOpen);
}

// Manual control from Blynk (V1)
BLYNK_WRITE(V1) {
  int value = param.asInt();
  if (value == 1) {
    servo.write(150);
    manualOpen = true;
    Blynk.virtualWrite(V1, 1);
  } else {
    servo.write(0);
    manualOpen = false;
    Blynk.virtualWrite(V1, 0);
  }
}
