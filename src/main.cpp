#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// =====================================================
// DHT11
// =====================================================

#define DHTPIN 27
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// =====================================================
// SENSOR HUMEDAD SUELO FC-28
// =====================================================

#define SENSOR_SUELO 26

// =====================================================
// BOMBA
// =====================================================

#define BOMBA 16

// =====================================================
// WIFI
// =====================================================

const char* ssid = "AndresT";
const char* password = "andres21";

// =====================================================
// FIREBASE
// =====================================================

const char* firebaseHost =
"https://proyectotomates-a9525-default-rtdb.firebaseio.com";

// =====================================================
// VARIABLES
// =====================================================

bool ventilador = false;
bool riego = false;

WiFiClientSecure client;

// =====================================================
// TEMPORIZACION NO BLOQUEANTE
// =====================================================

unsigned long tiempoAnterior = 0;

const long intervalo = 10000;

// =====================================================
// CONEXION WIFI
// =====================================================

void conectarWiFi() {

    Serial.println("Conectando WiFi...");

    WiFi.disconnect();

    delay(1000);

    WiFi.begin(ssid, password);

    int intentos = 0;

    while (WiFi.status() != WL_CONNECTED &&
           intentos < 20) {

        delay(500);

        Serial.print(".");

        intentos++;
    }

    if (WiFi.status() == WL_CONNECTED) {

        Serial.println("\nWiFi conectado");

        Serial.print("IP: ");

        Serial.println(WiFi.localIP());

        client.setInsecure();

    } else {

        Serial.println("\nError WiFi");
    }
}

// =====================================================
// LEER HUMEDAD SUELO
// =====================================================

int leerHumedadSuelo() {

    int valorADC = analogRead(SENSOR_SUELO);

    Serial.print("ADC REAL: ");

    Serial.println(valorADC);

    // =============================================
    // CALIBRACION
    // 1023 = seco
    // 380 = mojado
    // =============================================

    int humedadSuelo = map(
        valorADC,
        1023,
        380,
        0,
        100
    );

    humedadSuelo = constrain(
        humedadSuelo,
        0,
        100
    );

    return humedadSuelo;
}

// =====================================================
// FIREBASE
// =====================================================

void enviarFirebase(float temperatura,
                    float humedad,
                    int humedadSuelo) {

    if (WiFi.status() == WL_CONNECTED) {

        HTTPClient http;

        // =============================================
        // LOGICA TEMPERATURA
        // =============================================

        ventilador = temperatura > 30;

        // =============================================
        // DATOS ACTUALES
        // =============================================

        DynamicJsonDocument actualDoc(1024);

        actualDoc["temperatura"] = temperatura;

        actualDoc["humedad"] = humedad;

        actualDoc["humedad_suelo"] = humedadSuelo;

        actualDoc["ventilador"] = ventilador;

        actualDoc["riego"] = riego;

        String actualPayload;

        serializeJson(actualDoc, actualPayload);

        String actualURL =
        String(firebaseHost) + "/actual.json";

        http.begin(client, actualURL);

        http.addHeader(
            "Content-Type",
            "application/json"
        );

        int actualCode =
        http.PUT(actualPayload);

        Serial.print("Actual enviado: ");

        Serial.println(actualCode);

        http.end();

        // =============================================
        // HISTORICO
        // =============================================

        DynamicJsonDocument historialDoc(1024);

        historialDoc["temperatura"] = temperatura;

        historialDoc["humedad"] = humedad;

        historialDoc["humedad_suelo"] = humedadSuelo;

        historialDoc["ventilador"] = ventilador;

        historialDoc["riego"] = riego;

        historialDoc["timestamp"] = millis();

        String historialPayload;

        serializeJson(
            historialDoc,
            historialPayload
        );

        String historialURL =
        String(firebaseHost) + "/historico.json";

        http.begin(client, historialURL);

        http.addHeader(
            "Content-Type",
            "application/json"
        );

        int historialCode =
        http.POST(historialPayload);

        Serial.print("Historico enviado: ");

        Serial.println(historialCode);

        http.end();
    }
}

// =====================================================
// SETUP
// =====================================================

void setup() {

    Serial.begin(115200);

    delay(2000);

    dht.begin();

    pinMode(BOMBA, OUTPUT);

    digitalWrite(BOMBA, LOW);

    conectarWiFi();
}

// =====================================================
// LOOP
// =====================================================

void loop() {

    unsigned long tiempoActual = millis();

    if (tiempoActual - tiempoAnterior >= intervalo) {

        tiempoAnterior = tiempoActual;

        float humedad =
        dht.readHumidity();

        float temperatura =
        dht.readTemperature();

        int humedadSuelo =
        leerHumedadSuelo();

        // =============================================
        // LOGICA RIEGO
        // =============================================

        if (humedadSuelo < 40) {

            riego = true;

            digitalWrite(BOMBA, HIGH);

        } else {

            riego = false;

            digitalWrite(BOMBA, LOW);
        }

        if (isnan(humedad) ||
            isnan(temperatura)) {

            Serial.println(
                "Error leyendo DHT11"
            );

        } else {

            Serial.println(
                "===================="
            );

            Serial.print("Temperatura: ");

            Serial.println(temperatura);

            Serial.print(
                "Humedad Ambiente: "
            );

            Serial.println(humedad);

            Serial.print(
                "Humedad Suelo: "
            );

            Serial.print(humedadSuelo);

            Serial.println(" %");

            Serial.print("Riego: ");

            if (riego) {

                Serial.println("ON");

            } else {

                Serial.println("OFF");
            }

            enviarFirebase(
                temperatura,
                humedad,
                humedadSuelo
            );
        }
    }
}