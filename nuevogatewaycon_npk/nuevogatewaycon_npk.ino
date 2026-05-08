#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <LoRa.h>
#include <SD.h>

// --- CONFIGURACIÓN WIFI ---
const char* ssid = "WSN_AGRICOLA"; 
const char* password = "12345678"; 
WebServer server(80);

// --- VARIABLES GLOBALES ---
int humedadNodo1, nNodo1, pNodo1, kNodo1;
float tempNodo1, phNodo1, ecNodo1;
int humedadNodo2, nNodo2, pNodo2, kNodo2;
float tempNodo2, phNodo2, ecNodo2;

// --- FUNCIÓN PARA EXTRAER DATOS DEL PAQUETE LORA ---
// Esta función es la que permite leer el formato "ID:1|H:450..."
float extraerValor(String data, String etiqueta) {
  int posEtiqueta = data.indexOf(etiqueta);
  if (posEtiqueta == -1) return 0;
  int inicio = posEtiqueta + etiqueta.length();
  int fin = data.indexOf("|", inicio);
  if (fin == -1) fin = data.length();
  return data.substring(inicio, fin).toFloat();
}

// --- TUS FUNCIONES DE LÓGICA DE INTERFAZ (Mantenidas) ---
String estadoHumedad(int v) {
  if (v < 1500) return "Suelo seco";
  if (v < 3000) return "Humedad media";
  return "Suelo humedo";
}
String necesidadRiego(int v) {
  if (v < 1500) return "RIEGO NECESARIO";
  return "Riego no necesario";
}
String colorHumedad(int v) {
  if (v < 1500) return "red";
  if (v < 3000) return "orange";
  return "green";
}
String colorNPK(int valor) {
  if (valor < 20) return "red";
  if (valor < 40) return "orange";
  return "green";
}
String recomendacionMaiz(int n, int p, int k) {
  String r = "";
  if (n < 30) r += "Deficiencia de Nitrógeno. Aplicar fertilizante nitrogenado.<br>";
  if (p < 25) r += "Deficiencia de Fosforo. Aplicar fertilizante fosfatado.<br>";
  if (k < 40) r += "Deficiencia de Potasio. Aplicar fertilizante potasico.<br>";
  if (r == "") r = "Niveles adecuados para cultivo de maiz.";
  return r;
}
String comparar(String var, float n1, float n2) {
  if (abs(n1 - n2) < 5) return var + ": Condiciones similares";
  if (n1 > n2) return var + ": Nodo 1 mayor";
  return var + ": Nodo 2 mayor";
}

void setup() {
  Serial.begin(9600);
  
  // Iniciar AP (Punto de acceso)
  WiFi.softAP(ssid, password);
  Serial.print("IP del Gateway: "); Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.begin();
  
  // Iniciar SD si está conectada
  if(!SD.begin()){ Serial.println("SD no detectada"); }

  // --- CONFIGURACIÓN LORA SX1278 ---
  SPI.begin(5, 19, 27, 18);
  LoRa.setPins(18, 14, 26);
  if (!LoRa.begin(433E6)) { // Ajustado a 433MHz para SX1278
    Serial.println("Error al iniciar LoRa");
    while (1);
  }
  Serial.println("Gateway Listo.");
}

void loop() {
  server.handleClient();
  
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String data = "";
    while (LoRa.available()) data += (char)LoRa.read();
    
    // Guardar en SD
    File f = SD.open("/datos.csv", FILE_APPEND);
    if (f) { f.println(data); f.close(); }

    // Procesar datos según ID usando la nueva función extraerValor
    int id = (int)extraerValor(data, "ID:");
    
    if (id == 1) {
      humedadNodo1 = (int)extraerValor(data, "H:");
      tempNodo1    = extraerValor(data, "T:");
      phNodo1      = extraerValor(data, "PH:");
      ecNodo1      = extraerValor(data, "EC:");
      nNodo1       = (int)extraerValor(data, "N:");
      pNodo1       = (int)extraerValor(data, "P:");
      kNodo1       = (int)extraerValor(data, "K:");
    } else if (id == 2) {
      humedadNodo2 = (int)extraerValor(data, "H:");
      tempNodo2    = extraerValor(data, "T:");
      phNodo2      = extraerValor(data, "PH:");
      ecNodo2      = extraerValor(data, "EC:");
      nNodo2       = (int)extraerValor(data, "N:");
      pNodo2       = (int)extraerValor(data, "P:");
      kNodo2       = (int)extraerValor(data, "K:");
    }
  }
}

// --- TU INTERFAZ WEB ORIGINAL ---
void handleRoot() {
  String html = "<html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>";
  html += "body { font-family: Arial; background: #f4f4f4; text-align: center; }";
  html += ".container { display: flex; flex-wrap: wrap; justify-content: center; }";
  html += ".card { background: white; padding: 20px; margin: 10px; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); width: 320px; }";
  html += ".status { font-weight: bold; padding: 5px; border-radius: 5px; color: white; margin: 5px 0; }";
  html += ".red { background: #e53935; }";
  html += ".orange { background: #fb8c00; }";
  html += ".green { background: #43a047; }";
  html += "hr { border: 0.5px solid #eee; }";
  html += "</style></head><body>";

  html += "<h1>🌱 WSN CULTIVO 🌽 MAIZ 🌱</h1>";
  html += "<div class='container'>";
  
  // Nodo 1
  html += "<div class='card'><h2>Nodo 1</h2>";
  html += "<p class='status " + colorHumedad(humedadNodo1) + "'>" + estadoHumedad(humedadNodo1) + "</p>";
  html += "<p>🌡️ Temp: " + String(tempNodo1,1) + " C</p>";
  html += "<p>🧪 pH: " + String(phNodo1,2) + " | ⚡ EC: " + String(ecNodo1,2) + "</p>";
  html += "<p class='status " + colorNPK(nNodo1) + "'>N: " + String(nNodo1) + " mg/kg</p>";
  html += "<p class='status " + colorNPK(pNodo1) + "'>P: " + String(pNodo1) + " mg/kg</p>";
  html += "<p class='status " + colorNPK(kNodo1) + "'>K: " + String(kNodo1) + " mg/kg</p>";
  html += "<hr><b>💦 "+ necesidadRiego(humedadNodo1) + "</b>";
  html += "<hr><b>Recomendacion:</b><br>" + recomendacionMaiz(nNodo1,pNodo1,kNodo1);
  html += "</div>";

  // Nodo 2
  html += "<div class='card'><h2>Nodo 2</h2>";
  html += "<p class='status " + colorHumedad(humedadNodo2) + "'>" + estadoHumedad(humedadNodo2) + "</p>";
  html += "<p>🌡️ Temp: " + String(tempNodo2,1) + " C</p>";
  html += "<p>🧪 pH: " + String(phNodo2,2) + " | ⚡ EC: " + String(ecNodo2,2) + "</p>";
  html += "<p class='status " + colorNPK(nNodo2) + "'>N: " + String(nNodo2) + " mg/kg</p>";
  html += "<p class='status " + colorNPK(pNodo2) + "'>P: " + String(pNodo2) + " mg/kg</p>";
  html += "<p class='status " + colorNPK(kNodo2) + "'>K: " + String(kNodo2) + " mg/kg</p>";
  html += "<hr><b>💦 "+ necesidadRiego(humedadNodo2) + "</b>";
  html += "<hr><b>Recomendacion:</b><br>" + recomendacionMaiz(nNodo2,pNodo2,kNodo2);
  html += "</div>";

  html += "</div>"; // Fin container

  // Análisis Comparativo
  html += "<div class='card' style='width:80%; margin:20px auto;'>";
  html += "<h3>📊 Analisis Comparativo</h3>";
  html += "<p>💦 " + comparar("Humedad", humedadNodo1, humedadNodo2) + "</p>";
  html += "<p>🧪 " + comparar("Nitrógeno", nNodo1, nNodo2) + "</p>";
  html += "<p>🧪 " + comparar("Fósforo", pNodo1, pNodo2) + "</p>";
  html += "<p>🧪 " + comparar("Potasio", kNodo1, kNodo2) + "</p>";
  html += "</div>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}
