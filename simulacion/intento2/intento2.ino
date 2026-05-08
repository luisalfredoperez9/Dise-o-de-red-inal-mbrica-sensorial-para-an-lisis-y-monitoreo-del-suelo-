#include <DHT.h>
#define DHTTYPE DHT11
// DEFINIR Pines DHT
#define DHT1_PIN 9
#define DHT2_PIN 8
DHT dht1(DHT1_PIN, DHTTYPE);
DHT dht2(DHT2_PIN, DHTTYPE);
// Pines analógicos (POT-HG)
#define HUM1_PIN A0
#define EC1_PIN  A2
#define PH1_PIN  A1
#define HUM2_PIN A3
#define EC2_PIN  A6
#define PH2_PIN  A7
void setup() {
  Serial.begin(9600);
  dht1.begin();
  dht2.begin();
  Serial.println("= SISTEMA DE MONITOREO AGRICOLA =");
}
void loop() {
  /* ========= LECTURA ANALOGICA ========= */
  int humRaw1 = analogRead(HUM1_PIN);
  int humRaw2 = analogRead(HUM2_PIN);
  int ecRaw1  = analogRead(EC1_PIN);
  int ecRaw2  = analogRead(EC2_PIN);
  int phRaw1  = analogRead(PH1_PIN);
  int phRaw2  = analogRead(PH2_PIN);
  /* == ESCALADO A VALORES REALES === */
  float humSuelo1 = (humRaw1 * 100.0) / 1023.0;
  float humSuelo2 = (humRaw2 * 100.0) / 1023.0;
  float ec1 = (ecRaw1 * 5.0) / 1023.0;
  float ec2 = (ecRaw2 * 5.0) / 1023.0;
  float ph1 = (phRaw1 * 15.0) / 1023.0;
  float ph2 = (phRaw2 * 15.0) / 1023.0;
  /* ========= LECTURA DHT ========= */
  float temp1 = dht1.readTemperature();
  float humAmb1 = dht1.readHumidity();
  float temp2 = dht2.readTemperature();
  float humAmb2 = dht2.readHumidity();
  /* == IMPRESION NODO 1 == */
  Serial.println("--- NODO 1 -----");
  Serial.print("Humedad Suelo: ");
  Serial.print(humSuelo1, 1);
  Serial.println(" %");
  Serial.print("pH Suelo: ");
  Serial.println(ph1, 2);
  Serial.print("EC Suelo: ");
  Serial.print(ec1, 2);
  Serial.println(" mS/cm");
  Serial.print("Temperatura: ");
  Serial.print(temp1);
  Serial.println("°C");
  Serial.print("Humedad Ambiente: ");
  Serial.print(humAmb1);
  Serial.println(" %");
  /* === ALERTAS NODO 1 === */
  // pH
  if (ph1 < 6.0)
    Serial.println(" ALERTA: pH BAJO");
  else if (ph1 > 7.0)
    Serial.println(" ALERTA: pH ALTO");
  else
    Serial.println(" pH OPTIMO");
  // Temperatura
  if (temp1 < 24)
    Serial.println(" ALERTA: TEMPERATURA BAJA");
  else if (temp1 > 30)
    Serial.println(" ALERTA: TEMPERATURA ALTA");
  else
    Serial.println(" TEMPERATURA OPTIMA");
  // Humedad suelo
  if (humSuelo1 < 40)
    Serial.println(" ALERTA: SUELO SECO");
  else if (humSuelo1 > 80)
    Serial.println(" ALERTA: SUELO SATURADO");
  else
    Serial.println(" HUMEDAD ADECUADA");
/* ========= IMPRESION NODO 2 ========= */
  Serial.println("----- NODO 2 -----");
  Serial.print("Humedad Suelo: ");
  Serial.print(humSuelo2, 1);
  Serial.println(" %");
  Serial.print("pH Suelo: ");
  Serial.println(ph2, 2);
  Serial.print("EC Suelo: ");
  Serial.print(ec2, 2);
  Serial.println(" mS/cm");
  Serial.print("Temperatura: ");
  Serial.print(temp2);
  Serial.println("°C");
  Serial.print("Humedad Ambiente: ");
  Serial.print(humAmb2);
  Serial.println(" %");
  /* === ALERTAS NODO 2 === */
 // pH
  if (ph2 < 6.0)
    Serial.println(" ALERTA: pH BAJO");
  else if (ph2 > 7.0)
    Serial.println(" ALERTA: pH ALTO");
  else
    Serial.println(" pH OPTIMO");
  // Temperatura
  if (temp2 < 24)
    Serial.println(" ALERTA: TEMPERATURA BAJA");
  else if (temp2 > 30)
    Serial.println(" ALERTA: TEMPERATURA ALTA");
  else
    Serial.println(" TEMPERATURA OPTIMA");
// Humedad suelo
  if (humSuelo2 < 40)
    Serial.println(" ALERTA: SUELO SECO");
  else if (humSuelo2 > 80)
    Serial.println(" ALERTA: SUELO SATURADO");
  else
    Serial.println(" HUMEDAD ADECUADA");
  Serial.println("=========================");
  Serial.println();
  delay(6000);
}
