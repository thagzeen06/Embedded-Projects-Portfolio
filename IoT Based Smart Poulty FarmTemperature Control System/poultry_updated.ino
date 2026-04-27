#define BLYNK_TEMPLATE_ID "TMPL3gQV1mJxB"
#define BLYNK_TEMPLATE_NAME "Poultry Monitor"
#define BLYNK_AUTH_TOKEN "0CqvAdXoUMdS3aK5srQDTniVgUasb1jz"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// WiFi
char ssid[] = "sowtheesh";
char pass[] = "12344321";

// DHT
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// MQ Sensor
#define MQ_PIN 34

// Relay Pins (NO EXHAUST)
#define PUMP    19
#define FAN     21
#define HEATER  22
#define ROLLER  23

// Thresholds
float TEMP_HIGH = 34;
float TEMP_LOW  = 20;
int GAS_LIMIT   = 400;

// Variables
float temp, hum;
int gas;

// Mode
bool autoMode = true;

// Pump control
bool pumpRunning = false;

// Poultry logic
int poultryType = 0; // 0-Chicks, 1-Broiler, 2-Nattu
int chickWeek = 1;

// Alerts
bool highTempAlert = false;
bool lowTempAlert = false;
bool gasAlertFlag = false;
bool humidityAlert = false;

BlynkTimer timer;

// ================= TEMP ADAPT =================
void updateTempRange() {
  switch(chickWeek) {
    case 1: TEMP_HIGH = 34; TEMP_LOW = 32; break;
    case 2: TEMP_HIGH = 32; TEMP_LOW = 30; break;
    case 3: TEMP_HIGH = 30; TEMP_LOW = 28; break;
    case 4: TEMP_HIGH = 28; TEMP_LOW = 26; break;
    default: TEMP_HIGH = 26; TEMP_LOW = 24; break;
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  pinMode(PUMP, OUTPUT);
  pinMode(FAN, OUTPUT);
  pinMode(HEATER, OUTPUT);
  pinMode(ROLLER, OUTPUT);

  // SAFE START (ALL OFF)
  digitalWrite(PUMP, HIGH);
  digitalWrite(FAN, HIGH);
  digitalWrite(HEATER, HIGH);
  digitalWrite(ROLLER, HIGH);

  dht.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(2000L, sendData);
}

// ================= SENSOR =================
void sendData() {

  temp = dht.readTemperature();
  hum  = dht.readHumidity();
  gas  = analogRead(MQ_PIN);

  if (isnan(temp) || isnan(hum)) {
    Serial.println("DHT Error!");
    return;
  }

  // Adaptive temp logic
  if(poultryType == 0) {
    updateTempRange();
  } 
  else if(poultryType == 1) {
    TEMP_HIGH = 28;
    TEMP_LOW  = 24;
  } 
  else {
    TEMP_HIGH = 30;
    TEMP_LOW  = 26;
  }


  Serial.print("Temp: ");
  Serial.print(temp);
  Serial.print(" Hum: ");
  Serial.print(hum);
  Serial.print(" Gas: ");
  Serial.println(gas);
  // Send data
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, hum);
  Blynk.virtualWrite(V2, gas);

  if(autoMode) controlSystem();

  checkAlerts();
}

// ================= AUTO CONTROL =================
void controlSystem() {

  // Cooling
  if(temp > TEMP_HIGH) {

    digitalWrite(FAN, LOW);
    Blynk.virtualWrite(V5, 1);

    if(!pumpRunning) {
      digitalWrite(PUMP, LOW);
      Blynk.virtualWrite(V4, 1);
      pumpRunning = true;

      timer.setTimeout(60000L, stopPump);
    }

  } else {
    digitalWrite(FAN, HIGH);
    Blynk.virtualWrite(V5, 0);

    if(pumpRunning){
      stopPump();
    }
  }

  // Heating
  if(temp < TEMP_LOW) {
    digitalWrite(HEATER, LOW);
    Blynk.virtualWrite(V6, 1);
  } else {
    digitalWrite(HEATER, HIGH);
    Blynk.virtualWrite(V6, 0);
  }
}

// ================= STOP PUMP =================
void stopPump() {
  digitalWrite(PUMP, HIGH);
  Blynk.virtualWrite(V4, 0);
  pumpRunning = false;
}

// ================= ALERTS =================
void checkAlerts() {

  if(temp > 35 && !highTempAlert) {
    Blynk.logEvent("high_temp", String("🔥 Temp: ") + temp);
    highTempAlert = true;
  }
  if(temp <= 35) highTempAlert = false;

  if(temp < 18 && !lowTempAlert) {
    Blynk.logEvent("low_temp", "❄️ Low Temp!");
    lowTempAlert = true;
  }
  if(temp >= 18) lowTempAlert = false;

  if(gas > 500 && !gasAlertFlag) {
    Blynk.logEvent("gas_alert", "💨 High Gas!");
    gasAlertFlag = true;
  }
  if(gas <= 500) gasAlertFlag = false;

  if(hum > 80 && !humidityAlert) {
    Blynk.logEvent("humidity", "💧 High Humidity!");
    humidityAlert = true;
  }
  if(hum <= 80) humidityAlert = false;
}

// ================= MANUAL =================
BLYNK_WRITE(V8) { if(!autoMode) digitalWrite(PUMP, param.asInt()?LOW:HIGH); }
BLYNK_WRITE(V9) { if(!autoMode) digitalWrite(FAN, param.asInt()?LOW:HIGH); }
BLYNK_WRITE(V10){ if(!autoMode) digitalWrite(HEATER,param.asInt()?LOW:HIGH); }

// Mode
BLYNK_WRITE(V11) { autoMode = param.asInt(); }

// Roller
BLYNK_WRITE(V12) {
  digitalWrite(ROLLER, param.asInt()?LOW:HIGH);
}

// Week
BLYNK_WRITE(V13) {
  chickWeek = param.asInt();
}

// Poultry Type
BLYNK_WRITE(V14) {
  poultryType = param.asInt();
}

// ================= SAFE SYNC =================
BLYNK_CONNECTED() {

  // Force OFF (avoid sudden ON)
  digitalWrite(PUMP, HIGH);
  digitalWrite(FAN, HIGH);
  digitalWrite(HEATER, HIGH);
  digitalWrite(ROLLER, HIGH);

  // Reset UI
  Blynk.virtualWrite(V8, 0);
  Blynk.virtualWrite(V9, 0);
  Blynk.virtualWrite(V10, 0);
  Blynk.virtualWrite(V12, 0);

  // Sync only configs
  Blynk.syncVirtual(V11, V13, V14);
}

// ================= LOOP =================
void loop() {
  Blynk.run();
  timer.run();
}