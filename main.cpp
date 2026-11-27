#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==========================================
// 1. CONFIGURAÇÕES DA SUA REDE WI-FI (2.4 GHz)
// ==========================================
const char* WIFI_SSID = "COLOQUE_O_NOME_DO_SEU_WIFI_AQUI";
const char* WIFI_PASS = "COLOQUE_A_SENHA_DO_SEU_WIFI_AQUI";

// ==========================================
// 2. CONFIGURAÇÕES DE HARDWARE
// ==========================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
WebServer server(80);

const int SENSOR_1_PIN = 18;
const int SENSOR_2_PIN = 19;
const int RELAY_PIN = 23; 
const int TRIGGER_STATE = LOW; 

// ==========================================
// 3. PARÂMETROS DO RADAR (SEM CÁLCULO NA ESP)
// ==========================================
const unsigned long TIMEOUT_MS = 3000;

unsigned long startTime = 0;
unsigned long endTime = 0;
bool timerRunning = false;
float lastElapsedSeconds = 0.0;
unsigned long measureId = 0;

float currentSpeed = 0.0;
String currentStatus = "IDLE";
unsigned long lastMeasureTime = 0;

// ==========================================
// 4. FUNÇÕES DO SERVIDOR WEB LOCAL (LITTLEFS)
// ==========================================
void handleRoot() {
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    server.send(404, "text/plain", "Erro: /index.html nao encontrado no LittleFS.");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

void handleData() {
  String json = "{";
  json += "\"id\":" + String(measureId) + ",";
  json += "\"elapsed\":" + String(lastElapsedSeconds, 4) + ",";
  json += "\"speed\":" + String(currentSpeed, 1) + ",";
  json += "\"status\":\"" + currentStatus + "\"";
  json += "}";
  
  server.sendHeader("Access-Control-Allow-Origin", "*"); 
  server.send(200, "application/json", json);
}

void handleSetSpeed() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  
  if (server.hasArg("speed") && server.hasArg("status")) {
    currentSpeed = server.arg("speed").toFloat();
    currentStatus = server.arg("status");
    lastMeasureTime = millis();

    if (currentStatus == "OVER") {
      digitalWrite(RELAY_PIN, LOW);
    } else {
      digitalWrite(RELAY_PIN, HIGH);
    }

    Serial.println("Calculo recebido: " + String(currentSpeed, 1) + " km/h (" + currentStatus + ")");

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(currentStatus == "OVER" ? "EXCESSO!" : "MEDICAO REALIZADA");
    display.setTextSize(2);
    display.setCursor(10, 20);
    display.print(currentSpeed, 1);
    display.println(" km/h");
    display.display();

    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Parametros ausentes");
  }
}

// ==========================================
// 5. SETUP INICIAL
// ==========================================
void setup() {
  Serial.begin(115200);

  if (!LittleFS.begin(true)) {
    Serial.println("Falha ao montar o LittleFS!");
  } else {
    Serial.println("LittleFS montado com sucesso!");
  }

  pinMode(SENSOR_1_PIN, INPUT_PULLUP);
  pinMode(SENSOR_2_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha no Display OLED"));
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 10);
  display.println("Conectando Wi-Fi...");
  display.display();

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32-Radar", "12345678");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Conectando ao roteador");
  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }
  Serial.println();

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/setSpeed", handleSetSpeed);
  server.begin();

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("RADAR PRONTO");

  if (WiFi.status() == WL_CONNECTED) {
    String ipRoteador = WiFi.localIP().toString();
    Serial.println("Conectado! Acesse no navegador: http://" + ipRoteador);
    display.setCursor(0, 20);
    display.println("IP: " + ipRoteador);
  } else {
    Serial.println("Falha no roteador. Use AP: http://192.168.4.1");
    display.setCursor(0, 20);
    display.println("AP: 192.168.4.1");
  }
  display.display();
}

// ==========================================
// 6. LOOP PRINCIPAL
// ==========================================
void loop() {
  server.handleClient();

  if (millis() - lastMeasureTime > 4000 && (currentStatus != "IDLE" || lastElapsedSeconds > 0)) {
    currentStatus = "IDLE";
    currentSpeed = 0.0;
    lastElapsedSeconds = 0.0;
    digitalWrite(RELAY_PIN, HIGH);

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("AGUARDANDO VEICULO");
    display.display();
  }

  if (digitalRead(SENSOR_1_PIN) == TRIGGER_STATE && !timerRunning) {
    if (millis() - lastMeasureTime > 500) {
      startTime = millis();
      timerRunning = true;
      Serial.println("Sensor 1 Ativado");
    }
  }

  if (timerRunning && (millis() - startTime > TIMEOUT_MS)) {
    timerRunning = false;
    Serial.println("Timeout - Carrinho sumiu");
  }

  if (digitalRead(SENSOR_2_PIN) == TRIGGER_STATE && timerRunning) {
    endTime = millis();
    timerRunning = false;

    float elapsed = (endTime - startTime) / 1000.0;

    if (elapsed > 0.005) {
      lastElapsedSeconds = elapsed;
      measureId++;
      lastMeasureTime = millis();
      Serial.println("Tempo medido (s): " + String(lastElapsedSeconds, 4));
    }
  }
}