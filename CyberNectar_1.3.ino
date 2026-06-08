#include "arduino_secrets.h"

// =====================================================
// ð CYBERNÃCTAR AGROROBÃTICA â CÃ³digo Principal
// Arduino UNO R4 WiFi
// =====================================================
// Bibliotecas necessÃ¡rias (instalar pelo Library Manager):
//   - OneWire
//   - DallasTemperature
//   - HX711 (by Bogdan Necula)
//   - LiquidCrystal_I2C
//   - TinyGPSPlus
//   - Blynk (v1.3.0+)
// =====================================================

// --- WiFi ---
#define WIFI_SSID  "Infinix de romulo"
#define WIFI_SENHA "romulo22"

// --- Blynk IoT ---
// Obtenha estes dados em: https://blynk.cloud
#define BLYNK_TEMPLATE_ID "TMPL2WpndW4Dw"
#define BLYNK_TEMPLATE_NAME "CyberNÃ©ctar"
#define BLYNK_AUTH_TOKEN "x0KhotDWATSwbOyW-AHddzoNyMw6JkM3"

#define BLYNK_PRINT Serial
#include <Wire.h>
#include <WiFiS3.h>
#include <BlynkSimpleWifi.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <HX711.h>
#include <LiquidCrystal_I2C.h>
#include <TinyGPSPlus.h>

// =====================================================
// ð MAPA DE PINOS
// =====================================================
#define PIN_DS18B20     2   // Barramento 1-Wire (todos os DS18B20)
#define PIN_HX711_1_DT  3   // HX711 Colmeia 1 - DOUT
#define PIN_HX711_1_SCK 4   // HX711 Colmeia 1 - SCK
#define PIN_HX711_2_DT  5   // HX711 Colmeia 2 - DOUT
#define PIN_HX711_2_SCK 6   // HX711 Colmeia 2 - SCK
#define PIN_HX711_3_DT  7   // HX711 Colmeia 3 - DOUT
#define PIN_HX711_3_SCK 8   // HX711 Colmeia 3 - SCK
#define PIN_RELE_VENT   9   // RelÃ© ventilaÃ§Ã£o (coolers 12V)
#define PIN_RELE_AQUEC  10  // RelÃ© aquecimento (resistÃªncia 12V)
// D0/D1 = Serial1 (GPS Neo-6M)
// SDA/SCL = I2C (LCDs + MPU6050)

// =====================================================
// ð¡ï¸ CONSTANTES DE TEMPERATURA
// =====================================================
#define TEMP_IDEAL_MIN    28.0  // Faixa ideal mÃ­nima (Â°C)
#define TEMP_IDEAL_MAX    32.0  // Faixa ideal mÃ¡xima (Â°C)
#define TEMP_VENT_LIGA    34.0  // Liga ventilaÃ§Ã£o acima de
#define TEMP_VENT_DESLIGA 32.0  // Desliga ventilaÃ§Ã£o abaixo de (histerese)
#define TEMP_AQUEC_LIGA   26.0  // Liga aquecimento abaixo de
#define TEMP_AQUEC_DESLIGA 28.0 // Desliga aquecimento acima de (histerese)
#define TEMP_CRITICA_ALTA 38.0  // Alerta temperatura crÃ­tica alta
#define TEMP_CRITICA_BAIXA 22.0 // Alerta temperatura crÃ­tica baixa

// =====================================================
// ð CONSTANTES MPU6050
// =====================================================
#define MPU6050_ADDR      0x68
#define LIMIAR_INCLINACAO 60.0  // Graus para detectar tombo
#define LIMIAR_IMPACTO    1.8   // g para detectar impacto
#define LIMIAR_MOVIMENTO  0.2   // g variaÃ§Ã£o para movimento contÃ­nuo
#define TEMPO_ALERTA_MS   3000 // 40 segundos antes de disparar alerta

// =====================================================
// ð ENDEREÃOS I2C DOS LCDs
// =====================================================
// â ï¸ IMPORTANTE: VocÃª precisa soldar os jumpers A0/A1 atrÃ¡s dos LCDs!
// LCD1: Sem jumper soldado     â 0x27
// LCD2: Soldar jumper A0       â 0x26
// LCD3: Soldar jumper A1       â 0x25
// LCD4: Soldar jumpers A0 + A1 â 0x24
#define LCD1_ADDR 0x24
#define LCD2_ADDR 0x26
#define LCD3_ADDR 0x25
#define LCD4_ADDR 0x27

// =====================================================
// â±ï¸ INTERVALOS DE TEMPO (ms)
// =====================================================
#define INTERVALO_TEMP     2000
#define INTERVALO_PESO     5000
#define INTERVALO_GPS      10000
#define INTERVALO_MPU      100
#define INTERVALO_LCD      2000
#define INTERVALO_BLYNK    5000
#define INTERVALO_RECONECT 30000

// =====================================================
// ð§ OBJETOS
// =====================================================
OneWire oneWire(PIN_DS18B20);
DallasTemperature sensoresTemp(&oneWire);

HX711 balanca1;
HX711 balanca2;
HX711 balanca3;

LiquidCrystal_I2C lcd1(LCD1_ADDR, 16, 2);
LiquidCrystal_I2C lcd2(LCD2_ADDR, 16, 2);
LiquidCrystal_I2C lcd3(LCD3_ADDR, 16, 2);
LiquidCrystal_I2C lcd4(LCD4_ADDR, 16, 2);

TinyGPSPlus gps;
BlynkTimer timer;

// =====================================================
// ð VARIÃVEIS GLOBAIS
// =====================================================
// Temperaturas
float tempExterna = 0;
float tempInternaGeral = 0;
float tempColmeia[3] = {0, 0, 0};
float tempMedia = 0;

// Pesos
float pesoColmeia[3] = {0, 0, 0};
float pesoAnterior[3] = {0, 0, 0};

// GPS
double latitude = 0;
double longitude = 0;

// MPU6050
unsigned long ultimoMomentoMovimento = 0;
float accelX = 0, accelY = 0, accelZ = 0;
float anguloInclinacao = 0;
float magnitudeAcel = 0;
bool alertaMovimento = false;
unsigned long inicioMovimento = 0;
bool movimentoDetectado = false;

// Estado dos relÃ©s
bool ventilacaoLigada = false;
bool aquecimentoLigado = false;

// Controle de tempo
unsigned long ultimoTemp = 0;
unsigned long ultimoPeso = 0;
unsigned long ultimoGPS = 0;
unsigned long ultimoMPU = 0;
unsigned long ultimoLCD = 0;
unsigned long ultimoBlynk = 0;
unsigned long ultimoReconect = 0;

// EndereÃ§os DS18B20 (preenchidos no setup pelo scanner)
DeviceAddress enderecosSensor[5];
int numSensoresEncontrados = 0;

// Status WiFi/Blynk
bool wifiConectado = false;
bool blynkConectado = false;

// Fator de calibraÃ§Ã£o das balanÃ§as (ajustar apÃ³s calibraÃ§Ã£o)
float fatorCalib1 = 0.0;  // ALTERAR apÃ³s calibrar!
float fatorCalib2 = -420.0;
float fatorCalib3 = -420.0;

// =====================================================
// ð SETUP
// =====================================================
void setup() {
  Serial.begin(9600);
  Serial1.begin(9600); // GPS
  delay(1000);

  Serial.println(F("========================================"));
  Serial.println(F("ð CYBERNÃCTAR AGROROBÃTICA"));
  Serial.println(F("   Arduino UNO R4 WiFi"));
  Serial.println(F("========================================"));

  // --- Pinos dos relÃ©s ---
  pinMode(PIN_RELE_VENT, OUTPUT);
  pinMode(PIN_RELE_AQUEC, OUTPUT);
  digitalWrite(PIN_RELE_VENT, HIGH);   // HIGH = desligado (relÃ© LOW ativo)
  digitalWrite(PIN_RELE_AQUEC, HIGH);

  // --- I2C ---
  Wire.begin();

  // --- DS18B20 ---
  Serial.println(F("\n[DS18B20] Inicializando sensores..."));
  sensoresTemp.begin();
  numSensoresEncontrados = sensoresTemp.getDeviceCount();
  Serial.print(F("[DS18B20] Sensores encontrados: "));
  Serial.println(numSensoresEncontrados);

  for (int i = 0; i < numSensoresEncontrados && i < 5; i++) {
    sensoresTemp.getAddress(enderecosSensor[i], i);
    Serial.print(F("  Sensor "));
    Serial.print(i);
    Serial.print(F(": "));
    imprimirEndereco(enderecosSensor[i]);
    Serial.println();
  }

  if (numSensoresEncontrados < 5) {
    Serial.println(F("â ï¸  ATENÃÃO: Esperados 5 sensores DS18B20!"));
    Serial.println(F("   Ordem esperada: Col1, Col2, Col3, Interno, Externo"));
  }

  sensoresTemp.setResolution(12); // MÃ¡xima resoluÃ§Ã£o

  // --- HX711 ---
  Serial.println(F("\n[HX711] Inicializando balancas..."));
  balanca1.begin(PIN_HX711_1_DT, PIN_HX711_1_SCK);
  balanca2.begin(PIN_HX711_2_DT, PIN_HX711_2_SCK);
  balanca3.begin(PIN_HX711_3_DT, PIN_HX711_3_SCK);

  balanca1.set_scale(fatorCalib1);
  balanca2.set_scale(fatorCalib2);
  balanca3.set_scale(fatorCalib3);

  balanca1.tare();
  balanca2.tare();
  balanca3.tare();
  Serial.println(F("[HX711] Balancas taradas. Calibre antes de usar!"));

  // --- MPU6050 ---
  Serial.println(F("\n[MPU6050] Inicializando giroscopio..."));
  iniciarMPU6050();

  // --- LCDs ---
  Serial.println(F("\n[LCD] Inicializando displays..."));
  lcd1.init(); lcd1.backlight();
  lcd2.init(); lcd2.backlight();
  lcd3.init(); lcd3.backlight();
  lcd4.init(); lcd4.backlight();

  lcd1.setCursor(0, 0); lcd1.print("CyberNectar");
  lcd1.setCursor(0, 1); lcd1.print("Colmeia 01");
  lcd2.setCursor(0, 0); lcd2.print("CyberNectar");
  lcd2.setCursor(0, 1); lcd2.print("Colmeia 02");
  lcd3.setCursor(0, 0); lcd3.print("CyberNectar");
  lcd3.setCursor(0, 1); lcd3.print("Colmeia 03");
  lcd4.setCursor(0, 0); lcd4.print("CyberNectar");
  lcd4.setCursor(0, 1); lcd4.print("Inicializando...");

  // --- WiFi ---
  Serial.println(F("\n[WIFI] Conectando..."));
  conectarWiFi();

  // --- Blynk (nÃ£o-bloqueante) ---
  if (wifiConectado) {
    Blynk.config(BLYNK_AUTH_TOKEN);
    blynkConectado = Blynk.connect(5000);
    if (blynkConectado) {
      Serial.println(F("[BLYNK] Conectado!"));
    } else {
      Serial.println(F("[BLYNK] Falha. Continuando offline."));
    }
  }

  // --- Timers ---
  timer.setInterval(INTERVALO_TEMP, lerTemperaturas);
  timer.setInterval(INTERVALO_PESO, lerPesos);
  timer.setInterval(INTERVALO_GPS, lerGPS);
  timer.setInterval(INTERVALO_MPU, lerMPU6050);
  timer.setInterval(INTERVALO_LCD, atualizarLCDs);
  timer.setInterval(INTERVALO_BLYNK, enviarBlynk);
  timer.setInterval(INTERVALO_RECONECT, verificarConexao);

  Serial.println(F("\nâ Sistema iniciado com sucesso!"));
  Serial.println(F("========================================\n"));
}

// =====================================================
// ð LOOP PRINCIPAL
// =====================================================
void loop() {
  if (blynkConectado) {
    Blynk.run();
  }
  timer.run();
}

// =====================================================
// ð¡ï¸ FUNÃÃES DE TEMPERATURA
// =====================================================
void lerTemperaturas() {
  sensoresTemp.requestTemperatures();

  // LÃª na ordem que foram encontrados
  // Ordem esperada: 0=Col1, 1=Col2, 2=Col3, 3=Interno, 4=Externo
  if (numSensoresEncontrados >= 3) {
    tempColmeia[0] = sensoresTemp.getTempC(enderecosSensor[1]);
    tempColmeia[1] = sensoresTemp.getTempC(enderecosSensor[4]);
    tempColmeia[2] = sensoresTemp.getTempC(enderecosSensor[2]);
  }
  if (numSensoresEncontrados >= 4) {
    tempInternaGeral = sensoresTemp.getTempC(enderecosSensor[0]);
  }
  if (numSensoresEncontrados >= 5) {
    tempExterna = sensoresTemp.getTempC(enderecosSensor[3]);
  }

  // MÃ©dia das 3 colmeias
  tempMedia = (tempColmeia[0] + tempColmeia[1] + tempColmeia[2]) / 3.0;

  // Verifica climatizaÃ§Ã£o
  verificarClimatizacao();

  // Verifica temperatura crÃ­tica
  if (tempMedia > TEMP_CRITICA_ALTA || tempMedia < TEMP_CRITICA_BAIXA) {
    if (blynkConectado) {
      String msg = "Temp critica: " + String(tempMedia, 1) + "C";
      Blynk.logEvent("temp_critica", msg);
    }
  }

  Serial.print(F("[TEMP] C1:"));
  Serial.print(tempColmeia[0], 1);
  Serial.print(F(" C2:"));
  Serial.print(tempColmeia[1], 1);
  Serial.print(F(" C3:"));
  Serial.print(tempColmeia[2], 1);
  Serial.print(F(" Int:"));
  Serial.print(tempInternaGeral, 1);
  Serial.print(F(" Ext:"));
  Serial.print(tempExterna, 1);
  Serial.print(F(" Med:"));
  Serial.println(tempMedia, 1);
}

void verificarClimatizacao() {
  // VentilaÃ§Ã£o (histerese: liga 34Â°C, desliga 32Â°C)
  if (tempMedia >= TEMP_VENT_LIGA && !ventilacaoLigada) {
    digitalWrite(PIN_RELE_VENT, LOW); // LOW = liga relÃ©
    ventilacaoLigada = true;
    Serial.println(F("[RELE] Ventilacao LIGADA"));
  } else if (tempMedia <= TEMP_VENT_DESLIGA && ventilacaoLigada) {
    digitalWrite(PIN_RELE_VENT, HIGH);
    ventilacaoLigada = false;
    Serial.println(F("[RELE] Ventilacao DESLIGADA"));
  }

  // Aquecimento (histerese: liga 26Â°C, desliga 28Â°C)
  if (tempMedia <= TEMP_AQUEC_LIGA && !aquecimentoLigado) {
    digitalWrite(PIN_RELE_AQUEC, LOW);
    aquecimentoLigado = true;
    Serial.println(F("[RELE] Aquecimento LIGADO"));
  } else if (tempMedia >= TEMP_AQUEC_DESLIGA && aquecimentoLigado) {
    digitalWrite(PIN_RELE_AQUEC, HIGH);
    aquecimentoLigado = false;
    Serial.println(F("[RELE] Aquecimento DESLIGADO"));
  }
}

// =====================================================
// âï¸ FUNÃÃES DE PESO
// =====================================================
void lerPesos() {
  if (balanca1.is_ready()) {
    pesoColmeia[0] = balanca1.get_units(5) / 1000.0; // gramas â kg
  }
  if (balanca2.is_ready()) {
    pesoColmeia[1] = balanca2.get_units(5) / 1000.0;
  }
  if (balanca3.is_ready()) {
    pesoColmeia[2] = balanca3.get_units(5) / 1000.0;
  }

  // Limita valores negativos
  for (int i = 0; i < 3; i++) {
    if (pesoColmeia[i] < 0) pesoColmeia[i] = 0;
  }

  // Detecta queda brusca de peso (possÃ­vel remoÃ§Ã£o de favos)
  for (int i = 0; i < 3; i++) {
    if (pesoAnterior[i] > 0.5 && (pesoAnterior[i] - pesoColmeia[i]) > 0.5) {
      if (blynkConectado) {
        String msg = "Colmeia " + String(i + 1) + ": queda de "
                     + String(pesoAnterior[i] - pesoColmeia[i], 1) + "kg";
        Blynk.logEvent("peso_queda", msg);
      }
      Serial.print(F("â ï¸ [PESO] Queda detectada na Colmeia "));
      Serial.println(i + 1);
    }
    pesoAnterior[i] = pesoColmeia[i];
  }

  Serial.print(F("[PESO] C1:"));
  Serial.print(pesoColmeia[0], 2);
  Serial.print(F("kg C2:"));
  Serial.print(pesoColmeia[1], 2);
  Serial.print(F("kg C3:"));
  Serial.print(pesoColmeia[2], 2);
  Serial.println(F("kg"));
}

// =====================================================
// ð¡ FUNÃÃES DE GPS
// =====================================================
void lerGPS() {
  unsigned long inicio = millis();
  while (Serial1.available() > 0 && millis() - inicio < 1000) {
    gps.encode(Serial1.read());
  }

  if (gps.location.isValid()) {
    latitude = gps.location.lat();
    longitude = gps.location.lng();
  }
}

// =====================================================
// ð FUNÃÃES MPU6050
// =====================================================
void iniciarMPU6050() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6B); // PWR_MGMT_1
  Wire.write(0);    // Acorda o MPU6050
  Wire.endTransmission(true);

  // Configura acelerÃ´metro Â±2g
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1C);
  Wire.write(0x00);
  Wire.endTransmission(true);

  Serial.println(F("[MPU6050] OK"));
}

void lerMPU6050() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3B); // ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)6, (uint8_t)true);

  int16_t ax = Wire.read() << 8 | Wire.read();
  int16_t ay = Wire.read() << 8 | Wire.read();
  int16_t az = Wire.read() << 8 | Wire.read();

  accelX = ax / 16384.0;
  accelY = ay / 16384.0;
  accelZ = az / 16384.0;

  // Ãngulo de inclinaÃ§Ã£o
  anguloInclinacao = atan2(sqrt(accelX * accelX + accelY * accelY), accelZ);
  anguloInclinacao = anguloInclinacao * 180.0 / PI;

  // Magnitude da aceleraÃ§Ã£o
  magnitudeAcel = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);

  verificarMovimento();
}

void verificarMovimento() {
  bool alerta = false;
  String tipoAlerta = "";

  // 1. DetecÃ§Ã£o de tombo (inclinaÃ§Ã£o > 30Â°)
  if (anguloInclinacao > LIMIAR_INCLINACAO) {
    alerta = true;
    tipoAlerta = "TOMBO";
  }

  // 2. DetecÃ§Ã£o de impacto (aceleraÃ§Ã£o > 1.5g)
  if (magnitudeAcel > 1.0) { 
    alerta = true;
    tipoAlerta = "IMPACTO";
  }

  // 3. DetecÃ§Ã£o de movimento contÃ­nuo (ROUBO)
  if (abs(magnitudeAcel - 1.0) > LIMIAR_MOVIMENTO) {
    if (!movimentoDetectado) {
      movimentoDetectado = true;
      inicioMovimento = millis();
    }
    ultimoMomentoMovimento = millis(); 
  }

  if (movimentoDetectado) {
    if (millis() - ultimoMomentoMovimento > 1500) {
      movimentoDetectado = false;
      inicioMovimento = 0;
    }
    else if (millis() - inicioMovimento > TEMPO_ALERTA_MS) {
      alerta = true;
      tipoAlerta = "ROUBO";
    }
  }

  // --- DISPARO DO ALERTA (Aqui estÃ¡ a mÃ¡gica do GPS) ---
  if (alerta && !alertaMovimento) {
    alertaMovimento = true;
    Serial.print(F("ð¨ [MPU6050] ALERTA: "));
    Serial.println(tipoAlerta);

    if (blynkConectado) {
      // Cria a mensagem bÃ¡sica
      String mensagemBlynk = "ALERTA: " + tipoAlerta + " detectado!";
      
      // Se o alerta for especificamente de ROUBO, adiciona o link do mapa
      if (tipoAlerta == "ROUBO") {
        // Usamos String(..., 6) para garantir 6 casas decimais, que dÃ¡ precisÃ£o de centÃ­metros no GPS
       mensagemBlynk += " Mapa: https://www.google.com/maps?q=" + String(latitude, 6) + "," + String(longitude, 6);
      }
      
      // Envia a mensagem completa para o evento do Blynk
      Blynk.logEvent("movimento", mensagemBlynk);
      Blynk.virtualWrite(V11, 1);
    }
  }

  // Reset do alerta quando estabiliza
  if (!alerta && anguloInclinacao < 10 && abs(magnitudeAcel - 1.0) < 0.1) {
    if (alertaMovimento) {
      alertaMovimento = false;
      if (blynkConectado) {
        Blynk.virtualWrite(V11, 0);
      }
    }
  }
}

// =====================================================
// ð FUNÃÃES DOS LCDs
// =====================================================
void atualizarLCDs() {
  // LCD 1 â Colmeia 01
  lcd1.setCursor(0, 0);
  lcd1.print("C01 Temp:");
  lcd1.print(tempColmeia[0], 1);
  lcd1.print("C ");
  lcd1.setCursor(0, 1);
  lcd1.print("Peso:");
  lcd1.print(pesoColmeia[0], 2);
  lcd1.print("kg  ");

  // LCD 2 â Colmeia 02
  lcd2.setCursor(0, 0);
  lcd2.print("C02 Temp:");
  lcd2.print(tempColmeia[1], 1);
  lcd2.print("C ");
  lcd2.setCursor(0, 1);
  lcd2.print("Peso:");
  lcd2.print(pesoColmeia[1], 2);
  lcd2.print("kg  ");

  // LCD 3 â Colmeia 03
  lcd3.setCursor(0, 0);
  lcd3.print("C03 Temp:");
  lcd3.print(tempColmeia[2], 1);
  lcd3.print("C ");
  lcd3.setCursor(0, 1);
  lcd3.print("Peso:");
  lcd3.print(pesoColmeia[2], 2);
  lcd3.print("kg  ");

  // LCD 4 â Geral
  lcd4.setCursor(0, 0);
  lcd4.print("Ex:");
  lcd4.print(tempExterna, 1);
  lcd4.print(" In:");
  lcd4.print(tempInternaGeral, 1);
  lcd4.setCursor(0, 1);
  lcd4.print("V:");
  lcd4.print(ventilacaoLigada ? "ON " : "OFF");
  lcd4.print(" A:");
  lcd4.print(aquecimentoLigado ? "ON " : "OFF");
  if (alertaMovimento) {
    lcd4.print(" !");
  } else {
    lcd4.print("  ");
  }
}

// =====================================================
// ð± FUNÃÃES BLYNK
// =====================================================
void enviarBlynk() {
  if (!blynkConectado) return;

  Blynk.virtualWrite(V0, tempExterna);
  Blynk.virtualWrite(V1, tempColmeia[0]);
  Blynk.virtualWrite(V2, tempColmeia[1]);
  Blynk.virtualWrite(V3, tempColmeia[2]);
  Blynk.virtualWrite(V4, pesoColmeia[0]);
  Blynk.virtualWrite(V5, pesoColmeia[1]);
  Blynk.virtualWrite(V6, pesoColmeia[2]);
  Blynk.virtualWrite(V7, ventilacaoLigada ? 1 : 0);
  Blynk.virtualWrite(V8, aquecimentoLigado ? 1 : 0);
  Blynk.virtualWrite(V9, latitude);
  Blynk.virtualWrite(V10, longitude);
  Blynk.virtualWrite(V11, alertaMovimento ? 1 : 0);
}

// =====================================================
// ð¶ FUNÃÃES DE CONEXÃO
// =====================================================
void conectarWiFi() {
  int tentativas = 0;
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConectado = true;
    Serial.println();
    Serial.print(F("[WIFI] Conectado! IP: "));
    Serial.println(WiFi.localIP());
  } else {
    wifiConectado = false;
    Serial.println(F("\n[WIFI] Falha. Sistema continua offline."));
  }
}

void verificarConexao() {
  // Verifica WiFi
  if (WiFi.status() != WL_CONNECTED) {
    wifiConectado = false;
    blynkConectado = false;
    Serial.println(F("[WIFI] Desconectado. Tentando reconectar..."));
    conectarWiFi();
  }

  // Verifica Blynk
  if (wifiConectado && !Blynk.connected()) {
    blynkConectado = false;
    Serial.println(F("[BLYNK] Reconectando..."));
    blynkConectado = Blynk.connect(5000);
    if (blynkConectado) {
      Serial.println(F("[BLYNK] Reconectado!"));
    }
  }

  blynkConectado = wifiConectado && Blynk.connected();
}

// =====================================================
// ð§ FUNÃÃES UTILITÃRIAS
// =====================================================
void imprimirEndereco(DeviceAddress endereco) {
  for (uint8_t i = 0; i < 8; i++) {
    if (endereco[i] < 16) Serial.print("0");
    Serial.print(endereco[i], HEX);
    if (i < 7) Serial.print(":");
  }
}