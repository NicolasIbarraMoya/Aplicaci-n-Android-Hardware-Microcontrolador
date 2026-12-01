#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <HCSR04.h>

UltraSonicDistanceSensor distanceSensor(32, 34);

#define WIFI_SSID "Nico Wifi"
#define WIFI_PASSWORD "Ratpt011"
#define API_KEY "AIzaSyC3Uo_7eEe45S8fegBV8A2_HiqU3KXjRZM"
#define DATABASE_URL "arduino-267e5-default-rtdb.firebaseio.com"
#define DATABASE_SECRET "mdY4MLObtnNQiRiVfqYL5rHmzjlmdyDvhDcmnmbC"

FirebaseAuth auth;
FirebaseConfig config;
FirebaseData fbdo;

float distancia = 0;

bool ledActivo = true;
bool estadoLed = false;

int limiteMuyCerca = 10;
int limiteCerca = 20;
int limiteMedio = 50;
int distanciaMax = 100;

int intervaloMuyCerca = 100;
int intervaloCerca = 200;
int intervaloMedio = 500;
int intervaloLejos = 1000;

unsigned long ultimoEnvio = 0;
unsigned long ultimaLectura = 0;
unsigned long ultimoParpadeo = 0;
unsigned long ultimaMedicion = 0;
unsigned long ultimaConfiguracion = 0;

const unsigned long SEND_PERIOD = 500;
const unsigned long CONTROL_PERIOD = 1000;
const unsigned long SENSOR_PERIOD = 100;
const unsigned long CONFIG_PERIOD = 2000;

void setup() {

  Serial.begin(115200);

  pinMode(25, OUTPUT);
  digitalWrite(25, LOW);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Conectando a WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Conexion establecida");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.tokens.legacy_token = DATABASE_SECRET;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Firebase.RTDB.setFloat(&fbdo, "/ESP32/distancia", 0);

}

void loop() {

  unsigned long ahora = millis();

  if (ahora - ultimaMedicion >= SENSOR_PERIOD) {

    ultimaMedicion = ahora;

    distancia = distanceSensor.measureDistanceCm();

    Serial.print("Distancia: ");
    Serial.print(distancia);
    Serial.println(" cm");
  }

  if (ahora - ultimoEnvio >= SEND_PERIOD) {

    ultimoEnvio = ahora;

    if (Firebase.ready() &&
        WiFi.status() == WL_CONNECTED &&
        distancia > 0) {

      if (Firebase.RTDB.setFloat(
        &fbdo,
        "/ESP32/distancia",
        distancia
      )) {

        Serial.println("Distancia enviada");

      } else {

        Serial.println(fbdo.errorReason());
      }
    }
  }

  if (ahora - ultimaLectura >= CONTROL_PERIOD) {

    ultimaLectura = ahora;

    if (Firebase.ready() &&
        WiFi.status() == WL_CONNECTED) {

      if (Firebase.RTDB.getBool(
        &fbdo,
        "/ESP32/ledActivo"
      )) {

        ledActivo = fbdo.boolData();

        Serial.print("LED habilitado: ");
        Serial.println(ledActivo);
      }
    }
  }

  if (ahora - ultimaConfiguracion >= CONFIG_PERIOD) {

    ultimaConfiguracion = ahora;

    leerConfiguracionFirebase();
  }

  controlarLED();

}

void leerConfiguracionFirebase() {

  if (!Firebase.ready() ||
      WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (Firebase.RTDB.getJSON(&fbdo, "/ESP32/config")) {

    FirebaseJson &json = fbdo.jsonObject();
    FirebaseJsonData dato;

    if (json.get(dato, "limiteMuyCerca"))
      limiteMuyCerca = dato.intValue;

    if (json.get(dato, "limiteCerca"))
      limiteCerca = dato.intValue;

    if (json.get(dato, "limiteMedio"))
      limiteMedio = dato.intValue;

    if (json.get(dato, "distanciaMax"))
      distanciaMax = dato.intValue;

    if (json.get(dato, "intervaloMuyCerca"))
      intervaloMuyCerca = dato.intValue;

    if (json.get(dato, "intervaloCerca"))
      intervaloCerca = dato.intValue;

    if (json.get(dato, "intervaloMedio"))
      intervaloMedio = dato.intValue;

    if (json.get(dato, "intervaloLejos"))
      intervaloLejos = dato.intValue;

    Serial.println("Configuracion actualizada");

  } else {

    Serial.print("Error configuracion: ");
    Serial.println(fbdo.errorReason());
  }
}

void controlarLED() {

  if (!ledActivo ||
      distancia <= 0 ||
      distancia > distanciaMax) {

    digitalWrite(25, LOW);
    estadoLed = false;

    return;
  }

  unsigned long intervalo;

  if (distancia <= limiteMuyCerca) {

    intervalo = intervaloMuyCerca;

  }
  else if (distancia <= limiteCerca) {

    intervalo = intervaloCerca;

  }
  else if (distancia <= limiteMedio) {

    intervalo = intervaloMedio;

  }
  else {

    intervalo = intervaloLejos;

  }

  if (millis() - ultimoParpadeo >= intervalo) {

    ultimoParpadeo = millis();

    estadoLed = !estadoLed;

    digitalWrite(25, estadoLed);
  }
}