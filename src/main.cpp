/*#include <WiFi.h>
#include <WiFiManager.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "config.h"
// ===================== KONFIGURACJA =====================
#define FIREBASE_HOST "https://iot-project-f8a24-default-rtdb.europe-west1.firebasedatabase.app"
#define FIREBASE_API_KEY "AIzaSyB0CTBFckOmEo5eonwpzLxwvDWbfLoIFio"
#define DATABASE_URL "iot-project-f8a24-default-rtdb.europe-west1.firebasedatabase.app"
// ===================== GPIO =====================
const int gpio1Pin = 2;
const int gpio2Pin = 4;

// ===================== Firebase =====================
FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool gpio1State = false;
bool gpio2State = false;

// ===================== Callback =====================
void streamCallback(FirebaseStream data) {
  Serial.println("\n🔔 === ZMIANA ===");
  Serial.print("Ścieżka: ");
  Serial.println(data.dataPath());
  Serial.print("Dane: ");
  Serial.println(data.payload());
  
  String path = data.dataPath();
  
  if (path == "/gpio1") {
    gpio1State = data.boolData();
    digitalWrite(gpio1Pin, gpio1State);
    Serial.print("✅ GPIO1 -> ");
    Serial.println(gpio1State ? "HIGH" : "LOW");
  }
  else if (path == "/gpio2") {
    gpio2State = data.boolData();
    digitalWrite(gpio2Pin, gpio2State);
    Serial.print("✅ GPIO2 -> ");
    Serial.println(gpio2State ? "HIGH" : "LOW");
  }
  else if (path == "/") {
    FirebaseJson json = data.to<FirebaseJson>();
    FirebaseJsonData result;
    
    if (json.get(result, "gpio1")) {
      gpio1State = result.boolValue;
      digitalWrite(gpio1Pin, gpio1State);
      Serial.print("✅ GPIO1 -> ");
      Serial.println(gpio1State ? "HIGH" : "LOW");
    }
    if (json.get(result, "gpio2")) {
      gpio2State = result.boolValue;
      digitalWrite(gpio2Pin, gpio2State);
      Serial.print("✅ GPIO2 -> ");
      Serial.println(gpio2State ? "HIGH" : "LOW");
    }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⚠️ Stream timeout");
  }
}

// ===================== Setup =====================
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n╔═══════════════════════════════╗");
  Serial.println("║    MAGIC LAMP v2.0            ║");
  Serial.println("╚═══════════════════════════════╝\n");
  
  // GPIO
  pinMode(gpio1Pin, OUTPUT);
  pinMode(gpio2Pin, OUTPUT);
  digitalWrite(gpio1Pin, LOW);
  digitalWrite(gpio2Pin, LOW);
  Serial.println("✅ GPIO");
  
  // WiFi
  Serial.println("\n--- WiFi ---");
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);
  
  if(!wm.autoConnect("MagicLampAP", "12345678")) {
    Serial.println("❌ WiFi - restart");
    delay(3000);
    ESP.restart();
  }
  
  Serial.print("✅ WiFi: ");
  Serial.println(WiFi.localIP());
  
  // Firebase
  Serial.println("\n--- Firebase ---");
  
  // Konfiguracja
  config.api_key = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL;  // BEZ https://
  
  // Wyłącz SSL cert (test)
  config.cert.data = NULL;
  
  // Sign up
  Serial.println("Rejestracja...");
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✅ Sign up OK");
  } else {
    Serial.print("❌ Sign up błąd: ");
    Serial.println(config.signer.signupError.message.c_str());
  }
  
  // Token callback
  config.token_status_callback = tokenStatusCallback;
  
  // Start
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("Czekam na gotowość...");
  
  unsigned long start = millis();
  while (!Firebase.ready() && millis() - start < 30000) {
    delay(100);
  }
  
  if (Firebase.ready()) {
    Serial.println("\n✅✅✅ FIREBASE OK! ✅✅✅\n");
    
    // Test zapisu
    Serial.println("Test zapisu...");
    if (Firebase.RTDB.setInt(&fbdo, "test/timestamp", millis())) {
      Serial.println("✅ Zapis OK");
    } else {
      Serial.print("❌ Zapis błąd: ");
      Serial.println(fbdo.errorReason());
    }
    
    // Odczyt GPIO
    Serial.println("\n--- Odczyt GPIO ---");
    if (Firebase.RTDB.getBool(&fbdo, "device1/gpio1")) {
      gpio1State = fbdo.boolData();
      digitalWrite(gpio1Pin, gpio1State);
      Serial.print("GPIO1: ");
      Serial.println(gpio1State ? "HIGH" : "LOW");
    } else {
      Serial.println("GPIO1: ustawiam false");
      Firebase.RTDB.setBool(&fbdo, "device1/gpio1", false);
    }
    
    if (Firebase.RTDB.getBool(&fbdo, "device1/gpio2")) {
      gpio2State = fbdo.boolData();
      digitalWrite(gpio2Pin, gpio2State);
      Serial.print("GPIO2: ");
      Serial.println(gpio2State ? "HIGH" : "LOW");
    } else {
      Serial.println("GPIO2: ustawiam false");
      Firebase.RTDB.setBool(&fbdo, "device1/gpio2", false);
    }
    
    // Stream
    Serial.println("\n--- Stream ---");
    if (Firebase.RTDB.beginStream(&stream, "device1")) {
      Serial.println("✅ Stream ON");
      Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    } else {
      Serial.print("❌ Stream: ");
      Serial.println(stream.errorReason());
    }
    
  } else {
    Serial.println("\n❌ FIREBASE FAIL");
    
    // Diagnostyka
    Serial.println("\n📋 Diagnostyka:");
    Serial.print("API Key: ");
    Serial.println(FIREBASE_API_KEY);
    Serial.print("Database: ");
    Serial.println(DATABASE_URL);
    Serial.print("Error msg: ");
    Serial.println(config.signer.tokens.error.message.c_str());
    
    Serial.println("\n🔧 CO SPRAWDZIĆ:");
    Serial.println("1. Czy Realtime Database jest UTWORZONA?");
    Serial.println("   (Firebase Console → Realtime Database → Create Database)");
    Serial.println("2. Reguły: { \"rules\": { \".read\": true, \".write\": true } }");
    Serial.println("3. API Key z WEB APP (nie Android/iOS)");
  }
  
  Serial.println("\n╔═══════════════════════════════╗");
  Serial.println("║         READY                 ║");
  Serial.println("╚═══════════════════════════════╝\n");
}

// ===================== Loop =====================
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi lost");
    ESP.restart();
  }
  delay(100);
}
*/

/*
#include <WiFi.h>
#include <Firebase_ESP_Client.h>

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ===================== WIFI =====================
#define WIFI_SSID "Livebox-49E8"
#define WIFI_PASSWORD "20C5487147E40CF90637C9A163"

// ===================== FIREBASE =====================
#define FIREBASE_API_KEY "AIzaSyB0CTBFckOmEo5eonwpzLxwvDWbfLoIFio"
#define DATABASE_URL "iot-project-f8a24-default-rtdb.europe-west1.firebasedatabase.app"

// ===================== GPIO =====================
const int gpio1Pin = 2;
const int gpio2Pin = 4;

// ===================== FIREBASE OBIEKTY =====================
FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ===================== STANY =====================
bool gpio1State = false;
bool gpio2State = false;

// ===================== STREAM CALLBACK =====================
void streamCallback(FirebaseStream data) {
  Serial.println("\n🔔 === ZMIANA DANYCH ===");
  Serial.print("Ścieżka: ");
  Serial.println(data.dataPath());
  Serial.print("Payload: ");
  Serial.println(data.payload());

  String path = data.dataPath();

  if (path == "/gpio1") {
    gpio1State = data.boolData();
    digitalWrite(gpio1Pin, gpio1State);
    Serial.println(gpio1State ? "GPIO1 -> HIGH" : "GPIO1 -> LOW");
  }
  else if (path == "/gpio2") {
    gpio2State = data.boolData();
    digitalWrite(gpio2Pin, gpio2State);
    Serial.println(gpio2State ? "GPIO2 -> HIGH" : "GPIO2 -> LOW");
  }
  else if (path == "/") {
    FirebaseJson json = data.to<FirebaseJson>();
    FirebaseJsonData result;

    if (json.get(result, "gpio1")) {
      gpio1State = result.boolValue;
      digitalWrite(gpio1Pin, gpio1State);
    }
    if (json.get(result, "gpio2")) {
      gpio2State = result.boolValue;
      digitalWrite(gpio2Pin, gpio2State);
    }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⚠️ Stream timeout – próba ponownego połączenia");
  }
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=== MAGIC LAMP (WiFi NA SZTYWNO) ===");

  // GPIO
  pinMode(gpio1Pin, OUTPUT);
  pinMode(gpio2Pin, OUTPUT);
  digitalWrite(gpio1Pin, LOW);
  digitalWrite(gpio2Pin, LOW);

  // ===================== WIFI =====================
  Serial.print("📡 Łączenie z WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - startAttempt > 20000) {
      Serial.println("\n❌ WiFi FAIL – restart");
      ESP.restart();
    }
  }

  Serial.println("\n✅ WiFi OK");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // ===================== FIREBASE =====================
  Serial.println("\n🔥 Firebase init");

  config.api_key = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL;

  // testowo bez certyfikatu
  config.cert.data = NULL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✅ Firebase signUp OK");
  } else {
    Serial.print("❌ signUp error: ");
    Serial.println(config.signer.signupError.message.c_str());
  }

  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // czekaj aż Firebase będzie gotowe
  unsigned long start = millis();
  while (!Firebase.ready() && millis() - start < 30000) {
    delay(100);
  }

  if (!Firebase.ready()) {
    Serial.println("❌ Firebase NOT READY");
    ESP.restart();
  }

  Serial.println("✅ Firebase READY");

  // ===================== ODCZYT STANU STARTOWEGO =====================
  if (Firebase.RTDB.getBool(&fbdo, "device1/gpio1")) {
    gpio1State = fbdo.boolData();
    digitalWrite(gpio1Pin, gpio1State);
  } else {
    Firebase.RTDB.setBool(&fbdo, "device1/gpio1", false);
  }

  if (Firebase.RTDB.getBool(&fbdo, "device1/gpio2")) {
    gpio2State = fbdo.boolData();
    digitalWrite(gpio2Pin, gpio2State);
  } else {
    Firebase.RTDB.setBool(&fbdo, "device1/gpio2", false);
  }

  // ===================== STREAM =====================
  if (Firebase.RTDB.beginStream(&stream, "device1")) {
    Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    Serial.println("📶 Stream ON");
  } else {
    Serial.print("❌ Stream error: ");
    Serial.println(stream.errorReason());
  }

  Serial.println("\n=== SYSTEM GOTOWY ===");
}

// ===================== LOOP =====================
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi lost – restart");
    ESP.restart();
  }
  delay(100);
}
*/


/* Poprawiony, bardziej odporny kod Firebase stream + polling fallback
   Przeznaczenie: ESP32; struktura RTDB zgodna z Twoim JSON-em w rozmowie:
   /devices/robot-1/leds/2/state, /devices/robot-1/motors/left/state itd.
*/

/*
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "config.h"
// ================== KONFIGURACJA ==================


#define DEVICE_ID "robot-2"

// ================== PINY ==================
const int ledFrontPin = 2;
const int ledBackPin = 13;

const int leftMotorForward = 23;
const int leftMotorBackward = 19;
const int rightMotorForward = 18;
const int rightMotorBackward = 5;

// ================== FIREBASE ==================
FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

String basePath = "/devices/" + String(DEVICE_ID);

// ================== STANY LOKALNE ==================
bool ledFrontState = false;
bool ledBackState = false;
String leftMotorState = "stop";
String rightMotorState = "stop";

// Polling fallback
unsigned long lastPoll = 0;
const unsigned long pollInterval = 3000; // co 3s

// ================== FUNKCJE ==================
void setLED(int pin, bool state, const String &name) {
  digitalWrite(pin, state ? HIGH : LOW);
  Serial.printf("💡 %s -> %s (pin %d)\n", name.c_str(), state ? "ON" : "OFF", pin);
}

void setMotor(const String &motor, const String &state) {
  Serial.printf("🚗 Silnik %s -> %s\n", motor.c_str(), state.c_str());

  if (motor == "left") {
    if (state == "forward") {
      digitalWrite(leftMotorForward, HIGH);
      digitalWrite(leftMotorBackward, LOW);
    } else if (state == "backward") {
      digitalWrite(leftMotorForward, LOW);
      digitalWrite(leftMotorBackward, HIGH);
    } else {
      digitalWrite(leftMotorForward, LOW);
      digitalWrite(leftMotorBackward, LOW);
    }
  } else if (motor == "right") {
    if (state == "forward") {
      digitalWrite(rightMotorForward, HIGH);
      digitalWrite(rightMotorBackward, LOW);
    } else if (state == "backward") {
      digitalWrite(rightMotorForward, LOW);
      digitalWrite(rightMotorBackward, HIGH);
    } else {
      digitalWrite(rightMotorForward, LOW);
      digitalWrite(rightMotorBackward, LOW);
    }
  }
}

// Parsowanie JSON i ustawienie stanów LED i silników
void applyStatesFromJson(FirebaseJson &json) {
  FirebaseJsonData result;

  // LED 2
  if (json.get(result, "leds/2/state")) {
    bool s = result.boolValue;
    ledFrontState = s;
    setLED(ledFrontPin, s, "LED przedni");
  }

  // LED 13
  if (json.get(result, "leds/13/state")) {
    bool s = result.boolValue;
    ledBackState = s;
    setLED(ledBackPin, s, "LED tylny");
  }

  // Motors left
  if (json.get(result, "motors/left/state")) {
    String s = result.stringValue;
    s.replace("\"", ""); // usuń ewentualne cudzysłowy
    leftMotorState = s;
    setMotor("left", s);
  }

  // Motors right
  if (json.get(result, "motors/right/state")) {
    String s = result.stringValue;
    s.replace("\"", ""); // usuń ewentualne cudzysłowy
    rightMotorState = s;
    setMotor("right", s);
  }
}

// ================== STREAM CALLBACK ==================
void streamCallback(FirebaseStream data) {
  Serial.println("\n🔔 === FIREBASE STREAM CALLBACK ===");
  Serial.print("dataPath: ");
  Serial.println(data.dataPath());
  Serial.print("payload: ");
  Serial.println(data.payload());
  Serial.print("dataType: ");
  Serial.println(data.dataType());

  // Jeśli payload to JSON -> parsujemy i ustawiamy stany
  if (data.dataType() == "json" || data.payload().startsWith("{")) {
    FirebaseJson json = data.to<FirebaseJson>();
    applyStatesFromJson(json);
    return;
  }

  // Jeśli prosty typ (bool/string) i path wskazuje pole state
  String path = data.dataPath();
  if (path.endsWith("/state")) {
    if (path.startsWith("/leds/")) {
      bool s = data.boolData();
      int pin = path.substring(6, path.lastIndexOf("/")).toInt();
      setLED(pin, s, "LED pin " + String(pin));
      if (pin == 2) ledFrontState = s;
      if (pin == 13) ledBackState = s;
    } else if (path.startsWith("/motors/")) {
      String side = path.substring(8, path.lastIndexOf("/"));
      String s = data.stringData();
      s.replace("\"", "");
      setMotor(side, s);
      if (side == "left") leftMotorState = s;
      if (side == "right") rightMotorState = s;
    }
  }

  Serial.println("==============================\n");
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⏱️ Stream timeout - reconnecting...");
  }
}

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== ESP32 ROBOT - START ===");
  Serial.printf("Device ID: %s\n", DEVICE_ID);

  // Konfiguracja pinów
  pinMode(ledFrontPin, OUTPUT);
  pinMode(ledBackPin, OUTPUT);
  pinMode(leftMotorForward, OUTPUT);
  pinMode(leftMotorBackward, OUTPUT);
  pinMode(rightMotorForward, OUTPUT);
  pinMode(rightMotorBackward, OUTPUT);

  // Wyłącz wszystko
  digitalWrite(ledFrontPin, LOW);
  digitalWrite(ledBackPin, LOW);
  digitalWrite(leftMotorForward, LOW);
  digitalWrite(leftMotorBackward, LOW);
  digitalWrite(rightMotorForward, LOW);
  digitalWrite(rightMotorBackward, LOW);

  // WiFi
  Serial.printf("Łączenie z WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    Serial.print(".");
    delay(500);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n❌ Nie udało się połączyć z WiFi");
    return;
  }
  Serial.println("\n✅ WiFi połączono");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Firebase
  config.api_key = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL; // bez https://
  config.signer.test_mode = true;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("🔥 Firebase init done");

  // Ustaw status online
  String onlinePath = basePath + "/status/online";
  Firebase.RTDB.setBool(&fbdo, onlinePath.c_str(), true);

  // Pobierz stany początkowe
  if (Firebase.RTDB.getJSON(&fbdo, basePath.c_str())) {
    FirebaseJson j = fbdo.to<FirebaseJson>();
    applyStatesFromJson(j);
    Serial.println("✅ Stany początkowe zaaplikowane");
  } else {
    Serial.print("❌ getJSON failed: ");
    Serial.println(fbdo.errorReason());
  }

  // Uruchom stream
  if (Firebase.RTDB.beginStream(&stream, basePath.c_str())) {
    Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    Serial.println("✅ Stream OK dla: " + basePath);
  } else {
    Serial.print("❌ beginStream error: ");
    Serial.println(stream.errorReason());
  }

  lastPoll = millis();
  Serial.println("=== SETUP DONE ===\n");
}

// ================== LOOP ==================
void loop() {
  // WiFi watchdog
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi lost - reconnecting...");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  // Polling fallback jeśli stream nie działa
  if (!stream.httpConnected()) {
    if (millis() - lastPoll >= pollInterval) {
      lastPoll = millis();
      Serial.println("🔁 Polling fallback: getJSON");
      if (Firebase.RTDB.getJSON(&fbdo, basePath.c_str())) {
        FirebaseJson j = fbdo.to<FirebaseJson>();
        applyStatesFromJson(j);
        Serial.println("✅ Polling applied states");
      } else {
        Serial.print("❌ Polling getJSON error: ");
        Serial.println(fbdo.errorReason());
      }
    }
  }

  delay(10);
}
*/

/*kod do serw */

/*
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <ESP32Servo.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ================== KONFIGURACJA ==================


#define DEVICE_ID "robot-arm"

// ================== PINY SERVO ==================
const int SERVO_PINS[6] = {
  13,  // Servo 1 - Base (obrót podstawy)
  12,  // Servo 2 - Shoulder (ramię)
  14,  // Servo 3 - Elbow (łokieć)
  27,  // Servo 4 - Wrist Roll (obrót nadgarstka)
  26,  // Servo 5 - Wrist Pitch (nadgarstek góra/dół)
  25   // Servo 6 - Gripper (chwytacz)
};

// ================== OBIEKTY SERVO ==================
Servo servos[6];

// ================== FIREBASE ==================
FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

String basePath = "/devices/" + String(DEVICE_ID);

// ================== STANY LOKALNE ==================
int currentAngles[6] = {90, 90, 90, 90, 90, 90}; // Początkowe kąty
String currentPosition = "home";

// ================== PREDEFINIOWANE POZYCJE ==================
struct Position {
  String name;
  int angles[6];
};

Position positions[] = {
  // name,      S1,  S2,  S3,  S4,  S5,  S6
  {"home",     {90,  90,  90,  90,  90,  90}},  // Pozycja początkowa
  {"rest",     {90,  45,  45,  90,  90,  90}},  // Spoczynek
  {"pick",     {90,  120, 60,  90,  90,  90}},  // Gotowy do podniesienia
  {"place",    {90,  60,  120, 90,  90,  90}},  // Odkładanie
  {"wave",     {45,  90,  90,  90,  45,  90}},  // Machanie
  {"stretch",  {90,  180, 180, 90,  90,  90}},  // Wyciągnięte
  {"grab",     {90,  90,  90,  90,  90,  45}},  // Złap (gripper zamknięty)
  {"release",  {90,  90,  90,  90,  90,  135}}  // Wypuść (gripper otwarty)
};

const int numPositions = sizeof(positions) / sizeof(positions[0]);

// Polling fallback
unsigned long lastPoll = 0;
const unsigned long pollInterval = 3000; // co 3s

// ================== FUNKCJE ==================

// Ustaw kąt servo z płynnym przejściem
void setServoAngle(int servoId, int targetAngle, bool smooth = true) {
  if (servoId < 1 || servoId > 6) return;
  
  int index = servoId - 1;
  targetAngle = constrain(targetAngle, 0, 180);
  
  Serial.printf("🦾 Servo %d: %d° → %d°\n", servoId, currentAngles[index], targetAngle);
  
  if (smooth) {
    // Płynne przejście
    int current = currentAngles[index];
    int step = (targetAngle > current) ? 1 : -1;
    
    while (current != targetAngle) {
      current += step;
      servos[index].write(current);
      delay(15); // Płynność ruchu
    }
  } else {
    // Natychmiastowe
    servos[index].write(targetAngle);
  }
  
  currentAngles[index] = targetAngle;
  Serial.printf("✅ Servo %d set to %d°\n", servoId, targetAngle);
}

// Ustaw wszystkie servo do pozycji predefiniowanej
void setPosition(String posName) {
  Serial.printf("🤖 Ustawiam pozycję: %s\n", posName.c_str());
  
  // Znajdź pozycję
  Position* pos = nullptr;
  for (int i = 0; i < numPositions; i++) {
    if (positions[i].name == posName) {
      pos = &positions[i];
      break;
    }
  }
  
  if (pos == nullptr) {
    Serial.printf("❌ Nieznana pozycja: %s\n", posName.c_str());
    return;
  }
  
  // Ustaw wszystkie servo
  Serial.println("🔄 Przechodzę do pozycji...");
  for (int i = 0; i < 6; i++) {
    setServoAngle(i + 1, pos->angles[i], true);
    delay(100); // Opóźnienie między servo
  }
  
  currentPosition = posName;
  
  // Zaktualizuj status gripper w Firebase
  String gripperState = "unknown";
  if (posName == "grab") {
    gripperState = "closed";
  } else if (posName == "release" || posName == "home") {
    gripperState = "open";
  }
  
  String gripperPath = basePath + "/status/gripper_state";
  Firebase.RTDB.setString(&fbdo, gripperPath.c_str(), gripperState.c_str());
  
  Serial.printf("✅ Pozycja %s ustawiona!\n", posName.c_str());
}

// Parsowanie JSON i ustawienie stanów servo
void applyStatesFromJson(FirebaseJson &json) {
  FirebaseJsonData result;
  
  // Sprawdź czy to zmiana pozycji
  if (json.get(result, "positions/current")) {
    String pos = result.stringValue;
    pos.replace("\"", "");
    if (pos != currentPosition) {
      setPosition(pos);
    }
    return; // Nie przetwarzaj servo jeśli ustawiamy pozycję
  }
  
  // Sprawdź pojedyncze servo
  for (int i = 1; i <= 6; i++) {
    String path = "servos/" + String(i) + "/angle";
    if (json.get(result, path.c_str())) {
      int angle = result.intValue;
      if (angle != currentAngles[i-1]) {
        setServoAngle(i, angle, false); // Bez smooth dla pojedynczych zmian
      }
    }
  }
}

// ================== STREAM CALLBACK ==================
void streamCallback(FirebaseStream data) {
  Serial.println("\n🔔 === FIREBASE STREAM CALLBACK ===");
  Serial.print("dataPath: ");
  Serial.println(data.dataPath());
  Serial.print("payload: ");
  Serial.println(data.payload());
  Serial.print("dataType: ");
  Serial.println(data.dataType());
  
  // Jeśli payload to JSON -> parsujemy
  if (data.dataType() == "json" || data.payload().startsWith("{")) {
    FirebaseJson json = data.to<FirebaseJson>();
    applyStatesFromJson(json);
    return;
  }
  
  // Jeśli prosty typ
  String path = data.dataPath();
  
  // Zmiana pozycji
  if (path == "/positions/current") {
    String pos = data.stringData();
    pos.replace("\"", "");
    if (pos != currentPosition) {
      setPosition(pos);
    }
  }
  
  // Zmiana pojedynczego servo
  else if (path.startsWith("/servos/") && path.endsWith("/angle")) {
    // Wyciągnij ID servo z path: /servos/3/angle -> 3
    int startIdx = path.indexOf("/servos/") + 8;
    int endIdx = path.lastIndexOf("/angle");
    String servoIdStr = path.substring(startIdx, endIdx);
    int servoId = servoIdStr.toInt();
    
    int angle = data.intData();
    
    if (servoId >= 1 && servoId <= 6) {
      if (angle != currentAngles[servoId-1]) {
        setServoAngle(servoId, angle, false);
      }
    }
  }
  
  Serial.println("==============================\n");
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⏱️ Stream timeout - reconnecting...");
  }
}

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n=== ESP32 ROBOT ARM - START ===");
  Serial.printf("Device ID: %s\n", DEVICE_ID);
  
  // Inicjalizacja servo
  Serial.println("🦾 Inicjalizacja servo...");
  for (int i = 0; i < 6; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(90); // Pozycja środkowa
    Serial.printf("✅ Servo %d attached to pin %d\n", i+1, SERVO_PINS[i]);
    delay(100);
  }
  
  // WiFi
  Serial.printf("Łączenie z WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    Serial.print(".");
    delay(500);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n❌ Nie udało się połączyć z WiFi");
    return;
  }
  Serial.println("\n✅ WiFi połączono");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Firebase
  config.api_key = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.test_mode = true;
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("🔥 Firebase init done");
  
  // Ustaw status online
  String onlinePath = basePath + "/status/online";
  Firebase.RTDB.setBool(&fbdo, onlinePath.c_str(), true);
  
  // Ustaw battery
  String batteryPath = basePath + "/status/battery";
  Firebase.RTDB.setInt(&fbdo, batteryPath.c_str(), 100);
  
  // Pobierz stany początkowe i ustaw home position
  if (Firebase.RTDB.getJSON(&fbdo, basePath.c_str())) {
    FirebaseJson j = fbdo.to<FirebaseJson>();
    
    FirebaseJsonData result;
    if (j.get(result, "positions/current")) {
      String pos = result.stringValue;
      pos.replace("\"", "");
      setPosition(pos);
    } else {
      // Jeśli nie ma pozycji, ustaw home
      setPosition("home");
      String posPath = basePath + "/positions/current";
      Firebase.RTDB.setString(&fbdo, posPath.c_str(), "home");
    }
    
    Serial.println("✅ Stany początkowe zaaplikowane");
  } else {
    Serial.print("❌ getJSON failed: ");
    Serial.println(fbdo.errorReason());
    
    // Fallback - ustaw home
    setPosition("home");
  }
  
  // Uruchom stream
  if (Firebase.RTDB.beginStream(&stream, basePath.c_str())) {
    Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    Serial.println("✅ Stream OK dla: " + basePath);
  } else {
    Serial.print("❌ beginStream error: ");
    Serial.println(stream.errorReason());
  }
  
  lastPoll = millis();
  Serial.println("=== SETUP DONE ===\n");
  Serial.println("🦾 Robot Arm gotowy do pracy!");
}

// ================== LOOP ==================
void loop() {
  // WiFi watchdog
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi lost - reconnecting...");
    WiFi.reconnect();
    delay(1000);
    return;
  }
  
  // Polling fallback jeśli stream nie działa
  if (!stream.httpConnected()) {
    if (millis() - lastPoll >= pollInterval) {
      lastPoll = millis();
      Serial.println("🔁 Polling fallback: getJSON");
      if (Firebase.RTDB.getJSON(&fbdo, basePath.c_str())) {
        FirebaseJson j = fbdo.to<FirebaseJson>();
        applyStatesFromJson(j);
        Serial.println("✅ Polling applied states");
      } else {
        Serial.print("❌ Polling getJSON error: ");
        Serial.println(fbdo.errorReason());
      }
    }
  }
  
  delay(10);
}

*/

//kod do serw i ledow i mpu
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <ESP32Servo.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// MPU6050
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ================== KONFIGURACJA ==================

#include "config.h"
// ================== DEVICE IDs ==================
#define DEVICE_ID     "robot-arm"
#define MPU_DEVICE_ID "mpu-sensor-1"

// ================== PINY SERVO ==================
const int SERVO_PINS[6] = {
  13,  // Servo 1 - Base
  12,  // Servo 2 - Shoulder
  14,  // Servo 3 - Elbow
  27,  // Servo 4 - Wrist Roll
  26,  // Servo 5 - Wrist Pitch
  25   // Servo 6 - Gripper
};

// ================== PINY LED ==================
#define LED_FRONT_PIN  4   // LED przedni
#define LED_BACK_PIN   5   // LED tylny

// ================== PINY MPU6050 (I2C) ==================
#define MPU_SDA 21
#define MPU_SCL 22

// ================== OBIEKTY ==================
Servo            servos[6];
Adafruit_MPU6050 mpu;
bool             mpuAvailable = false;

// ================== FIREBASE ==================
FirebaseData stream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

String armPath = "/devices/" + String(DEVICE_ID);
String mpuPath = "/devices/" + String(MPU_DEVICE_ID);

// ================== STANY LOKALNE ==================
int    currentAngles[6]  = {90, 90, 90, 90, 90, 90};
String currentPosition   = "home";
bool   ledFrontState     = false;
bool   ledBackState      = false;

// ================== TIMERY ==================
unsigned long lastPoll      = 0;
unsigned long lastMpuSend   = 0;
unsigned long lastLedSync   = 0;

const unsigned long POLL_INTERVAL = 3000;   // co 3s
const unsigned long MPU_INTERVAL  = 5000;   // co 5s
const unsigned long LED_INTERVAL  = 2000;   // co 2s

// ================== PREDEFINIOWANE POZYCJE ==================
struct Position {
  String name;
  int angles[6];
};

Position positions[] = {
  {"home",    {90,  90,  90,  90,  90,  90}},
  {"rest",    {90,  45,  45,  90,  90,  90}},
  {"pick",    {90, 120,  60,  90,  90,  90}},
  {"place",   {90,  60, 120,  90,  90,  90}},
  {"wave",    {45,  90,  90,  90,  45,  90}},
  {"stretch", {90, 180, 180,  90,  90,  90}},
  {"grab",    {90,  90,  90,  90,  90,  45}},
  {"release", {90,  90,  90,  90,  90, 135}}
};

const int numPositions = sizeof(positions) / sizeof(positions[0]);

// ============================================================
//  LED
// ============================================================

void applyLed(int pin, bool state) {
  digitalWrite(pin, state ? HIGH : LOW);
  Serial.printf("💡 LED pin %d -> %s\n", pin, state ? "ON" : "OFF");
}

void syncLeds() {
  if (Firebase.RTDB.getBool(&fbdo, (armPath + "/leds/2/state").c_str())) {
    bool newState = fbdo.boolData();
    if (newState != ledFrontState) {
      ledFrontState = newState;
      applyLed(LED_FRONT_PIN, ledFrontState);
    }
  }
  if (Firebase.RTDB.getBool(&fbdo, (armPath + "/leds/13/state").c_str())) {
    bool newState = fbdo.boolData();
    if (newState != ledBackState) {
      ledBackState = newState;
      applyLed(LED_BACK_PIN, ledBackState);
    }
  }
}

void initLedsFirebase() {
  Firebase.RTDB.setString(&fbdo, (armPath + "/leds/2/label").c_str(),  "LED przedni");
  Firebase.RTDB.setBool  (&fbdo, (armPath + "/leds/2/state").c_str(),  false);
  Firebase.RTDB.setString(&fbdo, (armPath + "/leds/13/label").c_str(), "LED tylny");
  Firebase.RTDB.setBool  (&fbdo, (armPath + "/leds/13/state").c_str(), false);
  Serial.println("💡 LEDy zapisane w Firebase");
}

// ============================================================
//  MPU6050
// ============================================================

void sendMpuData() {
  if (!mpuAvailable) return;

  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);

  float ax = accel.acceleration.x;
  float ay = accel.acceleration.y;
  float az = accel.acceleration.z;
  float gx = gyro.gyro.x;
  float gy = gyro.gyro.y;
  float gz = gyro.gyro.z;
  float t  = temp.temperature;

  Serial.printf("📡 MPU | Acc(%.3f, %.3f, %.3f) Gyro(%.3f, %.3f, %.3f) Temp:%.2f°C\n",
                ax, ay, az, gx, gy, gz, t);

  String s = mpuPath + "/sensor";
  Firebase.RTDB.setFloat(&fbdo, (s + "/accelerometer/x").c_str(), ax);
  Firebase.RTDB.setFloat(&fbdo, (s + "/accelerometer/y").c_str(), ay);
  Firebase.RTDB.setFloat(&fbdo, (s + "/accelerometer/z").c_str(), az);
  Firebase.RTDB.setFloat(&fbdo, (s + "/gyroscope/x").c_str(),     gx);
  Firebase.RTDB.setFloat(&fbdo, (s + "/gyroscope/y").c_str(),     gy);
  Firebase.RTDB.setFloat(&fbdo, (s + "/gyroscope/z").c_str(),     gz);
  Firebase.RTDB.setFloat(&fbdo, (s + "/temperature").c_str(),     t);

  Firebase.RTDB.setBool(&fbdo, (mpuPath + "/status/online").c_str(),      true);
  Firebase.RTDB.setInt (&fbdo, (mpuPath + "/status/last_update").c_str(), millis());

  // Historia co 5s – nie będzie puchła jak poprzednio
  FirebaseJson hist;
  hist.set("timestamp", (int)millis());
  hist.set("x", ax);
  hist.set("y", ay);
  hist.set("z", az);
  Firebase.RTDB.pushJSON(&fbdo, (mpuPath + "/history/accelerometer").c_str(), &hist);
}

// ============================================================
//  SERVO
// ============================================================

void setServoAngle(int servoId, int targetAngle, bool smooth = true) {
  if (servoId < 1 || servoId > 6) return;

  int index = servoId - 1;
  targetAngle = constrain(targetAngle, 0, 180);

  Serial.printf("🦾 Servo %d: %d° → %d°\n", servoId, currentAngles[index], targetAngle);

  if (smooth) {
    int current = currentAngles[index];
    int step    = (targetAngle > current) ? 1 : -1;
    while (current != targetAngle) {
      current += step;
      servos[index].write(current);
      delay(15);
    }
  } else {
    servos[index].write(targetAngle);
  }

  currentAngles[index] = targetAngle;
  Serial.printf("✅ Servo %d = %d°\n", servoId, targetAngle);
}

void setPosition(String posName) {
  Serial.printf("🤖 Pozycja: %s\n", posName.c_str());

  Position* pos = nullptr;
  for (int i = 0; i < numPositions; i++) {
    if (positions[i].name == posName) { pos = &positions[i]; break; }
  }

  if (!pos) {
    Serial.printf("❌ Nieznana pozycja: %s\n", posName.c_str());
    return;
  }

  for (int i = 0; i < 6; i++) {
    setServoAngle(i + 1, pos->angles[i], true);
    delay(100);
  }

  currentPosition = posName;

  String gripperState = "unknown";
  if      (posName == "grab")                          gripperState = "closed";
  else if (posName == "release" || posName == "home")  gripperState = "open";
  Firebase.RTDB.setString(&fbdo, (armPath + "/status/gripper_state").c_str(), gripperState.c_str());

  Serial.printf("✅ Pozycja '%s' ustawiona\n", posName.c_str());
}

// ============================================================
//  PARSOWANIE JSON
// ============================================================

void applyStatesFromJson(FirebaseJson &json) {
  FirebaseJsonData result;

  if (json.get(result, "positions/current")) {
    String pos = result.stringValue;
    pos.replace("\"", "");
    if (pos != currentPosition) setPosition(pos);
    return;
  }

  for (int i = 1; i <= 6; i++) {
    String path = "servos/" + String(i) + "/angle";
    if (json.get(result, path.c_str())) {
      int angle = result.intValue;
      if (angle != currentAngles[i - 1]) setServoAngle(i, angle, false);
    }
  }

  if (json.get(result, "leds/2/state")) {
    bool st = (bool)result.intValue;
    if (st != ledFrontState) { ledFrontState = st; applyLed(LED_FRONT_PIN, st); }
  }
  if (json.get(result, "leds/13/state")) {
    bool st = (bool)result.intValue;
    if (st != ledBackState)  { ledBackState  = st; applyLed(LED_BACK_PIN,  st); }
  }
}

// ============================================================
//  FIREBASE STREAM CALLBACK
// ============================================================

void streamCallback(FirebaseStream data) {
  Serial.println("\n🔔 STREAM");
  Serial.printf("  path:    %s\n", data.dataPath().c_str());
  Serial.printf("  type:    %s\n", data.dataType().c_str());
  Serial.printf("  payload: %s\n", data.payload().c_str());

  String path = data.dataPath();

  if (data.dataType() == "json" || data.payload().startsWith("{")) {
    FirebaseJson json = data.to<FirebaseJson>();
    applyStatesFromJson(json);
    return;
  }

  if (path == "/positions/current") {
    String pos = data.stringData();
    pos.replace("\"", "");
    if (pos != currentPosition) setPosition(pos);
  }
  else if (path.startsWith("/servos/") && path.endsWith("/angle")) {
    int s       = path.indexOf("/servos/") + 8;
    int e       = path.lastIndexOf("/angle");
    int servoId = path.substring(s, e).toInt();
    int angle   = data.intData();
    if (servoId >= 1 && servoId <= 6 && angle != currentAngles[servoId - 1])
      setServoAngle(servoId, angle, false);
  }
  else if (path == "/leds/2/state") {
    bool st = data.boolData();
    if (st != ledFrontState) { ledFrontState = st; applyLed(LED_FRONT_PIN, st); }
  }
  else if (path == "/leds/13/state") {
    bool st = data.boolData();
    if (st != ledBackState)  { ledBackState  = st; applyLed(LED_BACK_PIN,  st); }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) Serial.println("⏱️ Stream timeout – reconnecting...");
}

// ============================================================
//  SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP32 START ===");

  // ---------- LED ----------
  Serial.println("💡 Init LEDy...");
  pinMode(LED_FRONT_PIN, OUTPUT);
  pinMode(LED_BACK_PIN,  OUTPUT);
  digitalWrite(LED_FRONT_PIN, LOW);
  digitalWrite(LED_BACK_PIN,  LOW);

  // ---------- Servo ----------
  Serial.println("🦾 Init Servo...");
  for (int i = 0; i < 6; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(90);
    Serial.printf("  Servo %d → pin %d\n", i + 1, SERVO_PINS[i]);
    delay(100);
  }

  // ---------- MPU6050 ----------
  Serial.println("📡 Init MPU6050...");
  Wire.begin(MPU_SDA, MPU_SCL);
  if (mpu.begin()) {
    mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
    mpu.setGyroRange(MPU6050_RANGE_250_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    mpuAvailable = true;
    Serial.println("  ✅ MPU6050 OK");
  } else {
    Serial.println("  ❌ MPU6050 nie znaleziony – sprawdź SDA/SCL");
  }

  // ---------- WiFi ----------
  Serial.printf("📶 WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    Serial.print(".");
    delay(500);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n❌ WiFi – brak połączenia!");
    return;
  }
  Serial.printf("\n✅ WiFi OK | IP: %s\n", WiFi.localIP().toString().c_str());

  // ---------- Firebase ----------
  config.api_key      = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.test_mode = true;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("🔥 Firebase OK");

  Firebase.RTDB.setBool(&fbdo, (armPath + "/status/online").c_str(),  true);
  Firebase.RTDB.setInt (&fbdo, (armPath + "/status/battery").c_str(), 100);

  initLedsFirebase();

  if (mpuAvailable) {
    Firebase.RTDB.setBool  (&fbdo, (mpuPath + "/status/online").c_str(), true);
    Firebase.RTDB.setString(&fbdo, (mpuPath + "/type").c_str(), "mpu-sensor");
  }

  if (Firebase.RTDB.getJSON(&fbdo, armPath.c_str())) {
    FirebaseJson j = fbdo.to<FirebaseJson>();
    FirebaseJsonData result;
    if (j.get(result, "positions/current")) {
      String pos = result.stringValue;
      pos.replace("\"", "");
      setPosition(pos);
    } else {
      setPosition("home");
      Firebase.RTDB.setString(&fbdo, (armPath + "/positions/current").c_str(), "home");
    }
    Serial.println("✅ Stan początkowy OK");
  } else {
    Serial.printf("❌ getJSON: %s\n", fbdo.errorReason().c_str());
    setPosition("home");
  }

  syncLeds();
  if (mpuAvailable) sendMpuData();

  if (Firebase.RTDB.beginStream(&stream, armPath.c_str())) {
    Firebase.RTDB.setStreamCallback(&stream, streamCallback, streamTimeoutCallback);
    Serial.println("✅ Stream OK: " + armPath);
  } else {
    Serial.printf("❌ beginStream: %s\n", stream.errorReason().c_str());
  }

  lastPoll    = millis();
  lastMpuSend = millis();
  lastLedSync = millis();

  Serial.println("\n=== GOTOWY ===");
  Serial.println("🦾 Servo OK  💡 LED OK  📡 MPU OK");
}

// ============================================================
//  LOOP
// ============================================================

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi utracony – ponawiam...");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  unsigned long now = millis();

  // MPU co 5 sekund
  if (mpuAvailable && now - lastMpuSend >= MPU_INTERVAL) {
    lastMpuSend = now;
    sendMpuData();
  }

  // Sync LED co 2 sekundy
  if (now - lastLedSync >= LED_INTERVAL) {
    lastLedSync = now;
    syncLeds();
  }

  // Polling fallback gdy stream nie działa
  if (!stream.httpConnected()) {
    if (now - lastPoll >= POLL_INTERVAL) {
      lastPoll = now;
      Serial.println("🔁 Polling fallback...");
      if (Firebase.RTDB.getJSON(&fbdo, armPath.c_str())) {
        FirebaseJson j = fbdo.to<FirebaseJson>();
        applyStatesFromJson(j);
        Serial.println("✅ Polling OK");
      } else {
        Serial.printf("❌ Polling: %s\n", fbdo.errorReason().c_str());
      }
    }
  }

  delay(10);
}
  
/*

#include <Wire.h>
#include <Arduino.h>
#include <Wire.h>

const int MPU_ADDR = 0x68;  // To jest OK!
#define SDA_PIN 21
#define SCL_PIN 22

int16_t accelerometer_x, accelerometer_y, accelerometer_z;
int16_t gyro_x, gyro_y, gyro_z;
int16_t temperature;

void setup() {
  Serial.begin(115200);
  
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  
  delay(100);
  
  // Wybudzenie sensora
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);
  
  // Konfiguracja akcelerometru ±2g
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);
  
  // Konfiguracja żyroskopu ±250°/s
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1B);
  Wire.write(0x00);
  Wire.endTransmission(true);
  
  Serial.println("Sensor zainicjalizowany (MPU-6500/9250)");
  delay(100);
}

void loop() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 14, true);
  
  accelerometer_x = Wire.read() << 8 | Wire.read();
  accelerometer_y = Wire.read() << 8 | Wire.read();
  accelerometer_z = Wire.read() << 8 | Wire.read();
  temperature = Wire.read() << 8 | Wire.read();
  gyro_x = Wire.read() << 8 | Wire.read();
  gyro_y = Wire.read() << 8 | Wire.read();
  gyro_z = Wire.read() << 8 | Wire.read();
  
  Serial.println("=== Odczyt sensora ===");
  
  Serial.print("Akcelerometr [g]: ");
  Serial.print("X="); Serial.print(accelerometer_x / 16384.0, 3);
  Serial.print(" | Y="); Serial.print(accelerometer_y / 16384.0, 3);
  Serial.print(" | Z="); Serial.println(accelerometer_z / 16384.0, 3);
  
  Serial.print("Temperatura: ");
  Serial.print(temperature / 340.0 + 36.53, 2);
  Serial.println(" °C");
  
  Serial.print("Zyroskop [°/s]: ");
  Serial.print("X="); Serial.print(gyro_x / 131.0, 2);
  Serial.print(" | Y="); Serial.print(gyro_y / 131.0, 2);
  Serial.print(" | Z="); Serial.println(gyro_z / 131.0, 2);
  
  Serial.println();
  delay(500);
}*/

/*przesyłanie danych z gyro  z autoryzacja

#include <Wire.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "config.h"
// ================== KONFIGURACJA ==================


#define DEVICE_ID "mpu-sensor-1"

// ================== MPU-6050 ==================
const int MPU_ADDR = 0x68;
#define SDA_PIN 21
#define SCL_PIN 22

int16_t accelerometer_x, accelerometer_y, accelerometer_z;
int16_t gyro_x, gyro_y, gyro_z;
int16_t temperature;

// ================== FIREBASE ==================
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

String basePath = "/devices/" + String(DEVICE_ID);

unsigned long lastSend = 0;
const unsigned long sendInterval = 500; // Wysyłaj co 500ms

unsigned long lastHistory = 0;
const unsigned long historyInterval = 5000; // Zapisuj historię co 5s

bool signupOK = false;
unsigned long globalTimestamp = 0; // Licznik czasu w ms

// ================== FUNKCJE ==================

void readMPU(float &accel_x, float &accel_y, float &accel_z,
             float &gyro_x_val, float &gyro_y_val, float &gyro_z_val,
             float &temp) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 14, true);
  
  accelerometer_x = Wire.read() << 8 | Wire.read();
  accelerometer_y = Wire.read() << 8 | Wire.read();
  accelerometer_z = Wire.read() << 8 | Wire.read();
  temperature = Wire.read() << 8 | Wire.read();
  gyro_x = Wire.read() << 8 | Wire.read();
  gyro_y = Wire.read() << 8 | Wire.read();
  gyro_z = Wire.read() << 8 | Wire.read();
  
  accel_x = accelerometer_x / 16384.0;
  accel_y = accelerometer_y / 16384.0;
  accel_z = accelerometer_z / 16384.0;
  gyro_x_val = gyro_x / 131.0;
  gyro_y_val = gyro_y / 131.0;
  gyro_z_val = gyro_z / 131.0;
  temp = temperature / 340.0 + 36.53;
}

void sendCurrentData(float accel_x, float accel_y, float accel_z,
                     float gyro_x_val, float gyro_y_val, float gyro_z_val,
                     float temp) {
  
  if (!Firebase.ready() || !signupOK) return;
  
  // Aktualizuj aktualne dane (nadpisywane co 500ms)
  FirebaseJson json;
  json.set("sensor/accelerometer/x", accel_x);
  json.set("sensor/accelerometer/y", accel_y);
  json.set("sensor/accelerometer/z", accel_z);
  json.set("sensor/gyroscope/x", gyro_x_val);
  json.set("sensor/gyroscope/y", gyro_y_val);
  json.set("sensor/gyroscope/z", gyro_z_val);
  json.set("sensor/temperature", temp);
  json.set("status/online", true);
  json.set("status/last_update", globalTimestamp);
  
  if (Firebase.RTDB.updateNode(&fbdo, basePath.c_str(), &json)) {
    Serial.println("✅ Dane aktualne wysłane");
  } else {
    Serial.printf("❌ Błąd: %s\n", fbdo.errorReason().c_str());
  }
}

void saveToHistory(float accel_x, float accel_y, float accel_z,
                   float gyro_x_val, float gyro_y_val, float gyro_z_val,
                   float temp) {
  
  if (!Firebase.ready() || !signupOK) return;
  
  Serial.println("📝 Zapisuję do historii...");
  
  // Zapisz akcelerometr do historii
  String accelHistoryPath = basePath + "/history/accelerometer";
  FirebaseJson accelEntry;
  accelEntry.set("x", accel_x);
  accelEntry.set("y", accel_y);
  accelEntry.set("z", accel_z);
  accelEntry.set("timestamp", globalTimestamp);
  
  if (Firebase.RTDB.pushJSON(&fbdo, accelHistoryPath.c_str(), &accelEntry)) {
    Serial.println("  ✅ Akcelerometr zapisany");
  } else {
    Serial.printf("  ❌ Błąd akcelerometr: %s\n", fbdo.errorReason().c_str());
  }
  
  // Zapisz żyroskop do historii
  String gyroHistoryPath = basePath + "/history/gyroscope";
  FirebaseJson gyroEntry;
  gyroEntry.set("x", gyro_x_val);
  gyroEntry.set("y", gyro_y_val);
  gyroEntry.set("z", gyro_z_val);
  gyroEntry.set("timestamp", globalTimestamp);
  
  if (Firebase.RTDB.pushJSON(&fbdo, gyroHistoryPath.c_str(), &gyroEntry)) {
    Serial.println("  ✅ Żyroskop zapisany");
  }
  
  // Zapisz temperaturę do historii
  String tempHistoryPath = basePath + "/history/temperature";
  FirebaseJson tempEntry;
  tempEntry.set("value", temp);
  tempEntry.set("timestamp", globalTimestamp);
  
  if (Firebase.RTDB.pushJSON(&fbdo, tempHistoryPath.c_str(), &tempEntry)) {
    Serial.println("  ✅ Temperatura zapisana");
  }
  
  Serial.println("✅ Historia zaktualizowana!");
}

// Funkcja do czyszczenia starej historii (opcjonalnie)
void cleanOldHistory() {
  // Pobierz wszystkie wpisy i zostaw tylko ostatnie 100
  // To można dodać później jeśli baza się zapełni
}

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== ESP32 MPU SENSOR WITH HISTORY - START ===");
  Serial.printf("Device ID: %s\n", DEVICE_ID);
  
  // Inicjalizacja MPU-6050
  Serial.println("📡 Inicjalizacja MPU-6050...");
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);
  
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);
  
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1B);
  Wire.write(0x00);
  Wire.endTransmission(true);
  
  delay(100);
  
  Wire.beginTransmission(MPU_ADDR);
  byte error = Wire.endTransmission();
  
  if (error == 0) {
    Serial.println("✅ MPU-6050 połączony");
  } else {
    Serial.println("❌ MPU-6050 nie odpowiada!");
  }
  
  // WiFi
  Serial.printf("\n📶 Łączenie z WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    Serial.print(".");
    delay(500);
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n❌ WiFi timeout");
    ESP.restart();
    return;
  }
  
  Serial.println("\n✅ WiFi połączono");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Firebase z autentykacją
  Serial.println("\n🔥 Inicjalizacja Firebase...");
  config.api_key = FIREBASE_API_KEY;
  config.database_url = DATABASE_URL;
  
  // Logowanie anonimowe
  Serial.println("🔐 Logowanie anonimowe...");
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✅ Zalogowano anonimowo");
    signupOK = true;
  } else {
    Serial.printf("❌ Błąd logowania: %s\n", config.signer.signupError.message.c_str());
    signupOK = false;
  }
  
  config.token_status_callback = tokenStatusCallback;
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("\n⏳ Czekam na token...");
  unsigned long tokenStart = millis();
  while (!Firebase.ready() && millis() - tokenStart < 30000) {
    Serial.print(".");
    delay(500);
  }
  
  if (Firebase.ready()) {
    Serial.println("\n✅ Firebase gotowy!");
  } else {
    Serial.println("\n❌ Firebase timeout");
  }
  
  Serial.println("\n=== SETUP DONE ===");
  Serial.println("📊 Tryb: Aktualne dane co 500ms + Historia co 5s\n");
  
  lastSend = millis();
  lastHistory = millis();
}

// ================== LOOP ==================
void loop() {
  // WiFi watchdog
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ WiFi lost");
    WiFi.reconnect();
    delay(5000);
    return;
  }
  
  // Globalny timestamp (czas od startu w ms)
  globalTimestamp = millis();
  
  float accel_x, accel_y, accel_z;
  float gyro_x_val, gyro_y_val, gyro_z_val;
  float temp;
  
  // Odczyt danych z MPU
  readMPU(accel_x, accel_y, accel_z, gyro_x_val, gyro_y_val, gyro_z_val, temp);
  
  // Aktualizuj dane bieżące co 500ms
  if (millis() - lastSend >= sendInterval) {
    lastSend = millis();
    
    Serial.println("=== MPU Data ===");
    Serial.printf("Accel: X=%.3f Y=%.3f Z=%.3f\n", accel_x, accel_y, accel_z);
    Serial.printf("Gyro:  X=%.2f Y=%.2f Z=%.2f\n", gyro_x_val, gyro_y_val, gyro_z_val);
    Serial.printf("Temp:  %.2f°C\n", temp);
    
    sendCurrentData(accel_x, accel_y, accel_z, gyro_x_val, gyro_y_val, gyro_z_val, temp);
    Serial.println();
  }
  
  // Zapisz do historii co 5s
  if (millis() - lastHistory >= historyInterval) {
    lastHistory = millis();
    saveToHistory(accel_x, accel_y, accel_z, gyro_x_val, gyro_y_val, gyro_z_val, temp);
  }
  
  delay(10);
}
  */

/*
#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ================== KONFIGURACJA ==================
#define WIFI_SSID        "Livebox-49E8"
#define WIFI_PASSWORD    "TWOJE_HASLO"
#include "config.h"
#define DEVICE_ID        "heart-monitor-1"

// ================== AD8232 PINS ==================
#define ECG_PIN       34
#define LO_PLUS_PIN   32
#define LO_MINUS_PIN  33

// ================== FIREBASE ==================
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;

// ================== PARAMETRY ==================
const int SAMPLE_RATE = 100;
const int WINDOW_SIZE = 10;
int       THRESHOLD   = 2000; // Będzie auto-kalibrowany

int   ecgBuffer[WINDOW_SIZE] = {0};
int   bufferIndex = 0;
int   bufferSum   = 0;
int   smoothedECG = 0;

bool          beatDetected    = false;
unsigned long lastBeatTime    = 0;
unsigned long lastSendTime    = 0;
unsigned long lastHistoryTime = 0;

float currentBPM = 0;
float avgBPM     = 0;
int   beatCount  = 0;

// Auto-kalibracja
int   minECG     = 4095;
int   maxECG     = 0;
bool  calibrated = false;
int   calibCount = 0;

const unsigned long SEND_INTERVAL    = 2000;
const unsigned long HISTORY_INTERVAL = 10000;

String basePath = "/devices/" + String(DEVICE_ID);

// ================== FUNKCJE ==================

int smoothSignal(int newValue) {
    bufferSum -= ecgBuffer[bufferIndex];
    ecgBuffer[bufferIndex] = newValue;
    bufferSum += newValue;
    bufferIndex = (bufferIndex + 1) % WINDOW_SIZE;
    return bufferSum / WINDOW_SIZE;
}

void autoCalibrate(int value) {
    if (calibrated) return;
    
    if (value < minECG) minECG = value;
    if (value > maxECG) maxECG = value;
    
    calibCount++;
    
    // Po 200 próbkach (~2s) ustaw threshold
    if (calibCount >= 200) {
        THRESHOLD = minECG + (maxECG - minECG) * 0.7;
        calibrated = true;
        Serial.printf("✅ Kalibracja: min=%d, max=%d, threshold=%d\n",
            minECG, maxECG, THRESHOLD);
    }
}

void sendCurrentData(bool electrodesOK) {
    if (!Firebase.ready() || !signupOK) return;

    FirebaseJson json;
    json.set("sensor/bpm",                  currentBPM);
    json.set("sensor/avg_bpm",              avgBPM);
    json.set("sensor/raw_ecg",              smoothedECG);
    json.set("sensor/threshold",            THRESHOLD);
    json.set("status/online",               true);
    json.set("status/electrodes_connected", electrodesOK);
    json.set("status/last_update",          (int)millis());

    if (Firebase.RTDB.updateNode(&fbdo, basePath.c_str(), &json)) {
        Serial.println("✅ Wysłano do Firebase");
    } else {
        Serial.printf("❌ Firebase: %s\n", fbdo.errorReason().c_str());
    }
}

void saveHistory() {
    if (!signupOK) return;
    if (currentBPM < 40 || currentBPM > 200) return;

    FirebaseJson entry;
    entry.set("bpm",       currentBPM);
    entry.set("timestamp", (int)millis());

    String path = basePath + "/history/bpm";
    Firebase.RTDB.pushJSON(&fbdo, path.c_str(), &entry);
    Serial.println("📝 Historia zapisana");
}

// ================== SETUP ==================
void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== AD8232 Heart Monitor ===");

    // Piny
    pinMode(LO_PLUS_PIN,  INPUT);
    pinMode(LO_MINUS_PIN, INPUT);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    // Test ADC
    Serial.println("=== TEST ADC GPIO34 ===");
    for (int i = 0; i < 5; i++) {
        Serial.printf("GPIO34 = %d\n", analogRead(ECG_PIN));
        delay(200);
    }

    // Test LO pins
    Serial.printf("LO+ (GPIO32) = %d\n", digitalRead(LO_PLUS_PIN));
    Serial.printf("LO- (GPIO33) = %d\n", digitalRead(LO_MINUS_PIN));

    // WiFi
    Serial.printf("\n📶 WiFi: %s\n", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
    }
    Serial.printf("\n✅ WiFi: %s\n", WiFi.localIP().toString().c_str());

    // Firebase
    config.api_key      = FIREBASE_API_KEY;
    config.database_url = DATABASE_URL;

    if (Firebase.signUp(&config, &auth, "", "")) {
        Serial.println("✅ Firebase OK");
        signupOK = true;
    } else {
        Serial.printf("❌ Firebase: %s\n",
            config.signer.signupError.message.c_str());
    }

    config.token_status_callback = tokenStatusCallback;
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);

    Serial.println("\n💓 Kalibracja - trzymaj elektrody przez 2s...\n");
}

// ================== LOOP ==================
void loop() {
    unsigned long now = millis();

    // Sprawdź elektrody
    bool loPlus  = digitalRead(LO_PLUS_PIN);
    bool loMinus = digitalRead(LO_MINUS_PIN);
    bool electrodesOK = !(loPlus || loMinus);

    // Odczyt EKG (zawsze - nawet bez elektrod, dla debugowania)
    int rawECG  = analogRead(ECG_PIN);
    smoothedECG = smoothSignal(rawECG);

    if (!electrodesOK) {
        Serial.printf("⚠️ Elektrody odłączone! LO+=%d LO-=%d RAW=%d\n",
            loPlus, loMinus, rawECG);

        if (now - lastSendTime >= SEND_INTERVAL) {
            lastSendTime = now;
            sendCurrentData(false);
        }
        delay(500);
        return;
    }

    // Auto-kalibracja threshold
    if (!calibrated) {
        autoCalibrate(smoothedECG);
        Serial.printf("Kalibracja [%d/200]: RAW=%d\n", calibCount, rawECG);
        delay(1000 / SAMPLE_RATE);
        return;
    }

    // Detekcja bicia
    if (smoothedECG > THRESHOLD && !beatDetected) {
        beatDetected = true;

        if (lastBeatTime > 0) {
            float bpm = 60000.0f / (now - lastBeatTime);
            if (bpm >= 40 && bpm <= 200) {
                currentBPM = bpm;
                beatCount++;
                Serial.printf("💓 BPM: %.1f | Beat #%d\n", currentBPM, beatCount);
            }
        }
        lastBeatTime = now;
    }

    if (smoothedECG < THRESHOLD * 0.8f) {
        beatDetected = false;
    }

    // Serial Plotter
    Serial.print("RAW:");
    Serial.print(rawECG);
    Serial.print(",SMOOTH:");
    Serial.print(smoothedECG);
    Serial.print(",THRESHOLD:");
    Serial.println(THRESHOLD);

    // Firebase
    if (now - lastSendTime >= SEND_INTERVAL) {
        lastSendTime = now;
        sendCurrentData(true);
    }

    if (now - lastHistoryTime >= HISTORY_INTERVAL) {
        lastHistoryTime = now;
        saveHistory();
    }

    delay(1000 / SAMPLE_RATE);
}
*/