/*
  TACHYON ATLAS | PCB demonstrativa | ESP32-WROOM + SIM7600G-H + PC817
  Sem Wi-Fi e sem NEO-6M. Internet, GNSS e SMS pelo SIM7600G-H.

  CONEXOES DA BREAKOUT SIM7600 (G R T K V G S):
    SIM T (TXD) -> ESP32 GPIO16 (RX2)
    SIM R (RXD) -> ESP32 GPIO17 (TX2)
    SIM G       -> GND do ESP32
    SIM V       -> 5V ESTAVEIS (breakout 5-10V; NAO modulo SIM7600 cru)
    SIM K/PWRKEY e S/SLEEP -> de acordo com a sua breakout; nao usados aqui

  PC817, sensor ativo com 12V:
    12V -> chave -> resistor 2,2k -> LED indicador -> PC817 pino 1
    PC817 pino 2 -> GND de 12V
    PC817 pino 4 (coletor) -> GPIO34 e resistor 10k para 3V3 ESP32
    PC817 pino 3 (emissor) -> GND do ESP32
    ON = LOW no GPIO34; OFF = HIGH.

  IMPORTANTE: com ESP32-WROOM CRU, sua alimentacao e 3V3.
  So conecte 5V ao pino VIN/5V se estiver usando DEVKIT com regulador.
  Não ligue os 12V diretamente a qualquer GPIO.

  E-MAIL e FET PRIVADO nao implementados nesta etapa.
*/

#include <Arduino.h>
#include <BluetoothSerial.h>

#define PIN_RX_SIM 16
#define PIN_TX_SIM 17
#define PIN_OPTO   34

// Pode mudar para 0 se nao quiser Bluetooth.
#define USAR_BLUETOOTH 1

HardwareSerial SIM7600(2);
#if USAR_BLUETOOTH
BluetoothSerial SerialBT;
#endif

// ===== CONFIGURACAO =====
const char* APN = "timbrasil.br"; // TIM. Ajuste se trocar de operadora.
const char* TELEFONE = "+55DDDNUMERO"; // ALTERAR para o celular real
const char* FIREBASE_URL =
  "https://SEU-PROJETO-default-rtdb.firebaseio.com/gps.json"
  "?x-http-method-override=PUT";

const uint32_t INTERVALO_FIREBASE_MS = 10000;
const uint32_t DEBOUNCE_MS = 100;
const uint32_t TEMPO_ALERTA_MS = 8000; // sensor ON 8 s => envia um SMS
const uint32_t INTERVALO_RECONECTAR_MS = 30000;

// ===== ESTADO =====
bool modemOK = false;
bool rede4G = false;
bool fixGNSS = false;
bool temUltimaPosicao = false;
bool optoLigado = false;
bool leituraBrutaAnterior = false;
bool smsEmitidoNesteEvento = false;
bool ultimoFirebaseOK = false;
String statusSMS = "AGUARDANDO";
int csq = 99;
int satGPS = 0, satGlonass = 0, satBeidou = 0, satTotal = 0;
double latitude = 0.0, longitude = 0.0;
float altitudeM = 0.0f, velocidadeKmh = 0.0f, hdop = 0.0f;
uint32_t mudouBrutoEm = 0, optoLigadoDesde = 0;
uint32_t ultimoEnvioEm = 0, ultimaTentativaRedeEm = 0;

void loga(const String& msg) {
  Serial.println(msg);
#if USAR_BLUETOOTH
  SerialBT.println(msg);
#endif
}

bool telefoneValido() {
  String n = TELEFONE;
  if (n.length() < 12 || n[0] != '+') return false;
  for (unsigned i = 1; i < n.length(); i++) {
    if (n[i] < '0' || n[i] > '9') return false;
  }
  return true;
}

// Apenas respostas ASCII do modem para o Serial USB. Bluetooth recebe resumos.
void descartarUART(uint32_t duracaoMs = 40) {
  uint32_t inicio = millis();
  while (millis() - inicio < duracaoMs) {
    while (SIM7600.available()) SIM7600.read();
    delay(1);
  }
}

String lerAte(const String& sucesso, const String& erro, uint32_t timeoutMs) {
  String resposta;
  resposta.reserve(600);
  uint32_t inicio = millis();
  while (millis() - inicio < timeoutMs) {
    while (SIM7600.available()) {
      char c = (char)SIM7600.read();
      Serial.write(c);
      if (resposta.length() < 2300) resposta += c;
      if (sucesso.length() && resposta.indexOf(sucesso) >= 0) return resposta;
      if (erro.length() && resposta.indexOf(erro) >= 0) return resposta;
      if (resposta.indexOf("+CME ERROR:") >= 0 ||
          resposta.indexOf("+CMS ERROR:") >= 0) return resposta;
    }
    delay(2);
  }
  return resposta;
}

String at(const String& cmd, uint32_t timeoutMs = 3500) {
  descartarUART();
  Serial.print("\n>> "); Serial.println(cmd);
  SIM7600.println(cmd);
  String r = lerAte("\r\nOK\r\n", "\r\nERROR\r\n", timeoutMs);
  if (r.length() == 0) Serial.println("[TIMEOUT SEM RESPOSTA]");
  return r;
}

bool atOK(const String& cmd, uint32_t timeoutMs = 3500) {
  return at(cmd, timeoutMs).indexOf("\r\nOK\r\n") >= 0;
}

// Atualiza o sensor com debounce. Evento eh ativacao 12V (PC817 liga, GPIO LOW).
void atualizarOpto() {
  bool brutoLigado = (digitalRead(PIN_OPTO) == LOW);
  uint32_t agora = millis();
  if (brutoLigado != leituraBrutaAnterior) {
    leituraBrutaAnterior = brutoLigado;
    mudouBrutoEm = agora;
  }
  if (agora - mudouBrutoEm >= DEBOUNCE_MS && brutoLigado != optoLigado) {
    optoLigado = brutoLigado;
    if (optoLigado) {
      optoLigadoDesde = agora;
      smsEmitidoNesteEvento = false;
      statusSMS = "AGUARDANDO_8S";
      loga("[PC817] SINAL 12V LIGADO");
    } else {
      smsEmitidoNesteEvento = false;
      statusSMS = "AGUARDANDO";
      loga("[PC817] SINAL 12V DESLIGADO");
    }
  }
}

int separarCSV(const String& texto, String campos[], int maxCampos) {
  int n = 0, inicio = 0;
  for (int i = 0; i <= (int)texto.length() && n < maxCampos; i++) {
    if (i == (int)texto.length() || texto[i] == ',') {
      campos[n] = texto.substring(inicio, i);
      campos[n].trim();
      n++;
      inicio = i + 1;
    }
  }
  return n;
}

double gpsDecimal(const String& brutoStr, char hemi) {
  double raw = brutoStr.toDouble();
  int graus = (int)(raw / 100.0);
  double minutos = raw - (double)graus * 100.0;
  double valor = graus + minutos / 60.0;
  return (hemi == 'S' || hemi == 'W') ? -valor : valor;
}

// GNSS detalhado; se nao estiver disponivel, usa o CGPSINFO (ja validado).
void atualizarGNSS() {
  String r = at("AT+CGNSSINFO", 3000);
  int p = r.indexOf("+CGNSSINFO:");
  if (p >= 0) {
    int eol = r.indexOf('\r', p);
    if (eol < 0) eol = r.length();
    String data = r.substring(p + 11, eol);
    data.trim();
    String c[16];
    int n = separarCSV(data, c, 16);
    int modo = (n > 0) ? c[0].toInt() : 0;
    fixGNSS = (modo == 2 || modo == 3) && n >= 12 &&
              c[4].length() && c[5].length() &&
              c[6].length() && c[7].length();
    satGPS = n > 1 ? c[1].toInt() : 0;
    satGlonass = n > 2 ? c[2].toInt() : 0;
    satBeidou = n > 3 ? c[3].toInt() : 0;
    satTotal = satGPS + satGlonass + satBeidou;
    if (fixGNSS) {
      latitude = gpsDecimal(c[4], c[5][0]);
      longitude = gpsDecimal(c[6], c[7][0]);
      altitudeM = c[10].toFloat();
      velocidadeKmh = c[11].toFloat() * 1.852f; // knots -> km/h
      hdop = n > 14 ? c[14].toFloat() : 0.0f;
      temUltimaPosicao = true;
    } else {
      velocidadeKmh = 0;
      hdop = 0;
    }
  } else {
    String fallback = at("AT+CGPSINFO", 3000);
    p = fallback.indexOf("+CGPSINFO:");
    fixGNSS = false;
    satGPS = 0; satGlonass = 0; satBeidou = 0; satTotal = 0;
    if (p >= 0) {
      int eol = fallback.indexOf('\r', p);
      if (eol < 0) eol = fallback.length();
      String data = fallback.substring(p + 10, eol);
      data.trim();
      String c[9];
      int n = separarCSV(data, c, 9);
      if (n >= 8 && c[0].length() && c[1].length() &&
          c[2].length() && c[3].length()) {
        latitude = gpsDecimal(c[0], c[1][0]);
        longitude = gpsDecimal(c[2], c[3][0]);
        altitudeM = c[6].toFloat();
        velocidadeKmh = c[7].toFloat() * 1.852f;
        temUltimaPosicao = true;
        fixGNSS = true;
      }
    }
  }
  loga(String("[GNSS] ") + (fixGNSS ? "FIX" : "SEM FIX") +
       " | SAT=" + String(satTotal) +
       (temUltimaPosicao ? (" | LAT=" + String(latitude, 6) +
                            " LON=" + String(longitude, 6)) : " | SEM POSICAO"));
}

void atualizarCSQ() {
  String r = at("AT+CSQ", 2500);
  int p = r.indexOf("+CSQ:");
  if (p >= 0) {
    int virgula = r.indexOf(',', p);
    if (virgula > p) {
      csq = r.substring(p + 5, virgula).toInt();
    }
  }
  loga("[4G] CSQ: " + String(csq));
}

bool sincronizarModem() {
  for (int i = 0; i < 8; i++) {
    if (atOK("AT", 2000)) {
      modemOK = true;
      atOK("ATE0", 2000);
      atOK("AT+CMEE=2", 2000);
      return true;
    }
    delay(1000);
  }
  loga("[ERRO] SIM7600 nao respondeu AT. Verifique alimentacao, PWRKEY e UART.");
  modemOK = false;
  return false;
}

bool conectar4G() {
  ultimaTentativaRedeEm = millis();
  if (!modemOK && !sincronizarModem()) return false;
  String reg = at("AT+CEREG?", 3000);
  if (reg.indexOf(",1") < 0 && reg.indexOf(",5") < 0) {
    rede4G = false;
    loga("[4G] Aguardando registro na operadora...");
    return false;
  }
  if (!atOK(String("AT+CGDCONT=1,\"IP\",\"") + APN + "\"", 3500)) {
    loga("[4G] Erro configurando APN");
    rede4G = false;
    return false;
  }
  atOK("AT+CGATT=1", 12000);
  atOK("AT+CGACT=1,1", 12000);
  String ip = at("AT+CGPADDR=1", 5000);
  rede4G = ip.indexOf("+CGPADDR: 1,") >= 0 &&
           ip.indexOf("0.0.0.0") < 0;
  loga(rede4G ? "[4G] CONECTADO, IP RECEBIDO" : "[4G] SEM IP / SEM DADOS");
  return rede4G;
}

bool enviarSMS(const String& mensagem) {
  if (!telefoneValido()) {
    loga("[SMS] Configure TELEFONE com +55DDDNUMERO real.");
    return false;
  }
  if (!atOK("AT+CMGF=1", 3000)) return false;
  descartarUART();
  SIM7600.print("AT+CMGS=\"");
  SIM7600.print(TELEFONE);
  SIM7600.print("\"\r");
  String prompt = lerAte(">", "ERROR", 6000);
  if (prompt.indexOf('>') < 0) {
    loga("[SMS] Sem prompt >");
    return false;
  }
  SIM7600.print(mensagem);
  SIM7600.write((uint8_t)26); // CTRL+Z
  String resultado = lerAte("+CMGS:", "ERROR", 35000);
  bool ok = resultado.indexOf("+CMGS:") >= 0;
  if (ok) lerAte("\r\nOK\r\n", "ERROR", 4000);
  loga(ok ? "[SMS] ENVIADO" : "[SMS] FALHOU");
  return ok;
}

String jsonFirebase() {
  String j;
  j.reserve(850);
  j = "{\"device_online\":true";
  j += String(",\"internet_4g\":") + (rede4G ? "true" : "false");
  j += String(",\"gps_fix\":") + (fixGNSS ? "true" : "false");
  j += String(",\"status\":\"") + (fixGNSS ? "GPS OK" : "SEM SATELITE") + "\"";
  j += ",\"latitude\":";
  j += temUltimaPosicao ? String(latitude, 7) : "null";
  j += ",\"longitude\":";
  j += temUltimaPosicao ? String(longitude, 7) : "null";
  j += ",\"altitude\":" + String(altitudeM, 1);
  j += ",\"velocidade_kmh\":" + String(velocidadeKmh, 1);
  j += ",\"satelites\":" + String(satTotal);
  j += ",\"satelites_gps\":" + String(satGPS);
  j += ",\"satelites_glonass\":" + String(satGlonass);
  j += ",\"satelites_beidou\":" + String(satBeidou);
  j += ",\"hdop\":" + String(hdop, 1);
  j += ",\"sinal_4g_csq\":" + String(csq);
  j += String(",\"opto_ligado\":") + (optoLigado ? "true" : "false");
  j += String(",\"lanterna_ligada\":") + (optoLigado ? "true" : "false");
  j += String(",\"sensor_12v\":\"") + (optoLigado ? "LIGADO" : "DESLIGADO") + "\"";

  j += ",\"sms_status\":\"" + statusSMS + "\"";
  j += ",\"ultima_atualizacao\":{\".sv\":\"timestamp\"}"; // horario do Firebase, ms
  j += ",\"uptime_ms\":" + String(millis());
  if (temUltimaPosicao) {
    j += ",\"maps\":\"https://maps.google.com/?q=";
    j += String(latitude, 7) + "," + String(longitude, 7) + "\"";
  }
  j += "}";
  return j;
}

bool enviarFirebase() {
  if (!rede4G) return false;
  String json = jsonFirebase();
  Serial.println("\n[FIREBASE] JSON:");
  Serial.println(json);

  // HTTP(S) nativo do SIM7600: reproduz o POST ja validado no prototipo.
  at("AT+HTTPTERM", 2000); // pode devolver ERROR se nao houver sessao anterior
  if (!atOK("AT+HTTPINIT", 7000)) return false;
  bool parametrosOK =
    atOK("AT+HTTPPARA=\"CID\",1", 3000) &&
    atOK(String("AT+HTTPPARA=\"URL\",\"") + FIREBASE_URL + "\"", 6000) &&
    atOK("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 3000);
  if (!parametrosOK) {
    at("AT+HTTPTERM", 3000);
    return false;
  }

  descartarUART();
  SIM7600.print("AT+HTTPDATA=");
  SIM7600.print(json.length());
  SIM7600.print(",15000\r");
  String prompt = lerAte("DOWNLOAD", "ERROR", 10000);
  if (prompt.indexOf("DOWNLOAD") < 0) {
    at("AT+HTTPTERM", 2000);
    return false;
  }
  SIM7600.print(json);
  String pronto = lerAte("\r\nOK\r\n", "ERROR", 15000);
  if (pronto.indexOf("\r\nOK\r\n") < 0) {
    at("AT+HTTPTERM", 2000);
    return false;
  }

  descartarUART();
  Serial.println("\n>> AT+HTTPACTION=1");
  SIM7600.println("AT+HTTPACTION=1");
  String resultado = lerAte("+HTTPACTION:", "ERROR", 60000);
  int p = resultado.indexOf("+HTTPACTION:");
  int codigo = -1;
  if (p >= 0) {
    int a = resultado.indexOf(',', p);
    int b = resultado.indexOf(',', a + 1);
    if (a >= 0 && b > a) codigo = resultado.substring(a + 1, b).toInt();
  }
  if (codigo < 200 || codigo >= 300) {
    at("AT+HTTPREAD", 4000); // diagnostico do erro no Serial USB
  }
  at("AT+HTTPTERM", 2500);
  ultimoFirebaseOK = (codigo >= 200 && codigo < 300);
  loga("[FIREBASE] HTTP " + String(codigo) +
       (ultimoFirebaseOK ? " | ATUALIZADO" : " | FALHA"));
  return ultimoFirebaseOK;
}

void status() {
  loga("\n=== TACHYON ATLAS | STATUS ===");
  loga(String("Modem: ") + (modemOK ? "OK" : "SEM RESPOSTA"));
  loga(String("Rede 4G: ") + (rede4G ? "ONLINE" : "OFFLINE"));
  loga(String("GNSS: ") + (fixGNSS ? "FIX" : "SEM FIX"));
  loga("Sat: " + String(satTotal) + " | CSQ: " + String(csq));
  if (temUltimaPosicao)
    loga("Lat/Lon: " + String(latitude, 6) + " / " + String(longitude, 6));
  loga(String("PC817 (GPIO34): ") + (optoLigado ? "LIGADO" : "DESLIGADO"));
  loga("SMS: " + statusSMS);
  loga(String("Firebase: ") + (ultimoFirebaseOK ? "OK" : "AINDA SEM SUCESSO"));
}

void executarComando(String s) {
  s.trim(); s.toUpperCase();
  if (!s.length()) return;
  if (s == "STATUS") status();
  else if (s == "GPS") atualizarGNSS();
  else if (s == "SMS") {
    statusSMS = enviarSMS("Tachyon Atlas: SMS manual de teste.") ? "ENVIADO" : "FALHOU";
  }
  else if (s == "4G") conectar4G();
  else if (s == "FIREBASE") enviarFirebase();
  else if (s.startsWith("AT")) at(s, 6000);
  else loga("Comandos: STATUS | GPS | SMS | 4G | FIREBASE | AT...");
}

String bufferUSB, bufferBT;
void receberLinha(Stream& entrada, String& buffer) {
  while (entrada.available()) {
    char c = entrada.read();
    if (c == '\r' || c == '\n') {
      if (buffer.length()) { executarComando(buffer); buffer = ""; }
    } else if (buffer.length() < 110) buffer += c;
  }
}

void setup() {
  Serial.begin(115200);
#if USAR_BLUETOOTH
  SerialBT.begin("TachyonAtlas");
#endif
  // GPIO34 NAO possui pull-up interno. Resistor externo 10k obrigatorio.
  pinMode(PIN_OPTO, INPUT);

  leituraBrutaAnterior = optoLigado = (digitalRead(PIN_OPTO) == LOW);
  mudouBrutoEm = millis();
  optoLigadoDesde = millis();
  // Evita SMS indevido so porque o sensor ja estava ON ao ligar o modulo.
  smsEmitidoNesteEvento = optoLigado;

  SIM7600.begin(115200, SERIAL_8N1, PIN_RX_SIM, PIN_TX_SIM);
  loga("\n===== TACHYON ATLAS PCB =====");
  loga("USB 115200 | Bluetooth TachyonAtlas | Sem Wi-Fi");
  loga("GNSS + 4G + SMS via SIM7600 | PC817 GPIO34");
  loga("Sensor inicial: " + String(optoLigado ? "LIGADO" : "DESLIGADO"));

  delay(5000); // a breakout precisa estar ligada/inicializada
  if (sincronizarModem()) {
    atOK("AT+CMGF=1");
    String gps = at("AT+CGPS?", 3000);
    if (gps.indexOf("+CGPS: 1") < 0) at("AT+CGPS=1", 5000);
    conectar4G();
  }
  // Primeiro envio logo que puder. Interv. posterior de 10s.
  ultimoEnvioEm = millis() - INTERVALO_FIREBASE_MS;
  status();
}

void loop() {
  atualizarOpto();

  if (optoLigado && !smsEmitidoNesteEvento &&
      (millis() - optoLigadoDesde >= TEMPO_ALERTA_MS)) {
    smsEmitidoNesteEvento = true; // apenas um SMS por ativacao
    String msg = "TACHYON ATLAS: sinal 12V ligado na PCB (lanterna de teste).";
    if (temUltimaPosicao)
      msg += " Local: https://maps.google.com/?q=" +
             String(latitude, 6) + "," + String(longitude, 6);
    statusSMS = enviarSMS(msg) ? "ENVIADO" : "FALHOU";
  }

  if (!rede4G && millis() - ultimaTentativaRedeEm >= INTERVALO_RECONECTAR_MS)
    conectar4G();

  if (millis() - ultimoEnvioEm >= INTERVALO_FIREBASE_MS) {
    ultimoEnvioEm = millis();
    if (modemOK) {
      atualizarCSQ();
      atualizarGNSS();
      if (rede4G) enviarFirebase();
    } else if (sincronizarModem()) {
      conectar4G();
    }
  }

  receberLinha(Serial, bufferUSB);
#if USAR_BLUETOOTH
  receberLinha(SerialBT, bufferBT);
#endif
  delay(5);
}
