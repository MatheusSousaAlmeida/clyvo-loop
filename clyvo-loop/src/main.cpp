/***********************************************************************************
 * Projeto: Clyvo Loop - Clyvo Station                                             *
 * Autor: Grupo Clyvo Loop                                                         *
 * Disciplina: Disruptive Architectures: IoT, IoB & Generative IA                  *
 *                                                                                 *
 * Protótipo IoT simples com ESP32, sensores simulados no Wokwi, dashboard HTTP    *
 * local e envio de dados ao ThingSpeak.                                            *
 *                                                                                 *
 * A Clyvo Station monitora:                                                       *
 * - nível de água do pote do pet;                                                 *
 * - temperatura do ambiente;                                                      *
 * - umidade do ambiente;                                                          *
 * - status da medicação, confirmado por botão físico.                             *
 ***********************************************************************************/

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ThingSpeak.h>

/***********************************************************************************
 * Configurações de Wi-Fi                                                           *
 ***********************************************************************************/

const char* SECRET_SSID = "Wokwi-GUEST";
const char* SECRET_PW = "";

/***********************************************************************************
 * Configurações do ThingSpeak                                                       *
 ***********************************************************************************/

// Crie 1 Channel no ThingSpeak com 4 Fields:
// Field 1: Water Level
// Field 2: Temperature
// Field 3: Humidity
// Field 4: Medication Status
WiFiClient client;
unsigned long channelID = 3382356;                    // Coloque aqui seu Channel ID
const char* writeAPIKey = "IUXGGV2HX21PEFKL";  // Coloque aqui sua Write API Key

/***********************************************************************************
 * Configurações dos sensores e atuadores                                            *
 ***********************************************************************************/

#define DHTPIN 15
#define DHTTYPE DHT22
#define WATER_PIN 34
#define BUTTON_PIN 13
#define LED_PIN 2
#define BUZZER_PIN 27

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

/***********************************************************************************
 * Variáveis globais                                                                 *
 ***********************************************************************************/

float temperatura = 0.0;
float umidade = 0.0;
int nivelAgua = 0;

bool dosePendente = false;
bool doseConfirmada = false;
bool doseNaoConfirmada = false;
bool estadoBuzzer = false;

unsigned long ultimaLeitura = 0;
unsigned long ultimoEnvioThingSpeak = 0;
unsigned long ultimoCicloMedicamento = 0;
unsigned long inicioDosePendente = 0;
unsigned long ultimoCliqueBotao = 0;
unsigned long ultimaAlternanciaBuzzer = 0;

const unsigned long intervaloLeitura = 2000;
const unsigned long intervaloThingSpeak = 20000;
const unsigned long intervaloMedicamento = 60000;
const unsigned long tempoLimiteConfirmacao = 25000;
const unsigned long intervaloBuzzerMicros = 416;

const int limiteAguaBaixa = 30;
const float limiteTemperaturaAlta = 30.0;

/***********************************************************************************
 * Funções de conexão                                                                *
 ***********************************************************************************/

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.print("Tentando conectar a rede SSID: ");
  Serial.println(SECRET_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(SECRET_SSID, SECRET_PW, 6);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32 conectado a rede Wi-Fi ");
  Serial.println("================================");
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP interno do Wokwi: ");
  Serial.println(WiFi.localIP());
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.println("Dashboard HTTP: http://localhost:8181");
  Serial.println("================================");
}

/***********************************************************************************
 * Funções de leitura dos sensores                                                   *
 ***********************************************************************************/

void atualizarSensores() {
  int leituraAnalogica = analogRead(WATER_PIN);
  nivelAgua = map(leituraAnalogica, 0, 4095, 0, 100);
  nivelAgua = constrain(nivelAgua, 0, 100);

  float t = dht.readTemperature();
  if (!isnan(t)) {
    temperatura = t;
  }

  float h = dht.readHumidity();
  if (!isnan(h)) {
    umidade = h;
  }
}

String readDHTTemperature() {
  atualizarSensores();
  return String(temperatura, 1);
}

String readDHTHumidity() {
  atualizarSensores();
  return String(umidade, 1);
}

String readWaterLevel() {
  atualizarSensores();
  return String(nivelAgua);
}

/***********************************************************************************
 * Funções de medicação                                                              *
 ***********************************************************************************/

void iniciarLembreteMedicamento() {
  dosePendente = true;
  doseConfirmada = false;
  doseNaoConfirmada = false;
  inicioDosePendente = millis();
  ultimoCicloMedicamento = millis();
  Serial.println("[Evento] Lembrete de medicamento iniciado.");
}

void confirmarDose() {
  dosePendente = false;
  doseConfirmada = true;
  doseNaoConfirmada = false;
  digitalWrite(BUZZER_PIN, LOW);
  estadoBuzzer = false;
  Serial.println("[Evento] Dose confirmada pelo botao fisico.");
}

void verificarMedicamento() {
  if (!dosePendente && millis() - ultimoCicloMedicamento >= intervaloMedicamento) {
    iniciarLembreteMedicamento();
  }

  if (dosePendente && millis() - inicioDosePendente >= tempoLimiteConfirmacao) {
    dosePendente = false;
    doseConfirmada = false;
    doseNaoConfirmada = true;
    ultimoCicloMedicamento = millis();
    digitalWrite(BUZZER_PIN, LOW);
    estadoBuzzer = false;
    Serial.println("[Evento] Dose nao confirmada dentro do tempo de demonstracao.");
  }
}

void verificarBotao() {
  bool botaoPressionado = digitalRead(BUTTON_PIN) == LOW;

  if (botaoPressionado && millis() - ultimoCliqueBotao > 500) {
    ultimoCliqueBotao = millis();

    if (dosePendente) {
      confirmarDose();
    }
  }
}

String readMedicationStatus() {
  if (dosePendente) return "Dose pendente";
  if (doseConfirmada) return "Dose confirmada";
  if (doseNaoConfirmada) return "Dose nao confirmada";
  return "Sem dose pendente";
}

String readMedicationStatusSerial() {
  if (dosePendente) return "Dose pendente";
  if (doseConfirmada) return "Dose confirmada";
  if (doseNaoConfirmada) return "Dose nao confirmada";
  return "Sem dose pendente";
}

int medicationCode() {
  if (dosePendente) return 1;
  if (doseConfirmada) return 2;
  if (doseNaoConfirmada) return 3;
  return 0;
}

/***********************************************************************************
 * Alertas e atuadores                                                               *
 ***********************************************************************************/

String readAlertStatus() {
  if (dosePendente) return "Medicamento pendente: confirme pelo botao fisico.";
  if (doseNaoConfirmada) return "Alerta: dose nao confirmada.";
  if (nivelAgua < limiteAguaBaixa) return "Alerta: nivel de agua baixo.";
  if (temperatura > limiteTemperaturaAlta) return "Alerta: ambiente quente para o pet.";
  return "Tudo normal no momento.";
}

String readAlertStatusSerial() {
  if (dosePendente) return "Medicamento pendente: confirme pelo botao fisico.";
  if (doseNaoConfirmada) return "Alerta: dose nao confirmada.";
  if (nivelAgua < limiteAguaBaixa) return "Alerta: nivel de agua baixo.";
  if (temperatura > limiteTemperaturaAlta) return "Alerta: ambiente quente para o pet.";
  return "Tudo normal no momento.";
}

void atualizarLed() {
  bool aguaBaixa = nivelAgua < limiteAguaBaixa;
  bool ambienteQuente = temperatura > limiteTemperaturaAlta;
  bool alertaAtivo = aguaBaixa || ambienteQuente || dosePendente || doseNaoConfirmada;
  digitalWrite(LED_PIN, alertaAtivo ? HIGH : LOW);
}

void atualizarBuzzer() {
  if (!dosePendente) {
    digitalWrite(BUZZER_PIN, LOW);
    estadoBuzzer = false;
    return;
  }

  unsigned long agora = micros();

  if (agora - ultimaAlternanciaBuzzer >= intervaloBuzzerMicros) {
    ultimaAlternanciaBuzzer = agora;
    estadoBuzzer = !estadoBuzzer;
    digitalWrite(BUZZER_PIN, estadoBuzzer ? HIGH : LOW);
  }
}

/***********************************************************************************
 * Página HTML                                                                       *
 ***********************************************************************************/

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html lang="pt-br">
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { margin: 0; font-family: Arial, Helvetica, sans-serif; background: linear-gradient(135deg, #d7f8ef 0%, #dce8ff 100%); color: #1f2933; text-align: center; }
    h1 { margin: 24px 0 8px; font-size: 2.3rem; color: #12324a; }
    .subtitle { margin-bottom: 24px; color: #52616b; font-size: 1rem; }
    .card { display: inline-block; background: #fff; padding: 20px 36px; margin: 14px; border-radius: 16px; box-shadow: 0 4px 15px rgba(0,0,0,0.15); min-width: 210px; vertical-align: top; }
    .card h2 { margin: 10px 0; font-size: 1.5rem; color: #334e68; }
    .value { font-size: 2.5rem; font-weight: bold; color: #059e8a; min-height: 52px; }
    .units { font-size: 1rem; color: #777; margin-top: 8px; }
    .alert-box { max-width: 820px; margin: 24px auto; background: #fff; border-radius: 16px; padding: 18px; font-weight: bold; color: #7f4f24; box-shadow: 0 4px 15px rgba(0,0,0,0.15); }
    .footer { margin: 20px 0; color: #657786; font-size: 0.9rem; }
  </style>
</head>
<body>
  <h1>Clyvo Loop - Clyvo Station</h1>
  <div class="subtitle">Dashboard HTTP para cuidado contínuo do pet</div>

  <div class="card"><h2>Nível de Água</h2><div class="value"><span id="water">%WATER%</span></div><div class="units">%</div></div>
  <div class="card"><h2>Temperatura</h2><div class="value"><span id="temperature">%TEMPERATURE%</span></div><div class="units">&deg;C</div></div>
  <div class="card"><h2>Umidade</h2><div class="value"><span id="humidity">%HUMIDITY%</span></div><div class="units">%</div></div>
  <div class="card"><h2>Medicação</h2><div class="value" style="font-size:1.5rem"><span id="medication">%MEDICATION%</span></div><div class="units">Botão físico confirma a dose</div></div>

  <div class="alert-box" id="alert">%ALERT%</div>
  <div class="footer">A página atualiza os dados a cada 5 segundos. O ThingSpeak recebe dados a cada 20 segundos.</div>

<script>
function updateValue(route, elementId) {
  fetch(route)
    .then(r => r.text())
    .then(data => document.getElementById(elementId).innerHTML = data)
    .catch(() => document.getElementById(elementId).innerHTML = "Erro");
}
setInterval(function () { updateValue("/water", "water"); }, 5000);
setInterval(function () { updateValue("/temperature", "temperature"); }, 5000);
setInterval(function () { updateValue("/humidity", "humidity"); }, 5000);
setInterval(function () { updateValue("/medication", "medication"); }, 5000);
setInterval(function () { updateValue("/alert", "alert"); }, 5000);
</script>
</body>
</html>
)rawliteral";

/***********************************************************************************
 * Servidor web                                                                      *
 ***********************************************************************************/

void handleRoot() {
  String html = index_html;
  html.replace("%WATER%", readWaterLevel());
  html.replace("%TEMPERATURE%", readDHTTemperature());
  html.replace("%HUMIDITY%", readDHTHumidity());
  html.replace("%MEDICATION%", readMedicationStatus());
  html.replace("%ALERT%", readAlertStatus());
  server.send(200, "text/html; charset=UTF-8", html);
}

void handleWater() { server.send(200, "text/plain; charset=UTF-8", readWaterLevel()); }
void handleTemperature() { server.send(200, "text/plain; charset=UTF-8", readDHTTemperature()); }
void handleHumidity() { server.send(200, "text/plain; charset=UTF-8", readDHTHumidity()); }
void handleMedication() { server.send(200, "text/plain; charset=UTF-8", readMedicationStatus()); }
void handleAlert() { server.send(200, "text/plain; charset=UTF-8", readAlertStatus()); }

/***********************************************************************************
 * Impressao organizada no Serial Monitor                                            *
 ***********************************************************************************/

void imprimirResumoSerial() {
  Serial.println("--------------------------------");
  Serial.print("Nivel de agua: ");
  Serial.print(nivelAgua);
  Serial.println("%");
  Serial.print("Temperatura: ");
  Serial.println(temperatura, 1);
  Serial.print("Umidade: ");
  Serial.println(umidade, 1);
  Serial.print("Medicacao: ");
  Serial.println(readMedicationStatusSerial());
  Serial.print("Alerta: ");
  Serial.println(readAlertStatusSerial());
  Serial.println("--------------------------------");
}

/***********************************************************************************
 * Envio ao ThingSpeak                                                               *
 ***********************************************************************************/

void sendThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi desconectado. Dados nao enviados ao ThingSpeak.");
    return;
  }

  if (channelID == 0 || String(writeAPIKey) == "" || String(writeAPIKey) == "SUA_WRITE_API_KEY") {
    Serial.println("[ThingSpeak] Nao configurado: informe o Channel ID e a Write API Key.");
    return;
  }

  ThingSpeak.setField(1, nivelAgua);
  ThingSpeak.setField(2, temperatura);
  ThingSpeak.setField(3, umidade);
  ThingSpeak.setField(4, medicationCode());

  int status = ThingSpeak.writeFields(channelID, writeAPIKey);

  if (status == 200) {
    Serial.println("[ThingSpeak] Dados enviados com sucesso.");
  } else {
    Serial.print("[ThingSpeak] Erro ao enviar. Codigo: ");
    Serial.println(status);
  }
}

/***********************************************************************************
 * Setup e loop                                                                      *
 ***********************************************************************************/

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("================================");
  Serial.println(" CLYVO LOOP - BOOT DO ESP32 ");
  Serial.println("================================");

  dht.begin();

  pinMode(WATER_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  conectarWiFi();
  ThingSpeak.begin(client);

  server.on("/", handleRoot);
  server.on("/water", handleWater);
  server.on("/temperature", handleTemperature);
  server.on("/humidity", handleHumidity);
  server.on("/medication", handleMedication);
  server.on("/alert", handleAlert);
  server.begin();
  Serial.println("Servidor HTTP iniciado.");
  Serial.println("Abra no navegador: http://localhost:8181");

  atualizarSensores();
  imprimirResumoSerial();

  ultimoCicloMedicamento = millis() - (intervaloMedicamento - 10000);
}

void loop() {
  conectarWiFi();
  server.handleClient();

  verificarBotao();
  verificarMedicamento();
  atualizarBuzzer();

  if (millis() - ultimaLeitura >= intervaloLeitura) {
    ultimaLeitura = millis();

    atualizarSensores();
    atualizarLed();
    imprimirResumoSerial();
  }

  if (millis() - ultimoEnvioThingSpeak >= intervaloThingSpeak) {
    ultimoEnvioThingSpeak = millis();
    sendThingSpeak();
  }
}
