/*
  Mini estação meteorológica com ESP8266 + BME280 — VERSÃO NUVEM (ThingSpeak)
  --------------------------------------------------------------------------------
  Além de tudo que o projeto original já fazia (dashboard local + CSV no LittleFS),
  este firmware publica as leituras num canal do ThingSpeak a cada 60 s.

  LIGAÇÃO DO BME280 (I2C) NO NODEMCU
  -----------------------------------
  BME280 VCC  -> 3V3 do NodeMCU (NUNCA em 5V)
  BME280 GND  -> GND
  BME280 SDA  -> D2 (GPIO 4)
  BME280 SCL  -> D1 (GPIO 5)

  CAMPOS NO THINGSPEAK
  --------------------
  Field 1: Temperatura (°C)
  Field 2: Umidade (%)
  Field 3: Pressão Local (hPa)
  Field 4: Pressão Nível do Mar (hPa)
  Field 5: Ponto de Orvalho (°C)
  Field 6: Altitude (m)
  Field 7: Delta Pressão 30m (hPa)
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <LittleFS.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <time.h>
#include <math.h>

// Página do dashboard: fica num .h separado porque o pré-processador
// do Arduino IDE quebra strings cruas com JavaScript dentro do .ino.
#include "pagina_dashboard.h"

// ---------- CONFIGURE AQUI ----------
const char* ssid     = "NETGUIBOR_YGGDRASIL";
const char* password = "$141592jCH";

// Configuração ThingSpeak
const bool USAR_THINGSPEAK = true;
const char* TS_WRITE_API_KEY = "9LCGSA86XY8AY548";
const char* TS_SERVER = "http://api.thingspeak.com/update";

// Pressão ao nível do mar usada para calcular a altitude aproximada (hPa).
const float PRESSAO_NIVEL_MAR_HPA = 1013.25;
// Altitude local usada para corrigir a pressão ao nível do mar (João Pessoa = 41 m).
const float ALTITUDE_LOCAL_M = 41.0;

// Grava uma linha no CSV e envia para o ThingSpeak a cada X segundos.
const int INTERVALO_GRAVACAO_S = 60;
// Para de gravar ao chegar aqui, para não encher a memória.
const int MAX_LINHAS_CSV = 10000;
// ------------------------------------

const char* ARQUIVO_CSV = "/dados.csv";
const char* CABECALHO_CSV =
  "hora,temperatura_c,umidade_pct,pressao_hpa,ponto_orvalho_c,"
  "altitude_m,tendencia_pressao,rssi_dbm,ip,uptime_s";

ESP8266WebServer server(80);
Adafruit_BME280 bme;
bool sensorOk = false;
bool littleFsOk = false;

// Última leitura válida
float tempC = 0;
float umidadePct = 0;
float pressaoHpa = 0;
float pontoOrvalhoC = 0;
float altitudeM = 0;
String tendenciaPressao = "calculando";
unsigned long ultimaLeituraMs = 0;
String horaUltimaLeitura = "nunca";

// ---------- Previsão local (buffer de pressão) ----------
const int HIST_TAMANHO = 6;          // 6 amostras de 5 em 5 min = janela de 30 min
float histPressao[HIST_TAMANHO];
int histIndice = 0;
int histContagem = 0;
unsigned long ultimoHistMs = 0;

float pressaoNivelMarHpa = 0;
float deltaPressao30m = 0;
String previsaoClima = "Coletando dados...";
String iconePrevisao = "⏳";

// Controle do CSV
unsigned long ultimaGravacaoMs = 0;
int totalLinhasCSV = 0;
String horaUltimaGravacao = "nunca";

// ---------- Histórico para os gráficos do dashboard (24 h) ----------
const int HIST_GRAF_TAM = 96;
const unsigned long INTERVALO_GRAF_MS = 900000UL; // 15 min
float histGrafTemp[HIST_GRAF_TAM];
float histGrafUmid[HIST_GRAF_TAM];
float histGrafPress[HIST_GRAF_TAM];
char histGrafHora[HIST_GRAF_TAM][6]; // "HH:MM"
int histGrafIndice = 0;
int histGrafContagem = 0;
unsigned long ultimoHistGrafMs = 0;

void pushHistorico(float t, float u, float p, const String& hora) {
  histGrafTemp[histGrafIndice] = t;
  histGrafUmid[histGrafIndice] = u;
  histGrafPress[histGrafIndice] = p;
  hora.toCharArray(histGrafHora[histGrafIndice], 6);
  histGrafIndice = (histGrafIndice + 1) % HIST_GRAF_TAM;
  if (histGrafContagem < HIST_GRAF_TAM) histGrafContagem++;
}

void semearHistoricoDoCSV() {
  if (!littleFsOk || !LittleFS.exists(ARQUIVO_CSV)) return;
  File f = LittleFS.open(ARQUIVO_CSV, "r");
  if (!f) return;
  long tam = f.size();
  long inicio = (tam > 160000L) ? tam - 160000L : 0; // ~últimas 24 h
  f.seek(inicio);
  if (inicio > 0) f.readStringUntil('\n'); // descarta linha parcial

  int total = 0;
  while (f.available()) {
    String linha = f.readStringUntil('\n');
    if (linha.length() > 30 && !linha.startsWith("hora,")) total++;
  }
  if (total == 0) { f.close(); return; }
  int resto = (total - 1) % 15;

  f.seek(inicio);
  if (inicio > 0) f.readStringUntil('\n');
  int i = 0;
  while (f.available()) {
    String linha = f.readStringUntil('\n');
    if (linha.length() < 30 || linha.startsWith("hora,")) continue;
    bool manter = (i % 15 == resto);
    i++;
    if (!manter) continue;
    int c1 = linha.indexOf(',');
    int c2 = linha.indexOf(',', c1 + 1);
    int c3 = linha.indexOf(',', c2 + 1);
    int c4 = linha.indexOf(',', c3 + 1);
    if (c4 < 0) continue;
    float t = linha.substring(c1 + 1, c2).toFloat();
    float u = linha.substring(c2 + 1, c3).toFloat();
    float p = linha.substring(c3 + 1, c4).toFloat();
    if (u <= 0 || p < 500) continue;
    String hora = (linha.charAt(10) == ' ') ? linha.substring(11, 16) : String("--:--");
    pushHistorico(t, u, p, hora);
  }
  f.close();
  Serial.print("Histórico dos gráficos semeado do CSV: ");
  Serial.print(histGrafContagem);
  Serial.println(" pontos.");
}

float calcularPontoOrvalho(float t, float umid) {
  float a = 17.27;
  float b = 237.7;
  float alpha = ((a * t) / (b + t)) + log(umid / 100.0);
  return (b * alpha) / (a - alpha);
}

void atualizarPrevisao(float t, float umid, float pLocal, float orvalho) {
  pressaoNivelMarHpa = bme.seaLevelForAltitude(ALTITUDE_LOCAL_M, pLocal);

  if (histContagem == 0 || millis() - ultimoHistMs >= 300000UL) {
    histPressao[histIndice] = pressaoNivelMarHpa;
    histIndice = (histIndice + 1) % HIST_TAMANHO;
    if (histContagem < HIST_TAMANHO) histContagem++;
    ultimoHistMs = millis();
  }

  int idxMaisAntigo = (histContagem < HIST_TAMANHO) ? 0 : histIndice;
  float pAntiga = histPressao[idxMaisAntigo];
  deltaPressao30m = pressaoNivelMarHpa - pAntiga;

  float spreadOrvalho = t - orvalho;

  if (histContagem < 2) {
    tendenciaPressao = "calculando";
    previsaoClima = "Estabilizando leituras...";
    iconePrevisao = "⏳";
    return;
  }

  if (deltaPressao30m >= 0.4)       tendenciaPressao = "subindo";
  else if (deltaPressao30m <= -0.4) tendenciaPressao = "caindo";
  else                              tendenciaPressao = "estável";

  if (deltaPressao30m <= -1.2) {
    previsaoClima = "Chuva forte / Mudança brusca";
    iconePrevisao = "⛈️";
  } else if (deltaPressao30m <= -0.5 && (umid >= 78.0 || spreadOrvalho <= 4.0)) {
    previsaoClima = "Chuva provável em breve";
    iconePrevisao = "🌧️";
  } else if (deltaPressao30m <= -0.5) {
    previsaoClima = "Tempo piorando / Mais nuvens";
    iconePrevisao = "⛅";
  } else if (deltaPressao30m >= 0.5 && umid < 75.0) {
    previsaoClima = "Tempo abrindo / Melhorando";
    iconePrevisao = "🌤️";
  } else if (pressaoNivelMarHpa >= 1015.0 && umid < 75.0) {
    previsaoClima = "Tempo bom e estável";
    iconePrevisao = "☀️";
  } else if (umid >= 85.0 || spreadOrvalho <= 2.5) {
    previsaoClima = "Alta umidade / Possível chuva leve";
    iconePrevisao = "🌦️";
  } else {
    previsaoClima = "Tempo estável / Parcialmente nublado";
    iconePrevisao = "⛅";
  }
}

String horaAtual() {
  time_t agora = time(nullptr);
  if (agora < 100000) return "--:--:--";
  struct tm* t = localtime(&agora);
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);
  return String(buf);
}

String dataHoraAtual() {
  time_t agora = time(nullptr);
  if (agora < 100000) {
    return String("uptime_") + String(millis() / 1000) + "s";
  }
  struct tm* t = localtime(&agora);
  char buf[24];
  snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
           t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
           t->tm_hour, t->tm_min, t->tm_sec);
  return String(buf);
}

String uptimeTexto() {
  unsigned long s = millis() / 1000;
  unsigned long h = s / 3600;
  unsigned long m = (s % 3600) / 60;
  unsigned long seg = s % 60;
  char buf[20];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, seg);
  return String(buf);
}

// ---------- CSV no LittleFS ----------

void contarLinhasCSV() {
  totalLinhasCSV = 0;
  if (!littleFsOk) return;
  File f = LittleFS.open(ARQUIVO_CSV, "r");
  if (!f) return;
  int quebras = 0;
  while (f.available()) {
    if (f.read() == '\n') quebras++;
  }
  f.close();
  totalLinhasCSV = max(0, quebras - 1);
}

void garantirCabecalhoCSV() {
  if (!littleFsOk) return;
  bool precisaCriar = !LittleFS.exists(ARQUIVO_CSV);
  if (!precisaCriar) {
    File f = LittleFS.open(ARQUIVO_CSV, "r");
    precisaCriar = !f || f.size() == 0;
    if (f) f.close();
  }
  if (precisaCriar) {
    File f = LittleFS.open(ARQUIVO_CSV, "w");
    if (f) {
      f.println(CABECALHO_CSV);
      f.close();
      Serial.println("CSV criado no LittleFS com cabeçalho.");
    } else {
      Serial.println("ERRO: não consegui criar o CSV no LittleFS.");
    }
    totalLinhasCSV = 0;
  } else {
    contarLinhasCSV();
    Serial.print("CSV já existe no LittleFS com ");
    Serial.print(totalLinhasCSV);
    Serial.println(" linhas.");
  }
}

bool gravarLinhaCSV() {
  if (!littleFsOk || !sensorOk) return false;
  if (totalLinhasCSV >= MAX_LINHAS_CSV) {
    Serial.println("CSV cheio (10.000 linhas). Baixe em /dados.csv e limpe pelo painel.");
    return false;
  }
  File f = LittleFS.open(ARQUIVO_CSV, "a");
  if (!f) {
    Serial.println("ERRO: não consegui abrir o CSV para gravar.");
    return false;
  }
  String linha = dataHoraAtual();
  linha += "," + String(tempC, 2);
  linha += "," + String(umidadePct, 2);
  linha += "," + String(pressaoHpa, 2);
  linha += "," + String(pontoOrvalhoC, 2);
  linha += "," + String(altitudeM, 1);
  linha += "," + tendenciaPressao;
  linha += "," + String(WiFi.RSSI());
  linha += "," + WiFi.localIP().toString();
  linha += "," + String(millis() / 1000);
  f.println(linha);
  f.close();
  totalLinhasCSV++;
  horaUltimaGravacao = horaAtual();
  Serial.print("CSV: linha ");
  Serial.print(totalLinhasCSV);
  Serial.print(" gravada: ");
  Serial.println(linha);
  return true;
}

long tamanhoCSVBytes() {
  if (!littleFsOk) return 0;
  File f = LittleFS.open(ARQUIVO_CSV, "r");
  if (!f) return 0;
  long t = f.size();
  f.close();
  return t;
}

// ---------- ThingSpeak ----------

void enviarThingSpeak() {
  if (!USAR_THINGSPEAK || !sensorOk || WiFi.status() != WL_CONNECTED) return;

  WiFiClient client;
  HTTPClient http;

  String url = String(TS_SERVER) + "?api_key=" + TS_WRITE_API_KEY;
  url += "&field1=" + String(tempC, 2);
  url += "&field2=" + String(umidadePct, 2);
  url += "&field3=" + String(pressaoHpa, 2);
  url += "&field4=" + String(pressaoNivelMarHpa, 2);
  url += "&field5=" + String(pontoOrvalhoC, 2);
  url += "&field6=" + String(altitudeM, 1);
  url += "&field7=" + String(deltaPressao30m, 2);

  http.begin(client, url);
  int httpCode = http.GET();
  if (httpCode > 0) {
    String resposta = http.getString();
    Serial.print("ThingSpeak OK (entrada #");
    Serial.print(resposta);
    Serial.println(")");
  } else {
    Serial.print("ThingSpeak ERRO HTTP: ");
    Serial.println(http.errorToString(httpCode));
  }
  http.end();
}

// ---------- Sensores ----------

void lerSensores() {
  if (!sensorOk) return;

  float t = bme.readTemperature();
  float u = bme.readHumidity();
  float p = bme.readPressure() / 100.0F; // Pa -> hPa

  if (isnan(t) || isnan(u) || isnan(p)) {
    Serial.println("Leitura do BME280 falhou (NaN), mantendo a anterior.");
    return;
  }

  tempC = t;
  umidadePct = u;
  pressaoHpa = p;
  pontoOrvalhoC = calcularPontoOrvalho(t, u);
  altitudeM = bme.readAltitude(PRESSAO_NIVEL_MAR_HPA);

  atualizarPrevisao(tempC, umidadePct, pressaoHpa, pontoOrvalhoC);

  horaUltimaLeitura = horaAtual();
  ultimaLeituraMs = millis();

  Serial.print("Temp: "); Serial.print(tempC, 1); Serial.print(" °C | ");
  Serial.print("Umid: "); Serial.print(umidadePct, 1); Serial.print(" % | ");
  Serial.print("P. local: "); Serial.print(pressaoHpa, 1); Serial.print(" hPa | ");
  Serial.print("P. mar: "); Serial.print(pressaoNivelMarHpa, 1); Serial.print(" hPa (Δ30m: ");
  Serial.print(deltaPressao30m, 2); Serial.print(") | ");
  Serial.println(previsaoClima);
}

bool conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Conectando ao Wi-Fi");
  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Conectado!");
    Serial.print("Abra no navegador: http://");
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.print("Não conectou. Código de status: ");
  Serial.println(WiFi.status());
  return false;
}

// ---------- Páginas web ----------

void handleRoot() {
  lerSensores();
  server.send_P(200, "text/html", PAGINA_DASHBOARD);
}

void handleHistorico() {
  String json;
  json.reserve(4096);
  int inicio = (histGrafContagem < HIST_GRAF_TAM) ? 0 : histGrafIndice;
  json = "{\"horas\":[";
  for (int i = 0; i < histGrafContagem; i++) {
    int k = (inicio + i) % HIST_GRAF_TAM;
    if (i) json += ",";
    json += "\"" + String(histGrafHora[k]) + "\"";
  }
  json += "],\"temp\":[";
  for (int i = 0; i < histGrafContagem; i++) {
    int k = (inicio + i) % HIST_GRAF_TAM;
    if (i) json += ",";
    json += String(histGrafTemp[k], 1);
  }
  json += "],\"umid\":[";
  for (int i = 0; i < histGrafContagem; i++) {
    int k = (inicio + i) % HIST_GRAF_TAM;
    if (i) json += ",";
    json += String(histGrafUmid[k], 1);
  }
  json += "],\"press\":[";
  for (int i = 0; i < histGrafContagem; i++) {
    int k = (inicio + i) % HIST_GRAF_TAM;
    if (i) json += ",";
    json += String(histGrafPress[k], 1);
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleApi() {
  lerSensores();
  String json = "{";
  json += "\"temperatura_c\":" + String(tempC, 2) + ",";
  json += "\"umidade_pct\":" + String(umidadePct, 2) + ",";
  json += "\"pressao_hpa\":" + String(pressaoHpa, 2) + ",";
  json += "\"pressao_nivel_mar_hpa\":" + String(pressaoNivelMarHpa, 2) + ",";
  json += "\"delta_pressao_30m\":" + String(deltaPressao30m, 2) + ",";
  json += "\"pressao_pa\":" + String(pressaoHpa * 100.0, 0) + ",";
  json += "\"ponto_orvalho_c\":" + String(pontoOrvalhoC, 2) + ",";
  json += "\"altitude_m\":" + String(altitudeM, 1) + ",";
  json += "\"tendencia_pressao\":\"" + tendenciaPressao + "\",";
  json += "\"previsao\":\"" + previsaoClima + "\",";
  json += "\"icone\":\"" + iconePrevisao + "\",";
  json += "\"sensor_ok\":" + String(sensorOk ? "true" : "false") + ",";
  json += "\"linhas_csv\":" + String(totalLinhasCSV) + ",";
  json += "\"ssid\":\"" + WiFi.SSID() + "\",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"rssi_dbm\":" + String(WiFi.RSSI()) + ",";
  json += "\"uptime_s\":" + String(millis() / 1000) + ",";
  json += "\"hora\":\"" + horaAtual() + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleCsv() {
  if (!littleFsOk || !LittleFS.exists(ARQUIVO_CSV)) {
    server.send(404, "text/plain", "CSV ainda nao existe no ESP.");
    return;
  }
  File f = LittleFS.open(ARQUIVO_CSV, "r");
  if (!f) {
    server.send(500, "text/plain", "Nao consegui abrir o CSV.");
    return;
  }
  server.sendHeader("Content-Disposition", "attachment; filename=dados_clima.csv");
  server.streamFile(f, "text/csv");
  f.close();
}

void handleLimpar() {
  if (littleFsOk) {
    LittleFS.remove(ARQUIVO_CSV);
    garantirCabecalhoCSV();
    horaUltimaGravacao = "nunca";
    Serial.println("CSV limpo pelo painel. Recomeçando do zero.");
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nEstação Meteorológica ESP8266 + BME280 (Nuvem) iniciando...");

  littleFsOk = LittleFS.begin();
  if (!littleFsOk) {
    Serial.println("LittleFS não iniciou, tentando formatar...");
    LittleFS.format();
    littleFsOk = LittleFS.begin();
  }
  Serial.print("LittleFS: ");
  Serial.println(littleFsOk ? "ok" : "ERRO");
  if (littleFsOk) garantirCabecalhoCSV();
  semearHistoricoDoCSV();
  ultimoHistGrafMs = millis();

  Wire.begin(D2, D1);
  sensorOk = bme.begin(0x76);
  if (!sensorOk) sensorOk = bme.begin(0x77);
  if (sensorOk) {
    Serial.println("BME280 encontrado!");
    lerSensores();
  } else {
    Serial.println("ERRO: BME280 não encontrado. Confira VCC 3.3V, SDA no D2 e SCL no D1.");
  }

  while (!conectarWiFi()) {
    Serial.println("Tentando de novo em 5 s... (o sensor continua lendo e gravando no CSV)");
    lerSensores();
    delay(5000);
  }

  configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  server.on("/", handleRoot);
  server.on("/api", handleApi);
  server.on("/api/historico", handleHistorico);
  server.on("/dados.csv", handleCsv);
  server.on("/limpar", handleLimpar);
  server.begin();
  Serial.println("Servidor web iniciado.");
  Serial.println("CSV: uma linha a cada 60 s em /dados.csv (LittleFS).");
}

void loop() {
  server.handleClient();
  if (millis() - ultimaLeituraMs > 5000) {
    lerSensores();
  }
  if (millis() - ultimaGravacaoMs >= (unsigned long)INTERVALO_GRAVACAO_S * 1000UL) {
    ultimaGravacaoMs = millis();
    lerSensores();
    gravarLinhaCSV();
    enviarThingSpeak();
  }
  // Alimenta os gráficos do dashboard: 1 ponto a cada 15 min (24 h no total)
  if (sensorOk && (histGrafContagem == 0 || millis() - ultimoHistGrafMs >= INTERVALO_GRAF_MS)) {
    ultimoHistGrafMs = millis();
    pushHistorico(tempC, umidadePct, pressaoHpa, horaAtual().substring(0, 5));
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi caiu, reconectando...");
    conectarWiFi();
  }
}
