// codigo de envio datos a supabase con mantenimiento de memoria y wifi
// ESPSupabase https://github.com/jhagas/ESPSupabase
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPSupabase.h>
#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

// DEFINICION DE PINES DHT11 - SENSOR 1
#define DHTPIN 14
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// DEFINICION DE PINES DHT11 - SENSOR 2
#define DHTPIN2 27
#define DHTTYPE2 DHT11
DHT dht2(DHTPIN2, DHTTYPE2);

// Configuración Supabase
String supabase_url = "SUPABASE_URL";
String anon_key = "SUPABASE_ANON_KEY";
String table = "Data";

// WiFi credentials
const char* ssid = "WIFI_NAME";
const char* password = "WIFI_PASSWORD";

// Objeto Supabase
Supabase db;

// NTP Client
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP);

// Variables de tiempo
String formattedDate;
String dayStamp;
String hourStamp;
String minuteStamp;

// Variables para gestión de memoria y reinicio automático
unsigned long bootTime = 0;
const unsigned long RESTART_INTERVAL = 24UL * 60UL * 60UL * 1000UL; // 24 horas en ms
const unsigned long MEMORY_CHECK_INTERVAL = 10UL * 60UL * 1000UL;   // 10 minutos
const size_t MIN_FREE_HEAP = 20000; // Mínima memoria libre (20KB)
unsigned long lastMemoryCheck = 0;
unsigned long lastRestartMessage = 0;
int consecutiveErrors = 0;
const int MAX_CONSECUTIVE_ERRORS = 5;

// Función mejorada para conectar WiFi
bool connectWiFi() {
  Serial.println("=== DIAGNÓSTICO WiFi ===");

  WiFi.disconnect(true);
  delay(1000);
  WiFi.mode(WIFI_OFF);
  delay(1000);
  WiFi.mode(WIFI_STA);
  delay(1000);

  WiFi.setAutoConnect(true);
  WiFi.setAutoReconnect(true);

  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  Serial.println("Escaneando redes WiFi...");
  int n = WiFi.scanNetworks();
  bool networkFound = false;

  if (n == 0) {
    Serial.println("No se encontraron redes WiFi");
    return false;
  }

  Serial.println("Redes encontradas:");
  for (int i = 0; i < n; ++i) {
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(WiFi.SSID(i));
    Serial.print(" (");
    Serial.print(WiFi.RSSI(i));
    Serial.print("dBm) ");
    Serial.println((WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "Abierta" : "Protegida");

    if (WiFi.SSID(i) == ssid) {
      networkFound = true;
      Serial.println("-> ¡Red objetivo encontrada!");
    }
  }

  if (!networkFound) {
    Serial.println("ERROR: Red WiFi no encontrada");
    return false;
  }

  Serial.print("Conectando a WiFi");
  WiFi.begin(ssid, password);

  unsigned long startTime = millis();
  const unsigned long timeout = 30000;
  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && (millis() - startTime) < timeout) {
    delay(500);
    Serial.print(".");
    attempts++;

    if (attempts % 10 == 0) {
      Serial.println();
      Serial.print("Estado WiFi: ");

      switch (WiFi.status()) {
        case WL_IDLE_STATUS:
          Serial.println("WL_IDLE_STATUS");
          break;
        case WL_NO_SSID_AVAIL:
          Serial.println("WL_NO_SSID_AVAIL - Red no disponible");
          return false;
        case WL_SCAN_COMPLETED:
          Serial.println("WL_SCAN_COMPLETED");
          break;
        case WL_CONNECTED:
          Serial.println("WL_CONNECTED");
          break;
        case WL_CONNECT_FAILED:
          Serial.println("WL_CONNECT_FAILED - Contraseña incorrecta o error de conexión");
          return false;
        case WL_CONNECTION_LOST:
          Serial.println("WL_CONNECTION_LOST");
          break;
        case WL_DISCONNECTED:
          Serial.println("WL_DISCONNECTED");
          break;
        default:
          Serial.print("Estado desconocido: ");
          Serial.println(WiFi.status());
          break;
      }
      Serial.print("Reintentando");
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ ¡Conectado a WiFi!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Gateway: ");
    Serial.println(WiFi.gatewayIP());
    Serial.print("DNS: ");
    Serial.println(WiFi.dnsIP());
    Serial.print("RSSI: ");
    Serial.println(WiFi.RSSI());
    return true;
  } else {
    Serial.println("\n✗ Error: Timeout conectando a WiFi");
    return false;
  }
}

// Monitoreo de memoria y salud del sistema
void checkSystemHealth() {
  size_t freeHeap = ESP.getFreeHeap();
  size_t totalHeap = ESP.getHeapSize();
  size_t usedHeap = totalHeap - freeHeap;
  float memoryUsage = (float)usedHeap / totalHeap * 100;

  Serial.println("=== ESTADO DEL SISTEMA ===");
  Serial.print("Memoria libre: ");
  Serial.print(freeHeap);
  Serial.println(" bytes");
  Serial.print("Uso de memoria: ");
  Serial.print(memoryUsage, 1);
  Serial.println("%");
  Serial.print("Uptime: ");
  Serial.print((millis() - bootTime) / 1000 / 60);
  Serial.println(" minutos");
  Serial.print("WiFi RSSI: ");
  Serial.println(WiFi.RSSI());
  Serial.println("========================");

  if (freeHeap < MIN_FREE_HEAP) {
    Serial.println("⚠ ALERTA: Memoria baja detectada!");
    Serial.println("Ejecutando limpieza de memoria...");
    esp_restart();
  }

  size_t maxAllocHeap = ESP.getMaxAllocHeap();
  if (maxAllocHeap < freeHeap * 0.8) {
    Serial.println("⚠ Fragmentación de memoria detectada");
  }
}

// Reinicio programado cada 24 horas
void checkScheduledRestart() {
  unsigned long uptime = millis() - bootTime;

  if (uptime >= RESTART_INTERVAL) {
    Serial.println("=== REINICIO PROGRAMADO ===");
    Serial.println("Han pasado 24 horas, reiniciando sistema...");
    Serial.print("Uptime total: ");
    Serial.print(uptime / 1000 / 60 / 60);
    Serial.println(" horas");
    Serial.println("Motivo: Mantenimiento preventivo");
    delay(2000);
    ESP.restart();
  }

  if (uptime - lastRestartMessage >= 60UL * 60UL * 1000UL) {
    unsigned long nextRestart = RESTART_INTERVAL - uptime;
    Serial.print("Próximo reinicio en: ");
    Serial.print(nextRestart / 1000 / 60 / 60);
    Serial.print(" horas y ");
    Serial.print((nextRestart / 1000 / 60) % 60);
    Serial.println(" minutos");
    lastRestartMessage = uptime;
  }
}

void setup() {
  Serial.begin(9600);
  Serial.println("\n=== INICIANDO ESP32 ===");

  // Inicializar ambos DHT11
  dht.begin();
  dht2.begin();
  Serial.println("✓ DHT11 Sensor 1 inicializado (PIN 14)");
  Serial.println("✓ DHT11 Sensor 2 inicializado (PIN 27)");

  // Intentar conectar a WiFi con reintentos
  int wifiAttempts = 0;
  const int maxWifiAttempts = 3;

  while (wifiAttempts < maxWifiAttempts) {
    Serial.print("Intento de conexión WiFi ");
    Serial.print(wifiAttempts + 1);
    Serial.print("/");
    Serial.println(maxWifiAttempts);

    if (connectWiFi()) {
      break;
    }

    wifiAttempts++;
    if (wifiAttempts < maxWifiAttempts) {
      Serial.println("Esperando 5 segundos antes del siguiente intento...");
      delay(5000);
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERROR CRÍTICO: No se pudo conectar a WiFi después de múltiples intentos");
    Serial.println("Verificar:");
    Serial.println("1. Nombre de red (SSID) correcto");
    Serial.println("2. Contraseña correcta");
    Serial.println("3. Red WiFi disponible y funcionando");
    Serial.println("4. Distancia al router");
    Serial.println("5. Configuración del router (WPA2/WPA3)");
    Serial.println("\nReiniciando en 10 segundos...");
    delay(10000);
    ESP.restart();
  }

  // Inicializar Supabase
  db.begin(supabase_url, anon_key);
  Serial.println("✓ Supabase inicializado");

  Serial.println("✓ WiFi conectado, asumiendo conectividad a internet");

  // Inicializar NTP Client
  timeClient.begin();
  timeClient.setTimeOffset(-18000); // Colombia -5h
  Serial.println("✓ NTP Client inicializado");

  Serial.println("Sincronizando hora inicial...");
  int ntpAttempts = 0;
  while (!timeClient.update() && ntpAttempts < 5) {
    timeClient.forceUpdate();
    delay(2000);
    ntpAttempts++;
  }

  if (ntpAttempts < 5) {
    Serial.print("✓ Hora sincronizada: ");
    Serial.println(timeClient.getFormattedDate());
  } else {
    Serial.println("⚠ No se pudo sincronizar hora inicial");
  }

  Serial.println("=== SISTEMA INICIADO CORRECTAMENTE ===");
  Serial.println("Enviando datos cada minuto a Supabase...");
  Serial.println("Reinicio automático programado cada 24 horas");
  Serial.println("Sensores: DHT11 (PIN 14) + DHT11 (PIN 27)");

  bootTime = millis();

  Serial.print("Memoria libre inicial: ");
  Serial.print(ESP.getFreeHeap());
  Serial.println(" bytes");
  Serial.print("Memoria total: ");
  Serial.print(ESP.getHeapSize());
  Serial.println(" bytes");

  Serial.println("======================================");
}

void loop() {
  // Verificar reinicio programado
  checkScheduledRestart();

  // Monitoreo de memoria cada 10 minutos
  unsigned long currentTime = millis();
  if (currentTime - lastMemoryCheck >= MEMORY_CHECK_INTERVAL) {
    checkSystemHealth();
    lastMemoryCheck = currentTime;
  }

  // Verificar estado de WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠ WiFi desconectado. Reintentando...");
    if (!connectWiFi()) {
      Serial.println("Error reconectando WiFi. Reiniciando...");
      delay(5000);
      ESP.restart();
    }
  }

  static unsigned long lastSensorRead = 0;

  // Enviar datos cada 60 segundos
  if (currentTime - lastSensorRead >= 60000) {

    // Actualizar hora NTP
    Serial.println("Actualizando hora...");
    int ntpAttempts = 0;
    while (!timeClient.update() && ntpAttempts < 3) {
      timeClient.forceUpdate();
      delay(1000);
      ntpAttempts++;
    }

    if (ntpAttempts >= 3) {
      Serial.println("⚠ No se pudo actualizar la hora");
    }

    // Obtener fecha y hora
    formattedDate = timeClient.getFormattedDate();
    int splitT = formattedDate.indexOf("T");

    dayStamp = formattedDate.substring(0, splitT);
    String fullTime = formattedDate.substring(splitT + 1, formattedDate.length() - 1);
    hourStamp = fullTime.substring(0, 2);
    minuteStamp = fullTime.substring(3, 5);

    // Leer sensor DHT11 - Sensor 1 (PIN 14)
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // Leer sensor DHT11 - Sensor 2 (PIN 27)
    float h2 = dht2.readHumidity();
    float t2 = dht2.readTemperature();

    // Verificar lecturas válidas del Sensor 1
    if (isnan(h) || isnan(t)) {
      Serial.println("Error al leer del sensor DHT11 (PIN 14)!");
      consecutiveErrors++;
      Serial.print("Errores consecutivos: ");
      Serial.println(consecutiveErrors);

      if (consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        Serial.println("⚠ DEMASIADOS ERRORES CONSECUTIVOS");
        Serial.println("Reiniciando sistema por seguridad...");
        delay(2000);
        ESP.restart();
      }

      lastSensorRead = currentTime;
      return;
    }

    // Verificar lecturas del Sensor 2
    if (isnan(h2) || isnan(t2)) {
      Serial.println("⚠ Error al leer del sensor DHT11 (PIN 27)!");
    }

    // Reset contador de errores si Sensor 1 leyó bien
    consecutiveErrors = 0;

    // Construir JSON
    JsonDocument doc;
    doc["date"] = dayStamp;
    doc["hours"] = hourStamp;
    doc["minutes"] = minuteStamp;
    doc["temperatureC"] = round(t * 100) / 100.0;
    doc["humidityporc"] = h;

    // Sensor 2: 
    if (!isnan(t2) && !isnan(h2)) {
      doc["temperatureC2"] = round(t2 * 100) / 100.0;
      doc["humidityporc2"] = h2;
    } else {
      doc["temperatureC2"] = nullptr;
      doc["humidityporc2"] = nullptr;
    }

    String jsonString;
    serializeJson(doc, jsonString);

    Serial.println("=== ENVIANDO DATOS A SUPABASE ===");
    Serial.print("Fecha: ");
    Serial.println(dayStamp);
    Serial.print("Hora: ");
    Serial.print(hourStamp);
    Serial.print(":");
    Serial.println(minuteStamp);

    // DHT11 Sensor 1
    Serial.println("--- DHT11 Sensor 1 (PIN 14) ---");
    Serial.print("Temperatura: ");
    Serial.print(t);
    Serial.println("°C");
    Serial.print("Humedad: ");
    Serial.print(h);
    Serial.println("%");

    // DHT11 Sensor 2
    Serial.println("--- DHT11 Sensor 2 (PIN 27) ---");
    if (!isnan(t2) && !isnan(h2)) {
      Serial.print("Temperatura: ");
      Serial.print(t2);
      Serial.println("°C");
      Serial.print("Humedad: ");
      Serial.print(h2);
      Serial.println("%");
    } else {
      Serial.println("Error en lectura de DHT11 Sensor 2");
    }

    Serial.print("JSON: ");
    Serial.println(jsonString);

    // Insertar en Supabase
    bool upsert = false;
    int responseCode = db.insert(table, jsonString, upsert);

    Serial.print("Código de respuesta: ");
    Serial.println(responseCode);

    if (responseCode == 201) {
      Serial.println("✓ Datos enviados correctamente a Supabase!");
      consecutiveErrors = 0;
    } else {
      Serial.println("✗ Error al enviar datos a Supabase");
      consecutiveErrors++;
      Serial.print("Errores consecutivos: ");
      Serial.println(consecutiveErrors);

      if (consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        Serial.println("⚠ DEMASIADOS ERRORES DE CONEXIÓN");
        Serial.println("Reiniciando sistema...");
        delay(2000);
        ESP.restart();
      }

      Serial.println("Verifica tu configuración de Supabase:");
      Serial.println("- URL correcta");
      Serial.println("- Clave anon correcta");
      Serial.println("- Tabla existe");
      Serial.println("- Columnas coinciden");
    }

    db.urlQuery_reset();
    lastSensorRead = currentTime;
    Serial.println("==================================");
  }

  delay(100);
}