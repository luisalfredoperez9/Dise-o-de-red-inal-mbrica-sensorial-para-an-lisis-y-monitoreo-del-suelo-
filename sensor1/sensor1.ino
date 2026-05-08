#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>
#include <ModbusMaster.h>

//  NODO
//  Cambiar este número para cada nodo físico:
// Nodo 1 -> #define NODE_ID 1
// Nodo 2 -> #define NODE_ID 2
#define NODE_ID 1  

//  CONFIGURACIÓN DE PINES (ESP32)
// Sensores Analógicos
#define FC28_PIN 34
#define PH_PIN   35
#define EC_PIN   32

// DHT11 ( pin 13 para evitar conflicto con RS485)
#define DHTPIN   13 
#define DHTTYPE  DHT11

// NPK - MAX485 (RS485)
#define MAX485_RE 2
#define MAX485_DE 4 
#define RX_PIN    16
#define TX_PIN    17

// LoRa SX1278 (Pines estándar SPI en ESP32)
#define LORA_SS   18
#define LORA_RST  14
#define LORA_DIO0 26

DHT dht(DHTPIN, DHTTYPE);
ModbusMaster node;

// Control de flujo RS485
void preTransmission() { digitalWrite(MAX485_RE, 1); digitalWrite(MAX485_DE, 1); }
void postTransmission() { digitalWrite(MAX485_RE, 0); digitalWrite(MAX485_DE, 0); }

void setup() {
  Serial.begin(9600);
  dht.begin();

  // Configuración RS485
  pinMode(MAX485_RE, OUTPUT);
  pinMode(MAX485_DE, OUTPUT);
  digitalWrite(MAX485_RE, LOW);
  digitalWrite(MAX485_DE, LOW);

  // Puerto Serial para Sensor NPK
  Serial2.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN); 
  node.begin(1, Serial2);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);

  // Inicialización LoRa SX1278 (Frecuencia 433MHz)
  SPI.begin(5, 19, 27, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  
  if (!LoRa.begin(433E6)) { 
    Serial.println("Error: No se detectó el módulo LoRa");
    while (1);
  }
  
  // Ajustes para mayor estabilidad en la red
  LoRa.setSpreadingFactor(7);           // Equilibrio entre alcance y velocidad
  LoRa.setSignalBandwidth(125E3);       // Ancho de banda estándar
  LoRa.setCodingRate4(5);               // Protección contra errores
  
  Serial.print("Nodo "); Serial.print(NODE_ID); Serial.println(" Iniciado");
}

void loop() {
  // --- LECTURA SENSORES ---
  int humedadSuelo = analogRead(FC28_PIN);
  float tempAire = dht.readTemperature();
  if (isnan(tempAire)) tempAire = 0.0;

  // PH y EC (Ajustar constantes según calibración)
  float ph = (analogRead(PH_PIN) * 14.0) / 4095.0;
  float ec = (analogRead(EC_PIN) * 5.0) / 4095.0;

  // NPK vía Modbus
  int N=0, P=0, K=0;
  uint8_t result = node.readHoldingRegisters(0x001E, 3);
  if (result == node.ku8MBSuccess) {
    N = node.getResponseBuffer(0);
    P = node.getResponseBuffer(1);
    K = node.getResponseBuffer(2);
  }

  // --- FORMATEO DE DATOS PARA EL GATEWAY ---
  // Estilo: "ID:1|H:450|T:25.5|PH:6.5|EC:1.2|N:30|P:15|K:40"
  String paquete = "ID:" + String(NODE_ID) + 
                   "|H:" + String(humedadSuelo) + 
                   "|T:" + String(tempAire, 1) + 
                   "|PH:" + String(ph, 2) + 
                   "|EC:" + String(ec, 2) + 
                   "|N:" + String(N) + 
                   "|P:" + String(P) + 
                   "|K:" + String(K);

  // --- ENVÍO POR LORA ---
  Serial.print("Enviando paquete: "); Serial.println(paquete);
  
  LoRa.beginPacket();
  LoRa.print(paquete);
  LoRa.endPacket();

  delay(10000); 
}