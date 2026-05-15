#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

#define DHTPIN 27
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// =====================
// WIFI
// =====================

const char* ssid = "AndresT";
const char* password = "andres21";

// =====================
// FIREBASE
// =====================

const char* firebaseHost = "https://proyectotomates-a9525-default-rtdb.firebaseio.com";

// =====================
// VARIABLES
// =====================

bool ventilador = false;
bool riego = false;

WiFiClientSecure client;

// =====================
// TEMPORIZACION
// =====================

unsigned long tiempoAnterior = 0;

const long intervalo = 10000;

// =====================
// WIFI
// =====================

void conectarWiFi() {

    Serial.print("Conectando WiFi");

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {

        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi conectado");

    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    client.setInsecure();
}

// =====================
// FIREBASE
// =====================

void enviarFirebase(float temperatura, float humedad) {

    if (WiFi.status() == WL_CONNECTED) {

        ventilador = temperatura > 30;
        riego = humedad < 60;

        HTTPClient http;

        // =====================
        // DATOS ACTUALES
        // =====================

        DynamicJsonDocument actualDoc(512);

        actualDoc["temperatura"] = temperatura;
        actualDoc["humedad"] = humedad;
        actualDoc["ventilador"] = ventilador;
        actualDoc["riego"] = riego;

        String actualPayload;

        serializeJson(actualDoc, actualPayload);

        String actualURL = String(firebaseHost) + "/actual.json";

        http.begin(client, actualURL);

        http.addHeader("Content-Type", "application/json");

        int actualCode = http.PUT(actualPayload);

        Serial.print("Actual enviado: ");

        Serial.println(actualCode);

        http.end();

        // =====================
        // HISTORICO
        // =====================

        DynamicJsonDocument historialDoc(512);

        historialDoc["temperatura"] = temperatura;
        historialDoc["humedad"] = humedad;
        historialDoc["ventilador"] = ventilador;
        historialDoc["riego"] = riego;

        historialDoc["timestamp"] = millis();

        String historialPayload;

        serializeJson(historialDoc, historialPayload);

        String historialURL = String(firebaseHost) + "/historico.json";

        http.begin(client, historialURL);

        http.addHeader("Content-Type", "application/json");

        int historialCode = http.POST(historialPayload);

        Serial.print("Historico enviado: ");

        Serial.println(historialCode);

        http.end();
    }
}

// =====================
// SETUP
// =====================

void setup() {

    Serial.begin(115200);

    delay(2000);

    dht.begin();

    conectarWiFi();
}

// =====================
// LOOP
// =====================

void loop() {

    unsigned long tiempoActual = millis();

    if (tiempoActual - tiempoAnterior >= intervalo) {

        tiempoAnterior = tiempoActual;

        float humedad = dht.readHumidity();

        float temperatura = dht.readTemperature();

        if (isnan(humedad) || isnan(temperatura)) {

            Serial.println("Error leyendo DHT11");

        } else {

            Serial.println("==============");

            Serial.print("Temperatura: ");

            Serial.println(temperatura);

            Serial.print("Humedad: ");

            Serial.println(humedad);

            enviarFirebase(temperatura, humedad);
        }
    }
}