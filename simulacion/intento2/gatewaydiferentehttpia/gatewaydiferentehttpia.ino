#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <LoRa.h>
#include <SD.h>
const char* ssid = "WSN_AGRICOLA";
const char* password = "12345678";

WebServer server(80);
int humedadNodo1, humedadNodo2;
float tempNodo1, tempNodo2;
float phNodo1, phNodo2;
float ecNodo1, ecNodo2;

String datosNodo1 = "Sin datos";
String datosNodo2 = "Sin datos";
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

String colorPH(float p) {
  if (p >= 5.8 && p <= 7.5) return "green";
  if (p >= 5.5) return "orange";
  return "red";
}

String colorEC(float e) {
  if (e < 2.0) return "green";
  if (e < 4.0) return "orange";
  return "red";
}

String colorTemp(float t) {
  if (t >= 18 && t <= 30) return "green";
  if (t >= 15) return "orange";
  return "red";
}
String comparar(String var, float n1, float n2) {
  if (abs(n1 - n2) < 5) return var + ": Condiciones similares";
  if (n1 > n2) return var + ": Nodo 1 mayor";
  return var + ": Nodo 2 mayor";
}
void setup() {
  Serial.begin(9600);

  WiFi.softAP(ssid, password);
  server.on("/", handleRoot);
  Serial.println("Punto de Acceso iniciado");
  Serial.print("Dirección IP para conectar: ");
  Serial.println(WiFi.softAPIP()); // Esto imprimirá 192.168.4.1 por defecto
  server.begin();

  SD.begin();

  SPI.begin(5, 19, 27, 18);
  LoRa.setPins(18, 14, 26);
  LoRa.begin(915E6);

  Serial.println("Gateway iniciado");
}
void loop() {
  server.handleClient();

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String data = "";
    while (LoRa.available()) data += (char)LoRa.read();

    File f = SD.open("/datos.csv", FILE_APPEND);
    if (f) { f.println(data); f.close(); }

    int id = data.substring(0,1).toInt();

    int idx1 = data.indexOf(',');
    int idx2 = data.indexOf(',', idx1+1);
    int idx3 = data.indexOf(',', idx2+1);
    int idx4 = data.indexOf(',', idx3+1);
    int idx5 = data.indexOf(',', idx4+1);

    if (id == 1) {
      humedadNodo1 = data.substring(idx1+1, idx2).toInt();
      tempNodo1 = data.substring(idx2+1, idx3).toFloat();
      phNodo1 = data.substring(idx4+1, idx5).toFloat();
      ecNodo1 = data.substring(idx5+1).toFloat();
      datosNodo1 = data;
    }

    if (id == 2) {
      humedadNodo2 = data.substring(idx1+1, idx2).toInt();
      tempNodo2 = data.substring(idx2+1, idx3).toFloat();
      phNodo2 = data.substring(idx4+1, idx5).toFloat();
      ecNodo2 = data.substring(idx5+1).toFloat();
      datosNodo2 = data;
    }
  }
}
void handleRoot() {
  String html = "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>";
  html += "body { font-family: Arial; background: #f4f4f4; text-align: center; }";
  html += ".container { display: flex; flex-wrap: wrap; justify-content: center; }";
  html += ".card { background: white; padding: 20px; margin: 10px; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); width: 300px; }";
  html += "h1 { color: #2e7d32; }";
  html += ".status { font-weight: bold; font-size: 1.2em; padding: 5px; border-radius: 5px; color: white; }";
  html += ".red { background: #e53935; } .orange { background: #fb8c00; } .green { background: #43a047; }";
  html += "</style></head><body>";

  html += "<h1>🌱 WSN Agrícola - Maíz</h1>";
  html += "<div class='container'>";

  // Tarjeta Nodo 1
  html += "<div class='card'><h2>Nodo 1</h2>";
  html += "<p class='status " + colorHumedad(humedadNodo1) + "'>" + estadoHumedad(humedadNodo1) + "</p>";
  html += "<p>🌡️ Temp: " + String(tempNodo1, 1) + "°C</p>";
  html += "<p>🧪 pH: " + String(phNodo1, 2) + " | ⚡ EC: " + String(ecNodo1, 2) + "</p>";
  html += "<hr><b>" + necesidadRiego(humedadNodo1) + "</b></div>";

  // Tarjeta Nodo 2
  html += "<div class='card'><h2>Nodo 2</h2>";
  html += "<p class='status " + colorHumedad(humedadNodo2) + "'>" + estadoHumedad(humedadNodo2) + "</p>";
  html += "<p>🌡️ Temp: " + String(tempNodo2, 1) + "°C</p>";
  html += "<p>🧪 pH: " + String(phNodo2, 2) + " | ⚡ EC: " + String(ecNodo2, 2) + "</p>";
  html += "<hr><b>" + necesidadRiego(humedadNodo2) + "</b></div>";
  html += "</div>";

  html += "</div>"; // Cierre container
  
  html += "<div class='card' style='width: 80%; margin: 20px auto;'>";
  html += "<h3>📊 Análisis Comparativo</h3>";
  html += "<p>" + comparar("Humedad", humedadNodo1, humedadNodo2) + "</p>";
  html += "<p>" + comparar("pH", phNodo1, phNodo2) + "</p>";
  html += "</div>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}