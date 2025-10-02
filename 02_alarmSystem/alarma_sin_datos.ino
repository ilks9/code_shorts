#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// Pines
const int TRIGGER_PIN = 5;   // tu trigger
const int ECHO_PIN    = 23;  // tu echo
const int LED_PIN     = 25;  // indicador

// WiFi
const char* ssid = "XXXXXXXXXXXXXX";   //Reemplazar por el nombre de tu wifi
const char* password = "XXXXXXXXXXXXX";  //Reemplazar por la clave de tu wifi

// Twilio 
const char* TWILIO_ACCOUNT_SID = "ACXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"; //Reemplazar por tu SID de twilio
const char* TWILIO_AUTH_TOKEN   = "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"; //Reemplazar por tu token de twilio
const char* TWILIO_FROM         = "+19500000000"; //Reemplazar por tu número Twilio
const char* TWILIO_TO           = "+34600000000"; //Reemplazar por tu número destino

// Umbral y temporización
const int DISTANCE_THRESHOLD_CM = 50;     // enviar si < 50 cm
const unsigned long COOLDOWN_MS  = 60000; // 60 segundos entre SMS

// Variables
long duration_us;
int distance_cm;
unsigned long lastSent = 0;

WiFiClientSecure client;

void setup() {
  pinMode(TRIGGER_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
  delay(100);

  connectWiFi();

  // Para prototipo: omitir verificación TLS. En producción, NO usar setInsecure().
  client.setInsecure();
}

void connectWiFi() {
  Serial.printf("Conectando a %s\n", ssid);
  WiFi.begin(ssid, password);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
    if (millis() - start > 20000) { // 20s timeout
      Serial.println("\nNo conectado a WiFi. Reintentando en 5s...");
      delay(5000);
      start = millis();
      WiFi.begin(ssid, password);
    }
  }
  Serial.println("\nWiFi conectado.");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
}

void loop() {
  // Si no hay WiFi, intentar reconectar en background
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  // Trigger HC-SR04
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER_PIN, LOW);

  duration_us = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30 ms -> ~5 m
  if (duration_us == 0) {
    // sin eco
    distance_cm = 0;
    Serial.println("Sin eco");
  } else {
    distance_cm = (int)(duration_us / 58.2); // conversión a cm
    Serial.print("Distancia (cm): ");
    Serial.println(distance_cm);
  }

  // Comprobar umbral y cooldown
  unsigned long now = millis();
  if (distance_cm > 0 && distance_cm < DISTANCE_THRESHOLD_CM && (now - lastSent) > COOLDOWN_MS) {
    digitalWrite(LED_PIN, HIGH);
    bool ok = sendTwilioSMS();
    if (ok) {
      lastSent = now;
      
    } else {
      Serial.println("Error al enviar SMS.");
    }
    digitalWrite(LED_PIN, LOW);
  }

  delay(300); // pequeño retardo entre mediciones
}

bool sendTwilioSMS() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No hay conexion WiFi. Abortando envio.");
    return false;
  }

  HTTPClient https;
  String url = String("https://api.twilio.com/2010-04-01/Accounts/") + TWILIO_ACCOUNT_SID + "/Messages.json";

  // Cuerpo x-www-form-urlencoded
  String postData = "To=" + String(TWILIO_TO) + "&From=" + String(TWILIO_FROM) + "&Body=";
  postData += urlencode("La puerta de tu apartamento se ha abierto.");

  Serial.print("POST: "); Serial.println(url);

  if (https.begin(client, url)) {
    https.setAuthorization(TWILIO_ACCOUNT_SID, TWILIO_AUTH_TOKEN);
    https.addHeader("Content-Type", "application/x-www-form-urlencoded");

    int httpCode = https.POST(postData);
    Serial.print("HTTP code: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      String payload = https.getString();
      Serial.println("Respuesta Twilio:");
      Serial.println(payload);
      https.end();
      return (httpCode >= 200 && httpCode < 300);
    } else {
      Serial.print("Error en POST: ");
      Serial.println(https.errorToString(httpCode));
      https.end();
      return false;
    }
  } else {
    Serial.println("No se pudo inicializar HTTPS.");
    return false;
  }
}

// Simple urlencode para datos del Body (muy básica)
String urlencode(const String &str) {
  String encoded = "";
  char c;
  char buf[4];
  for (unsigned int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') ||
        ('0' <= c && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else if (c == ' ') {
      encoded += '+';
    } else {
      sprintf(buf, "%%%02X", (unsigned char)c);
      encoded += buf;
    }
  }
  return encoded;
}
