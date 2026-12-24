/*
================================================================================
TACHYON ATLAS | FIRMWARE DO ESP32 | VERSAO DIDATICA COMENTADA
================================================================================
BASE FIEL: TachyonAtlas_PCB.ino, utilizada no dossie tecnico de 02/11/2026.
Este arquivo preserva TODAS as linhas executaveis da versao original.
Foram acrescentadas apenas explicacoes e exemplos DESATIVADOS com "//".

MAPA DE MODIFICACOES RAPIDAS  (pesquise "AJUSTE" no editor):
  1) PIN_RX_SIM / PIN_TX_SIM  -> comunicacao UART com o SIM7600.
  2) PIN_OPTO               -> entrada do primeiro PC817 (atualmente GPIO34).
  3) USAR_BLUETOOTH         -> 1 liga, 0 desliga terminal Bluetooth Classic.
  4) APN                    -> operadora do chip 4G.
  5) TELEFONE               -> destinatario dos SMS de teste e alerta.
  6) FIREBASE_URL           -> banco e caminho da telemetria (/gps.json).
  7) INTERVALO_FIREBASE_MS  -> periodicidade alvo de publicacao de telemetria.
  8) DEBOUNCE_MS            -> filtro temporal de contatos mecanicos.
  9) TEMPO_ALERTA_MS        -> quantos ms o sinal fica ON antes do SMS.
 10) Texto de 'msg' no loop -> personalizar mensagem de aviso.
 11) Blocos "OPCIONAL 2o PC817" -> exemplo DESATIVADO de expansao.

COMO O SENSOR FUNCIONA:
  12 V na entrada da PCB -> PC817 conduz -> GPIO34 LOW -> optoLigado=true.
  Sem 12 V              -> PC817 aberto -> GPIO34 HIGH por resistor 10k a 3V3.
  O GPIO34 NAO tem pull-up interno. Nao ligue 12 V diretamente ao ESP32.
  O segundo PC817 precisara de circuito de entrada 12 V e outro pull-up 10k.

COMO O PROGRAMA FUNCIONA:
  setup() = prepara USB, Bluetooth, GPIO34, SIM7600, SMS, GNSS e conexao 4G.
  loop()  = le PC817, aciona SMS 1x depois de 8 s, consulta GNSS/CSQ e
            publica JSON no Firebase em intervalos alvo de 10 s.
  OBS.: procedimentos AT/HTTP podem bloquear por segundos. Os 10 s sao
  frequencia ALVO, nao garantia de intervalo exato entre as publicacoes.
  Sem fix, o programa conserva a ultima coordenada valida; gps_fix=false.
  SMS automatico NAO e condicionado ao carro estar armado nesta versao.

COMANDOS DISPONIVEIS NO USB OU BLUETOOTH:
  STATUS | GPS | SMS | 4G | FIREBASE | AT+CSQ | AT+CGPSINFO | outros AT...

SEGURANCA / LIMITES:
  - A entrada PC817 protege a logica de niveis 12 V, mas a PCB final deve
    ter protecoes apropriadas antes de instalar em um carro real.
  - A URL /gps.json nao pode ficar com escrita publica para uso comercial.
  - O HTTPS e executado pelo modem SIM7600, sem usar Wi-Fi do ESP32.
  - A opcao FET e o sistema de e-mails nao estao implementados aqui.
================================================================================
*/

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

// [EXPLICAÇÃO] Carrega recursos básicos da plataforma Arduino (Serial, String, millis, pinos e temporização).
#include <Arduino.h>
// [EXPLICAÇÃO] Habilita Bluetooth Classic SPP, usado como terminal de diagnóstico pelo celular; requer ESP32 compatível.
#include <BluetoothSerial.h>

// [EXPLICAÇÃO] AJUSTE DE PINAGEM: GPIO16 é o RX do ESP32 e recebe o TX/T do SIM7600.
#define PIN_RX_SIM 16
// [EXPLICAÇÃO] AJUSTE DE PINAGEM: GPIO17 é o TX do ESP32 e envia comandos ao RX/R do SIM7600.
#define PIN_TX_SIM 17
// [EXPLICAÇÃO] AJUSTE DE PINAGEM: GPIO34 lê a saída do PC817 (LOW = sinal de 12 V presente).
#define PIN_OPTO   34

// ===== OPCIONAL 2o PC817 | PASSO 1 de 5: definir novo GPIO =====
// #define PIN_OPTO_2 35  // Exemplo: PC817 numero 2, GPIO35 com pull-up EXTERNO 10k a 3V3.
// Ligar segundo PC817: coletor (pino 4) -> GPIO35; emissor (pino 3) -> GND.
// ATENCAO: GPIO35, como GPIO34, NAO oferece pull-up interno.


// Pode mudar para 0 se nao quiser Bluetooth.
// [EXPLICAÇÃO] AJUSTE: 1 ativa o terminal Bluetooth; 0 compila sem Bluetooth. Não altera o transporte 4G.
#define USAR_BLUETOOTH 1

// [EXPLICAÇÃO] Cria uma UART de hardware independente para os comandos AT do modem (UART2).
HardwareSerial SIM7600(2);
// [EXPLICAÇÃO] Diretiva de compilação: os comandos entre #if e #endif só existem quando Bluetooth=1.
#if USAR_BLUETOOTH
// [EXPLICAÇÃO] Cria o canal de comunicação Bluetooth SPP chamado SerialBT.
BluetoothSerial SerialBT;
#endif

// ===== CONFIGURACAO =====
// [EXPLICAÇÃO] AJUSTE DE OPERADORA: APN de dados móveis da TIM. Para outra operadora, consulte a APN correta.
const char* APN = "timbrasil.br"; // TIM. Ajuste se trocar de operadora.
// [EXPLICAÇÃO] AJUSTE OBRIGATÓRIO: telefone com +55, DDD e número; não deixe o texto DDDNUMERO.
const char* TELEFONE = "+55DDDNUMERO"; // ALTERAR para o celular real
// [EXPLICAÇÃO] Esta constante identifica a API REST do Realtime Database; o texto é concatenado nas duas linhas seguintes.
const char* FIREBASE_URL =
  // [EXPLICAÇÃO] AJUSTE DE BANCO: URL de /gps.json no Firebase RTDB. O dispositivo publica o objeto inteiro neste caminho.
  "https://SEU-PROJETO-default-rtdb.firebaseio.com/gps.json"
  // [EXPLICAÇÃO] O parâmetro converte um POST em PUT no Firebase, evitando criar um nó novo a cada publicação.
  "?x-http-method-override=PUT";

// [EXPLICAÇÃO] AJUSTE DE FREQUÊNCIA: intervalo-alvo de atualização em milissegundos, atualmente 10000 = 10 s.
const uint32_t INTERVALO_FIREBASE_MS = 10000;
// [EXPLICAÇÃO] AJUSTE DE ANTIRRUÍDO: debounce de 100 ms; ignora oscilações rápidas de um contato.
const uint32_t DEBOUNCE_MS = 100;
// [EXPLICAÇÃO] AJUSTE DE ALERTA: sinal deve ficar ligado por 8000 ms (= 8 s) para tentar enviar um SMS.
const uint32_t TEMPO_ALERTA_MS = 8000; // sensor ON 8 s => envia um SMS
// [EXPLICAÇÃO] AJUSTE DE RECONEXÃO: aguarda ao menos 30 s entre novas tentativas de restabelecer dados 4G.
const uint32_t INTERVALO_RECONECTAR_MS = 30000;

// ===== ESTADO =====
// [EXPLICAÇÃO] Estado lógico: true quando o firmware considera que o SIM7600 respondeu ao comando AT.
bool modemOK = false;
// [EXPLICAÇÃO] Estado lógico: true depois que a sessão de dados recebeu um IP.
bool rede4G = false;
// [EXPLICAÇÃO] Estado GNSS: true somente quando a resposta atual possui posição válida.
bool fixGNSS = false;
// [EXPLICAÇÃO] Marca que já houve uma posição válida alguma vez; permite conservar última latitude/longitude.
bool temUltimaPosicao = false;
// [EXPLICAÇÃO] Estado estabilizado do sensor PC817; será enviado como opto_ligado e lanterna_ligada.
bool optoLigado = false;
// [EXPLICAÇÃO] Guarda a amostra elétrica anterior para identificar mudanças e reiniciar o debounce.
bool leituraBrutaAnterior = false;
// [EXPLICAÇÃO] Evita reenviar SMS continuamente enquanto o sensor permanece no mesmo evento de ativação.
bool smsEmitidoNesteEvento = false;
// [EXPLICAÇÃO] Guarda se a última tentativa de publicação HTTP retornou código 2xx.
bool ultimoFirebaseOK = false;
// [EXPLICAÇÃO] Texto de acompanhamento do SMS, por exemplo AGUARDANDO, ENVIADO ou FALHOU.
String statusSMS = "AGUARDANDO";
// [EXPLICAÇÃO] Nível de sinal celular CSQ; 99 indica indisponível ou não informado.
int csq = 99;
// [EXPLICAÇÃO] Contagem separada por constelação e total de satélites informados pelo modem.
int satGPS = 0, satGlonass = 0, satBeidou = 0, satTotal = 0;
// [EXPLICAÇÃO] Última coordenada conhecida em graus decimais; só passa a valer após primeiro fix.
double latitude = 0.0, longitude = 0.0;
// [EXPLICAÇÃO] Altitude em metros, velocidade em km/h e HDOP, conforme dados do receptor GNSS.
float altitudeM = 0.0f, velocidadeKmh = 0.0f, hdop = 0.0f;
// [EXPLICAÇÃO] Relógios de debounce e do início do período em que o PC817 permaneceu ligado.
uint32_t mudouBrutoEm = 0, optoLigadoDesde = 0;
// [EXPLICAÇÃO] Relógios que controlam o próximo envio Firebase e a limitação de tentativas de reconexão.
uint32_t ultimoEnvioEm = 0, ultimaTentativaRedeEm = 0;

// ===== OPCIONAL 2o PC817 | PASSO 2 de 5: variaveis adicionais =====
// bool opto2Ligado = false;                 // Estado do segundo sensor filtrado.
// bool leituraBrutaAnterior2 = false;       // Leitura anterior para debounce.
// uint32_t mudouBrutoEm2 = 0;               // Momento da ultima variacao bruta.


// [EXPLICAÇÃO] FUNÇÃO loga(): envia uma linha de diagnóstico ao computador e opcionalmente ao celular.
void loga(const String& msg) {
  // [EXPLICAÇÃO] Mostra a mensagem no Monitor Serial USB da Arduino IDE.
  Serial.println(msg);
// [EXPLICAÇÃO] Diretiva de compilação condiciona a presença desta parte do firmware.
#if USAR_BLUETOOTH
  // [EXPLICAÇÃO] Quando Bluetooth está habilitado, repete o resumo no aplicativo de terminal Bluetooth.
  SerialBT.println(msg);
#endif
}

// [EXPLICAÇÃO] FUNÇÃO telefoneValido(): confere formato mínimo antes de tentar gastar um SMS.
bool telefoneValido() {
  // [EXPLICAÇÃO] Copia o telefone configurado para validar os caracteres, sem modificar a constante.
  String n = TELEFONE;
  // [EXPLICAÇÃO] Recusa números muito curtos e números sem prefixo internacional “+”.
  if (n.length() < 12 || n[0] != '+') return false;
  // [EXPLICAÇÃO] Varre cada caractere depois do “+” para conferir se é um dígito.
  for (unsigned i = 1; i < n.length(); i++) {
    // [EXPLICAÇÃO] Recusa letras, espaços, hífens e outros caracteres inesperados.
    if (n[i] < '0' || n[i] > '9') return false;
  }
  // [EXPLICAÇÃO] Indica que o telefone passou pela checagem sintática básica; não valida titularidade.
  return true;
}

// Apenas respostas ASCII do modem para o Serial USB. Bluetooth recebe resumos.
// [EXPLICAÇÃO] FUNÇÃO descartarUART(): elimina bytes pendentes antes de um novo comando AT.
void descartarUART(uint32_t duracaoMs = 40) {
  // [EXPLICAÇÃO] Registra o instante em que começou a esvaziar o buffer.
  uint32_t inicio = millis();
  // [EXPLICAÇÃO] Executa a limpeza pelo período passado ou pelo valor padrão de 40 ms.
  while (millis() - inicio < duracaoMs) {
    // [EXPLICAÇÃO] Consome os bytes que já chegaram da UART do modem para evitar confundir respostas antigas.
    while (SIM7600.available()) SIM7600.read();
    // [EXPLICAÇÃO] Pequena pausa para não monopolizar a CPU enquanto aguarda os bytes.
    delay(1);
  }
}

// [EXPLICAÇÃO] FUNÇÃO lerAte(): recebe respostas AT até sucesso, erro ou expiração do tempo.
String lerAte(const String& sucesso, const String& erro, uint32_t timeoutMs) {
  // [EXPLICAÇÃO] Cria a String que receberá os bytes da resposta.
  String resposta;
  // [EXPLICAÇÃO] Reserva memória inicial para reduzir realocações frequentes de String.
  resposta.reserve(600);
  // [EXPLICAÇÃO] Marca a hora inicial para limitar o tempo de espera.
  uint32_t inicio = millis();
  // [EXPLICAÇÃO] Limita o processamento ao timeout pedido, evitando esperar para sempre.
  while (millis() - inicio < timeoutMs) {
    // [EXPLICAÇÃO] Só tenta ler quando houver bytes disponíveis na UART.
    while (SIM7600.available()) {
      // [EXPLICAÇÃO] Lê exatamente um byte do SIM7600.
      char c = (char)SIM7600.read();
      // [EXPLICAÇÃO] Exibe os bytes brutos só no USB para facilitar depuração; Bluetooth recebe apenas resumos.
      Serial.write(c);
      // [EXPLICAÇÃO] Evita crescimento ilimitado da String se o modem enviar dados inesperados.
      if (resposta.length() < 2300) resposta += c;
      // [EXPLICAÇÃO] Se encontrou o texto esperado, termina imediatamente e devolve a resposta.
      if (sucesso.length() && resposta.indexOf(sucesso) >= 0) return resposta;
      // [EXPLICAÇÃO] Se encontrou o erro genérico esperado, termina e devolve a resposta.
      if (erro.length() && resposta.indexOf(erro) >= 0) return resposta;
      // [EXPLICAÇÃO] Detecta erro estendido de comandos AT (CME), mesmo que o chamador esperasse OK.
      if (resposta.indexOf("+CME ERROR:") >= 0 ||
          // [EXPLICAÇÃO] Também interrompe o processamento ao encontrar erro específico de SMS (CMS).
          resposta.indexOf("+CMS ERROR:") >= 0) return resposta;
    }
    // [EXPLICAÇÃO] Cede brevemente tempo ao sistema entre as leituras.
    delay(2);
  }
  // [EXPLICAÇÃO] Devolve tudo que recebeu, inclusive em caso de timeout para análise.
  return resposta;
}

// [EXPLICAÇÃO] FUNÇÃO at(): envia um comando AT completo e captura a resposta do modem.
String at(const String& cmd, uint32_t timeoutMs = 3500) {
  // [EXPLICAÇÃO] Limpa resíduos do comando anterior para reduzir respostas misturadas.
  descartarUART();
  // [EXPLICAÇÃO] Imprime no computador qual comando está sendo executado; o modem recebe na próxima linha.
  Serial.print("\n>> "); Serial.println(cmd);
  // [EXPLICAÇÃO] Transmite o comando com final de linha para o SIM7600.
  SIM7600.println(cmd);
  // [EXPLICAÇÃO] Espera OK ou ERROR no formato CR/LF; a resposta pode conter dados antes do resultado.
  String r = lerAte("\r\nOK\r\n", "\r\nERROR\r\n", timeoutMs);
  // [EXPLICAÇÃO] Se nada chegou, informa timeout no monitor USB.
  if (r.length() == 0) Serial.println("[TIMEOUT SEM RESPOSTA]");
  // [EXPLICAÇÃO] Retorna o texto recebido para a função que chamou.
  return r;
}

// [EXPLICAÇÃO] FUNÇÃO atOK(): atalho que retorna true apenas quando o comando recebeu OK completo.
bool atOK(const String& cmd, uint32_t timeoutMs = 3500) {
  // [EXPLICAÇÃO] Procura o token CR/LF OK CR/LF, evitando confundir palavras maiores com o comando aceito.
  return at(cmd, timeoutMs).indexOf("\r\nOK\r\n") >= 0;
}

// Atualiza o sensor com debounce. Evento eh ativacao 12V (PC817 liga, GPIO LOW).
// [EXPLICAÇÃO] FUNÇÃO atualizarOpto(): converte a entrada 12 V via PC817 em evento estável com debounce.
void atualizarOpto() {
  // [EXPLICAÇÃO] LOW no GPIO34 significa PC817 conduzindo e sinal de 12 V ativo.
  bool brutoLigado = (digitalRead(PIN_OPTO) == LOW);
  // [EXPLICAÇÃO] Lê o relógio monotônico do ESP32, útil para comparar intervalos.
  uint32_t agora = millis();
  // [EXPLICAÇÃO] Detecta mudança instantânea do estado elétrico, mesmo antes do debounce.
  if (brutoLigado != leituraBrutaAnterior) {
    // [EXPLICAÇÃO] Salva o novo estado bruto observado.
    leituraBrutaAnterior = brutoLigado;
    // [EXPLICAÇÃO] Marca quando aconteceu a última transição bruta.
    mudouBrutoEm = agora;
  }
  // [EXPLICAÇÃO] Só aceita mudança depois de DEBOUNCE_MS sem oscilar e se diferente do estado oficial.
  if (agora - mudouBrutoEm >= DEBOUNCE_MS && brutoLigado != optoLigado) {
    // [EXPLICAÇÃO] Atualiza o estado oficial do sensor, publicado no Firebase.
    optoLigado = brutoLigado;
    // [EXPLICAÇÃO] Entra na rotina de ativação (sensor acabou de passar para ligado).
    if (optoLigado) {
      // [EXPLICAÇÃO] Inicia a contagem do tempo contínuo que antecede o SMS automático.
      optoLigadoDesde = agora;
      // [EXPLICAÇÃO] Permite disparar um SMS para este novo evento.
      smsEmitidoNesteEvento = false;
      // [EXPLICAÇÃO] Indica que o sensor está ativo, mas ainda aguardando o temporizador.
      statusSMS = "AGUARDANDO_8S";
      // [EXPLICAÇÃO] Registra a ativação no USB e no Bluetooth.
      loga("[PC817] SINAL 12V LIGADO");
    // [EXPLICAÇÃO] Caso contrário, o sensor foi desligado.
    } else {
      // [EXPLICAÇÃO] Rearma o sistema para disparar novamente em uma futura ativação.
      smsEmitidoNesteEvento = false;
      // [EXPLICAÇÃO] Limpa o estado do SMS para AGUARDANDO.
      statusSMS = "AGUARDANDO";
      // [EXPLICAÇÃO] Registra a desativação para acompanhar a bancada.
      loga("[PC817] SINAL 12V DESLIGADO");
    }
  }
}

// ===== OPCIONAL 2o PC817 | PASSO 3 de 5: funcao de leitura =====
// Descomente TODO o bloco abaixo somente depois de definir PIN_OPTO_2
// e criar as variaveis do PASSO 2. A funcao imita o debounce do PC817 atual.
// void atualizarOpto2() {
//   bool bruto2 = (digitalRead(PIN_OPTO_2) == LOW); // LOW = entrada 12 V ativa.
//   uint32_t agora2 = millis();                     // Tempo desde inicio do ESP32.
//   if (bruto2 != leituraBrutaAnterior2) {         // Houve mudanca bruta?
//     leituraBrutaAnterior2 = bruto2;               // Armazena a nova amostra.
//     mudouBrutoEm2 = agora2;                       // Reinicia tempo de estabilizacao.
//   }
//   if (agora2 - mudouBrutoEm2 >= DEBOUNCE_MS) {   // Ja estabilizou?
//     opto2Ligado = bruto2;                         // Atualiza o estado real.
//   }
// }


// [EXPLICAÇÃO] FUNÇÃO separarCSV(): divide os campos separados por vírgulas das respostas do GNSS.
int separarCSV(const String& texto, String campos[], int maxCampos) {
  // [EXPLICAÇÃO] n conta campos encontrados; inicio aponta para o primeiro caractere do campo atual.
  int n = 0, inicio = 0;
  // [EXPLICAÇÃO] Varre o texto até o fim ou até preencher o vetor de saída.
  for (int i = 0; i <= (int)texto.length() && n < maxCampos; i++) {
    // [EXPLICAÇÃO] Reconhece fim de campo quando aparece uma vírgula ou termina a resposta.
    if (i == (int)texto.length() || texto[i] == ',') {
      // [EXPLICAÇÃO] Copia somente o trecho que pertence a este campo.
      campos[n] = texto.substring(inicio, i);
      // [EXPLICAÇÃO] Remove espaços extras antes/depois do valor.
      campos[n].trim();
      // [EXPLICAÇÃO] Aumenta a quantidade de campos processados.
      n++;
      // [EXPLICAÇÃO] Passa a apontar para o campo seguinte.
      inicio = i + 1;
    }
  }
  // [EXPLICAÇÃO] Retorna quantos campos úteis foram preenchidos no vetor.
  return n;
}

// [EXPLICAÇÃO] FUNÇÃO gpsDecimal(): converte graus e minutos do formato NMEA para graus decimais.
double gpsDecimal(const String& brutoStr, char hemi) {
  // [EXPLICAÇÃO] Converte o valor textual como 2330.000000 em número decimal intermediário.
  double raw = brutoStr.toDouble();
  // [EXPLICAÇÃO] Extrai os graus inteiros, por exemplo 23.
  int graus = (int)(raw / 100.0);
  // [EXPLICAÇÃO] Calcula a parte correspondente aos minutos, por exemplo 30.000000.
  double minutos = raw - (double)graus * 100.0;
  // [EXPLICAÇÃO] Soma graus e minutos/60 para obter latitude ou longitude decimal.
  double valor = graus + minutos / 60.0;
  // [EXPLICAÇÃO] Sul e Oeste recebem sinal negativo; Norte e Leste permanecem positivos.
  return (hemi == 'S' || hemi == 'W') ? -valor : valor;
}

// GNSS detalhado; se nao estiver disponivel, usa o CGPSINFO (ja validado).
// [EXPLICAÇÃO] FUNÇÃO atualizarGNSS(): pede a posição GNSS ao modem e atualiza variáveis globais.
void atualizarGNSS() {
  // [EXPLICAÇÃO] Consulta AT+CGNSSINFO, comando com fix, satélites e outras métricas.
  String r = at("AT+CGNSSINFO", 3000);
  // [EXPLICAÇÃO] Procura no texto recebido onde começam os campos GNSS.
  int p = r.indexOf("+CGNSSINFO:");
  // [EXPLICAÇÃO] Se o comando retornou cabeçalho reconhecível, trata os dados detalhados.
  if (p >= 0) {
    // [EXPLICAÇÃO] Localiza o fim da linha da resposta.
    int eol = r.indexOf('\r', p);
    // [EXPLICAÇÃO] Se não houver retorno de carro, usa o fim do texto disponível.
    if (eol < 0) eol = r.length();
    // [EXPLICAÇÃO] Recorta a lista de valores sem o prefixo AT.
    String data = r.substring(p + 11, eol);
    // [EXPLICAÇÃO] Retira espaços residuais do trecho recortado.
    data.trim();
    // [EXPLICAÇÃO] Separa 16 possíveis campos GNSS; só utiliza os que chegaram.
    String c[16];
    // [EXPLICAÇÃO] Recebe quantos valores foram realmente extraídos.
    int n = separarCSV(data, c, 16);
    // [EXPLICAÇÃO] Lê o tipo de fix: no programa, 2 e 3 representam posições aceitas.
    int modo = (n > 0) ? c[0].toInt() : 0;
    // [EXPLICAÇÃO] Combina o fix mode com quantidade mínima de campos recebidos.
    fixGNSS = (modo == 2 || modo == 3) && n >= 12 &&
              // [EXPLICAÇÃO] Verifica que latitude e hemisfério da latitude não estão vazios.
              c[4].length() && c[5].length() &&
              // [EXPLICAÇÃO] Verifica que longitude e hemisfério da longitude não estão vazios.
              c[6].length() && c[7].length();
    // [EXPLICAÇÃO] Lê a quantidade de satélites GPS informada pelo módulo.
    satGPS = n > 1 ? c[1].toInt() : 0;
    // [EXPLICAÇÃO] Lê os satélites GLONASS, se este campo estiver presente.
    satGlonass = n > 2 ? c[2].toInt() : 0;
    // [EXPLICAÇÃO] Lê os satélites BeiDou, se este campo estiver presente.
    satBeidou = n > 3 ? c[3].toInt() : 0;
    // [EXPLICAÇÃO] Soma os valores para o total exibido no site.
    satTotal = satGPS + satGlonass + satBeidou;
    // [EXPLICAÇÃO] Só substitui a localização conservada quando há um fix considerado válido.
    if (fixGNSS) {
      // [EXPLICAÇÃO] Converte latitude para graus decimais com sinal.
      latitude = gpsDecimal(c[4], c[5][0]);
      // [EXPLICAÇÃO] Converte longitude para graus decimais com sinal.
      longitude = gpsDecimal(c[6], c[7][0]);
      // [EXPLICAÇÃO] Converte altitude em texto para número em metros.
      altitudeM = c[10].toFloat();
      // [EXPLICAÇÃO] Transforma a velocidade fornecida em nós para km/h usando fator 1,852.
      velocidadeKmh = c[11].toFloat() * 1.852f; // knots -> km/h
      // [EXPLICAÇÃO] Lê HDOP, quando disponível, para indicar geometria da solução GNSS.
      hdop = n > 14 ? c[14].toFloat() : 0.0f;
      // [EXPLICAÇÃO] Marca que uma posição real já foi obtida e pode ser exibida mesmo após perder fix.
      temUltimaPosicao = true;
    // [EXPLICAÇÃO] Se não há fix, entra no comportamento de localização temporariamente indisponível.
    } else {
      // [EXPLICAÇÃO] Zera a velocidade para não exibir velocidade antiga como atual.
      velocidadeKmh = 0;
      // [EXPLICAÇÃO] Zera o HDOP quando não há leitura confiável nesta atualização.
      hdop = 0;
    }
  // [EXPLICAÇÃO] Quando CGNSSINFO não veio, tenta o comando alternativo CGPSINFO.
  } else {
    // [EXPLICAÇÃO] Consulta AT+CGPSINFO, previamente validado neste módulo durante os testes.
    String fallback = at("AT+CGPSINFO", 3000);
    // [EXPLICAÇÃO] Localiza o começo da resposta alternativa.
    p = fallback.indexOf("+CGPSINFO:");
    // [EXPLICAÇÃO] Parte de sem fix até comprovar que existem campos válidos.
    fixGNSS = false;
    // [EXPLICAÇÃO] Zera contagens de constelações porque CGPSINFO não fornece estes totais aqui.
    satGPS = 0; satGlonass = 0; satBeidou = 0; satTotal = 0;
    // [EXPLICAÇÃO] Se existe resposta com o prefixo esperado, continua o processamento.
    if (p >= 0) {
      // [EXPLICAÇÃO] Localiza o término da linha CGPSINFO.
      int eol = fallback.indexOf('\r', p);
      // [EXPLICAÇÃO] Se não houver CR, usa todo o texto disponível.
      if (eol < 0) eol = fallback.length();
      // [EXPLICAÇÃO] Separa os valores da resposta e remove o prefixo.
      String data = fallback.substring(p + 10, eol);
      // [EXPLICAÇÃO] Retira espaços excedentes.
      data.trim();
      // [EXPLICAÇÃO] Prepara os 9 campos esperados da resposta alternativa.
      String c[9];
      // [EXPLICAÇÃO] Separa os campos usando vírgulas.
      int n = separarCSV(data, c, 9);
      // [EXPLICAÇÃO] Confirma haver ao menos oito campos e latitude/hemisfério preenchidos.
      if (n >= 8 && c[0].length() && c[1].length() &&
          // [EXPLICAÇÃO] Também confirma longitude/hemisfério presentes.
          c[2].length() && c[3].length()) {
        // [EXPLICAÇÃO] Atualiza a latitude decimal com sinal Sul ou Norte.
        latitude = gpsDecimal(c[0], c[1][0]);
        // [EXPLICAÇÃO] Atualiza a longitude decimal com sinal Oeste ou Leste.
        longitude = gpsDecimal(c[2], c[3][0]);
        // [EXPLICAÇÃO] Atualiza a altitude informada.
        altitudeM = c[6].toFloat();
        // [EXPLICAÇÃO] Converte velocidade para km/h.
        velocidadeKmh = c[7].toFloat() * 1.852f;
        // [EXPLICAÇÃO] Registra que agora existe posição válida conservada.
        temUltimaPosicao = true;
        // [EXPLICAÇÃO] Define fix válido pelo retorno alternativo.
        fixGNSS = true;
      }
    }
  }
  // [EXPLICAÇÃO] Produz resumo do estado GNSS para os dois terminais.
  loga(String("[GNSS] ") + (fixGNSS ? "FIX" : "SEM FIX") +
       // [EXPLICAÇÃO] Inclui número de satélites, quando disponíveis.
       " | SAT=" + String(satTotal) +
       // [EXPLICAÇÃO] Inclui a última latitude se existe posição conhecida.
       (temUltimaPosicao ? (" | LAT=" + String(latitude, 6) +
                            // [EXPLICAÇÃO] Inclui longitude ou o texto SEM POSICAO se nunca houve fix.
                            " LON=" + String(longitude, 6)) : " | SEM POSICAO"));
}

// [EXPLICAÇÃO] FUNÇÃO atualizarCSQ(): pergunta ao modem a intensidade simplificada do sinal celular.
void atualizarCSQ() {
  // [EXPLICAÇÃO] Envia AT+CSQ e captura a resposta.
  String r = at("AT+CSQ", 2500);
  // [EXPLICAÇÃO] Procura o campo +CSQ no retorno.
  int p = r.indexOf("+CSQ:");
  // [EXPLICAÇÃO] Somente processa se o campo foi encontrado.
  if (p >= 0) {
    // [EXPLICAÇÃO] Procura a vírgula que separa intensidade de erro de bits.
    int virgula = r.indexOf(',', p);
    // [EXPLICAÇÃO] Confirma que a vírgula encontrada pertence ao campo.
    if (virgula > p) {
      // [EXPLICAÇÃO] Extrai o primeiro número CSQ e o guarda para enviar ao Firebase.
      csq = r.substring(p + 5, virgula).toInt();
    }
  }
  // [EXPLICAÇÃO] Mostra CSQ na saída de diagnóstico; 99 significa sem leitura útil.
  loga("[4G] CSQ: " + String(csq));
}

// [EXPLICAÇÃO] FUNÇÃO sincronizarModem(): testa até oito vezes se a UART responde AT.
bool sincronizarModem() {
  // [EXPLICAÇÃO] Laço de oito tentativas de sincronização.
  for (int i = 0; i < 8; i++) {
    // [EXPLICAÇÃO] Se respondeu OK a um comando AT simples, a ligação lógica está operacional.
    if (atOK("AT", 2000)) {
      // [EXPLICAÇÃO] Atualiza o indicador de modem acessível.
      modemOK = true;
      // [EXPLICAÇÃO] Desliga o eco dos comandos AT para reduzir duplicações no log.
      atOK("ATE0", 2000);
      // [EXPLICAÇÃO] Pede erros AT mais explicativos.
      atOK("AT+CMEE=2", 2000);
      // [EXPLICAÇÃO] Sai com sucesso logo que o modem responder.
      return true;
    }
    // [EXPLICAÇÃO] Espera antes de tentar novamente.
    delay(1000);
  }
  // [EXPLICAÇÃO] Exibe orientação de diagnóstico se não houve resposta a nenhuma tentativa.
  loga("[ERRO] SIM7600 nao respondeu AT. Verifique alimentacao, PWRKEY e UART.");
  // [EXPLICAÇÃO] Registra falha de sincronização.
  modemOK = false;
  // [EXPLICAÇÃO] Informa ao código chamador que a operação falhou.
  return false;
}

// [EXPLICAÇÃO] FUNÇÃO conectar4G(): prepara a sessão de dados móveis e verifica se recebeu IP.
bool conectar4G() {
  // [EXPLICAÇÃO] Guarda o horário da tentativa para limitar reconexões.
  ultimaTentativaRedeEm = millis();
  // [EXPLICAÇÃO] Se necessário, sincroniza o modem; interrompe em caso de erro.
  if (!modemOK && !sincronizarModem()) return false;
  // [EXPLICAÇÃO] Pergunta se o chip está registrado na rede LTE.
  String reg = at("AT+CEREG?", 3000);
  // [EXPLICAÇÃO] Considera registro de origem ou roaming (códigos 1 ou 5 no retorno).
  if (reg.indexOf(",1") < 0 && reg.indexOf(",5") < 0) {
    // [EXPLICAÇÃO] Desativa o indicador de dados se não está registrado.
    rede4G = false;
    // [EXPLICAÇÃO] Mostra que a rede ainda não está disponível.
    loga("[4G] Aguardando registro na operadora...");
    // [EXPLICAÇÃO] Não tenta abrir dados sem registro LTE.
    return false;
  }
  // [EXPLICAÇÃO] Informa APN ao modem no contexto PDP número 1 e verifica aceitação.
  if (!atOK(String("AT+CGDCONT=1,\"IP\",\"") + APN + "\"", 3500)) {
    // [EXPLICAÇÃO] Diagnóstico se o modem recusar a APN.
    loga("[4G] Erro configurando APN");
    // [EXPLICAÇÃO] Garante que o estado 4G fique offline nesta falha.
    rede4G = false;
    // [EXPLICAÇÃO] Encerra esta tentativa e permite nova tentativa depois.
    return false;
  }
  // [EXPLICAÇÃO] Pede associação ao serviço de dados móveis.
  atOK("AT+CGATT=1", 12000);
  // [EXPLICAÇÃO] Pede ativação do contexto PDP definido.
  atOK("AT+CGACT=1,1", 12000);
  // [EXPLICAÇÃO] Consulta o IP atribuído no contexto de dados número 1.
  String ip = at("AT+CGPADDR=1", 5000);
  // [EXPLICAÇÃO] Procura o prefixo de IP na resposta para identificar contexto ativo.
  rede4G = ip.indexOf("+CGPADDR: 1,") >= 0 &&
           // [EXPLICAÇÃO] Rejeita o endereço nulo 0.0.0.0.
           ip.indexOf("0.0.0.0") < 0;
  // [EXPLICAÇÃO] Mostra o resultado resumido também no terminal Bluetooth.
  loga(rede4G ? "[4G] CONECTADO, IP RECEBIDO" : "[4G] SEM IP / SEM DADOS");
  // [EXPLICAÇÃO] Retorna sucesso ou falha para o loop principal.
  return rede4G;
}

// [EXPLICAÇÃO] FUNÇÃO enviarSMS(): envia uma mensagem via chip SIM7600, sem depender do site.
bool enviarSMS(const String& mensagem) {
  // [EXPLICAÇÃO] Antes de enviar, valida o telefone configurado.
  if (!telefoneValido()) {
    // [EXPLICAÇÃO] Informa o que precisa ser corrigido caso o telefone seja placeholder.
    loga("[SMS] Configure TELEFONE com +55DDDNUMERO real.");
    // [EXPLICAÇÃO] Cancela se o telefone não é válido.
    return false;
  }
  // [EXPLICAÇÃO] Seleciona SMS em modo texto; só prossegue se o modem aceitar.
  if (!atOK("AT+CMGF=1", 3000)) return false;
  // [EXPLICAÇÃO] Descarta respostas pendentes antes de iniciar a mensagem.
  descartarUART();
  // [EXPLICAÇÃO] Começa AT+CMGS com abertura de aspas do número do destinatário.
  SIM7600.print("AT+CMGS=\"");
  // [EXPLICAÇÃO] Escreve o destinatário na UART do modem.
  SIM7600.print(TELEFONE);
  // [EXPLICAÇÃO] Fecha as aspas e finaliza o comando para pedir o prompt.
  SIM7600.print("\"\r");
  // [EXPLICAÇÃO] Espera o sinal “>”, que significa que o modem está pronto para receber o texto.
  String prompt = lerAte(">", "ERROR", 6000);
  // [EXPLICAÇÃO] Confirma que o prompt “>” realmente foi recebido.
  if (prompt.indexOf('>') < 0) {
    // [EXPLICAÇÃO] Registra a falha do prompt no diagnóstico.
    loga("[SMS] Sem prompt >");
    // [EXPLICAÇÃO] Não tenta escrever o corpo sem prompt.
    return false;
  }
  // [EXPLICAÇÃO] Envia o texto do SMS como bytes ao modem.
  SIM7600.print(mensagem);
  // [EXPLICAÇÃO] Finaliza o envio com caractere ASCII 26 (Ctrl+Z), sem atalhos do editor.
  SIM7600.write((uint8_t)26); // CTRL+Z
  // [EXPLICAÇÃO] Espera aceitação da mensagem ou ERROR por até 35 segundos.
  String resultado = lerAte("+CMGS:", "ERROR", 35000);
  // [EXPLICAÇÃO] Confirma que o modem retornou uma referência de mensagem +CMGS.
  bool ok = resultado.indexOf("+CMGS:") >= 0;
  // [EXPLICAÇÃO] Caso aceito, tenta ler também o OK final.
  if (ok) lerAte("\r\nOK\r\n", "ERROR", 4000);
  // [EXPLICAÇÃO] Registra resultado; +CMGS confirma aceite pelo modem/rede, não a leitura pelo destinatário.
  loga(ok ? "[SMS] ENVIADO" : "[SMS] FALHOU");
  // [EXPLICAÇÃO] Devolve sucesso/falha para atualizar sms_status.
  return ok;
}

// [EXPLICAÇÃO] FUNÇÃO jsonFirebase(): transforma os estados do ESP32 em objeto JSON para /gps.
String jsonFirebase() {
  // [EXPLICAÇÃO] Cria o buffer de texto que será enviado via HTTPS.
  String j;
  // [EXPLICAÇÃO] Reserva memória estimada para reduzir realocações ao concatenar campos.
  j.reserve(850);
  // [EXPLICAÇÃO] Inicia JSON com device_online=true, informando que houve publicação.
  j = "{\"device_online\":true";
  // [EXPLICAÇÃO] Adiciona internet_4g de acordo com o estado local da conexão de dados.
  j += String(",\"internet_4g\":") + (rede4G ? "true" : "false");
  // [EXPLICAÇÃO] Adiciona gps_fix, que diz se a localização desta leitura é válida.
  j += String(",\"gps_fix\":") + (fixGNSS ? "true" : "false");
  // [EXPLICAÇÃO] Adiciona texto legível do GNSS (GPS OK / SEM SATELITE).
  j += String(",\"status\":\"") + (fixGNSS ? "GPS OK" : "SEM SATELITE") + "\"";
  // [EXPLICAÇÃO] Inicia o campo numérico latitude.
  j += ",\"latitude\":";
  // [EXPLICAÇÃO] Se nunca houve fix, manda null; senão envia a última latitude conhecida.
  j += temUltimaPosicao ? String(latitude, 7) : "null";
  // [EXPLICAÇÃO] Inicia o campo numérico longitude.
  j += ",\"longitude\":";
  // [EXPLICAÇÃO] Se nunca houve fix, manda null; senão envia última longitude.
  j += temUltimaPosicao ? String(longitude, 7) : "null";
  // [EXPLICAÇÃO] Adiciona a altitude em metros com uma casa decimal.
  j += ",\"altitude\":" + String(altitudeM, 1);
  // [EXPLICAÇÃO] Adiciona a velocidade em km/h com uma casa decimal.
  j += ",\"velocidade_kmh\":" + String(velocidadeKmh, 1);
  // [EXPLICAÇÃO] Adiciona o total de satélites informados.
  j += ",\"satelites\":" + String(satTotal);
  // [EXPLICAÇÃO] Adiciona a quantidade de satélites GPS.
  j += ",\"satelites_gps\":" + String(satGPS);
  // [EXPLICAÇÃO] Adiciona a quantidade de satélites GLONASS.
  j += ",\"satelites_glonass\":" + String(satGlonass);
  // [EXPLICAÇÃO] Adiciona a quantidade de satélites BeiDou.
  j += ",\"satelites_beidou\":" + String(satBeidou);
  // [EXPLICAÇÃO] Adiciona HDOP para avaliação de qualidade geométrica.
  j += ",\"hdop\":" + String(hdop, 1);
  // [EXPLICAÇÃO] Adiciona CSQ, intensidade celular.
  j += ",\"sinal_4g_csq\":" + String(csq);
  // [EXPLICAÇÃO] Publica a leitura digital do PC817 como booleano.
  j += String(",\"opto_ligado\":") + (optoLigado ? "true" : "false");
  // [EXPLICAÇÃO] Mantém o nome amigável lanterna_ligada para o painel da PCB.
  j += String(",\"lanterna_ligada\":") + (optoLigado ? "true" : "false");
  // [EXPLICAÇÃO] Oferece versão textual LIGADO/DESLIGADO do mesmo sinal.
  j += String(",\"sensor_12v\":\"") + (optoLigado ? "LIGADO" : "DESLIGADO") + "\"";

  // ===== OPCIONAL 2o PC817 | PASSO 4 de 5: publicar no Firebase =====
  // j += String(",\"opto2_ligado\":") + (opto2Ligado ? "true" : "false");
  // Ative esta linha depois do PASSO 2/3. O segundo indicador do site le esse campo.

  // [EXPLICAÇÃO] Publica o estágio atual de envio de SMS.
  j += ",\"sms_status\":\"" + statusSMS + "\"";
  // [EXPLICAÇÃO] Solicita timestamp do servidor RTDB em milissegundos; não depende do relógio ESP32.
  j += ",\"ultima_atualizacao\":{\".sv\":\"timestamp\"}"; // horario do Firebase, ms
  // [EXPLICAÇÃO] Publica tempo desde o boot do ESP32 em milissegundos para diagnóstico.
  j += ",\"uptime_ms\":" + String(millis());
  // [EXPLICAÇÃO] Só oferece link para Google Maps quando já houve ao menos um fix.
  if (temUltimaPosicao) {
    // [EXPLICAÇÃO] Abre o link Maps usando as coordenadas decimais.
    j += ",\"maps\":\"https://maps.google.com/?q=";
    // [EXPLICAÇÃO] Concatena latitude e longitude com precisão de sete casas.
    j += String(latitude, 7) + "," + String(longitude, 7) + "\"";
  }
  // [EXPLICAÇÃO] Fecha o objeto JSON.
  j += "}";
  // [EXPLICAÇÃO] Devolve o texto JSON à função de publicação.
  return j;
}

// [EXPLICAÇÃO] FUNÇÃO enviarFirebase(): publica o JSON pelo HTTP(S) nativo do SIM7600, via LTE.
bool enviarFirebase() {
  // [EXPLICAÇÃO] Não tenta envio quando o firmware sabe que não há contexto 4G disponível.
  if (!rede4G) return false;
  // [EXPLICAÇÃO] Monta os dados completos que serão escritos em /gps.
  String json = jsonFirebase();
  // [EXPLICAÇÃO] Informa no Serial USB que vai mostrar o conteúdo do JSON.
  Serial.println("\n[FIREBASE] JSON:");
  // [EXPLICAÇÃO] Mostra o JSON completo para confirmar nomes e tipos dos campos.
  Serial.println(json);

  // HTTP(S) nativo do SIM7600: reproduz o POST ja validado no prototipo.
  // [EXPLICAÇÃO] Encerra sessão HTTP anterior, se existir; erro nesta etapa pode ser inofensivo.
  at("AT+HTTPTERM", 2000); // pode devolver ERROR se nao houver sessao anterior
  // [EXPLICAÇÃO] Inicia nova sessão HTTP. Se falhar, interrompe a publicação.
  if (!atOK("AT+HTTPINIT", 7000)) return false;
  // [EXPLICAÇÃO] Inicia validação encadeada dos parâmetros HTTP.
  bool parametrosOK =
    // [EXPLICAÇÃO] Seleciona contexto PDP = 1 no mecanismo HTTP do SIM7600.
    atOK("AT+HTTPPARA=\"CID\",1", 3000) &&
    // [EXPLICAÇÃO] Define URL HTTPS do Firebase com parâmetro que transforma POST em PUT.
    atOK(String("AT+HTTPPARA=\"URL\",\"") + FIREBASE_URL + "\"", 6000) &&
    // [EXPLICAÇÃO] Informa ao servidor que o corpo será JSON.
    atOK("AT+HTTPPARA=\"CONTENT\",\"application/json\"", 3000);
  // [EXPLICAÇÃO] Se algum parâmetro falhou, limpa a sessão aberta.
  if (!parametrosOK) {
    // [EXPLICAÇÃO] Fecha sessão parcialmente configurada.
    at("AT+HTTPTERM", 3000);
    // [EXPLICAÇÃO] Retorna erro ao loop para que ele não tente um POST incompleto.
    return false;
  }

  // [EXPLICAÇÃO] Descarta bytes pendentes antes da etapa de upload.
  descartarUART();
  // [EXPLICAÇÃO] Começa o comando AT+HTTPDATA para carregar o corpo no buffer HTTP do modem.
  SIM7600.print("AT+HTTPDATA=");
  // [EXPLICAÇÃO] Informa o tamanho exato, em bytes, do JSON; importante para o protocolo.
  SIM7600.print(json.length());
  // [EXPLICAÇÃO] Define 15000 ms como prazo de entrada do corpo JSON.
  SIM7600.print(",15000\r");
  // [EXPLICAÇÃO] Aguarda DOWNLOAD, indicação de que o modem está recebendo o corpo.
  String prompt = lerAte("DOWNLOAD", "ERROR", 10000);
  // [EXPLICAÇÃO] Se não apareceu DOWNLOAD, a transmissão do corpo não deve começar.
  if (prompt.indexOf("DOWNLOAD") < 0) {
    // [EXPLICAÇÃO] Limpa a sessão HTTP antes de retornar a falha.
    at("AT+HTTPTERM", 2000);
    // [EXPLICAÇÃO] Cancela publicação sem canal de dados preparado.
    return false;
  }
  // [EXPLICAÇÃO] Transmite exatamente a String JSON para o buffer HTTP.
  SIM7600.print(json);
  // [EXPLICAÇÃO] Aguarda OK do modem, indicando que recebeu o corpo.
  String pronto = lerAte("\r\nOK\r\n", "ERROR", 15000);
  // [EXPLICAÇÃO] Detecta falha no recebimento do JSON pelo modem.
  if (pronto.indexOf("\r\nOK\r\n") < 0) {
    // [EXPLICAÇÃO] Finaliza a sessão para limpar o estado incompleto.
    at("AT+HTTPTERM", 2000);
    // [EXPLICAÇÃO] Retorna erro ao loop.
    return false;
  }

  // [EXPLICAÇÃO] Garante que bytes antigos não contaminem a leitura do resultado HTTP.
  descartarUART();
  // [EXPLICAÇÃO] Mostra o comando que dispara o POST pelo modem.
  Serial.println("\n>> AT+HTTPACTION=1");
  // [EXPLICAÇÃO] Executa AT+HTTPACTION=1, o POST HTTP(S).
  SIM7600.println("AT+HTTPACTION=1");
  // [EXPLICAÇÃO] Espera indicação assíncrona +HTTPACTION ou erro, por até 60 segundos.
  String resultado = lerAte("+HTTPACTION:", "ERROR", 60000);
  // [EXPLICAÇÃO] Busca onde começa a linha com status da requisição.
  int p = resultado.indexOf("+HTTPACTION:");
  // [EXPLICAÇÃO] Inicia status HTTP inválido para detectar ausência de resposta válida.
  int codigo = -1;
  // [EXPLICAÇÃO] Só interpreta o código se a resposta contiver +HTTPACTION.
  if (p >= 0) {
    // [EXPLICAÇÃO] Encontra separador após o método HTTP usado.
    int a = resultado.indexOf(',', p);
    // [EXPLICAÇÃO] Encontra separador depois do código de status HTTP.
    int b = resultado.indexOf(',', a + 1);
    // [EXPLICAÇÃO] Converte o trecho intermediário para o código HTTP (por exemplo 200).
    if (a >= 0 && b > a) codigo = resultado.substring(a + 1, b).toInt();
  }
  // [EXPLICAÇÃO] Qualquer resultado fora de 200–299 é tratado como falha.
  if (codigo < 200 || codigo >= 300) {
    // [EXPLICAÇÃO] Em falha, busca corpo de resposta para diagnóstico de Firebase/TLS/regras.
    at("AT+HTTPREAD", 4000); // diagnostico do erro no Serial USB
  }
  // [EXPLICAÇÃO] Encerra a sessão HTTP após completar ou falhar.
  at("AT+HTTPTERM", 2500);
  // [EXPLICAÇÃO] Guarda se o status retornou sucesso 2xx.
  ultimoFirebaseOK = (codigo >= 200 && codigo < 300);
  // [EXPLICAÇÃO] Monta o texto de diagnóstico com o código retornado.
  loga("[FIREBASE] HTTP " + String(codigo) +
       // [EXPLICAÇÃO] Completa o resumo com ATUALIZADO ou FALHA.
       (ultimoFirebaseOK ? " | ATUALIZADO" : " | FALHA"));
  // [EXPLICAÇÃO] Devolve o resultado da última publicação.
  return ultimoFirebaseOK;
}

// [EXPLICAÇÃO] FUNÇÃO status(): imprime estado consolidado para USB e Bluetooth.
void status() {
  // [EXPLICAÇÃO] Cabeçalho da consulta STATUS.
  loga("\n=== TACHYON ATLAS | STATUS ===");
  // [EXPLICAÇÃO] Indica se o modem respondeu à UART.
  loga(String("Modem: ") + (modemOK ? "OK" : "SEM RESPOSTA"));
  // [EXPLICAÇÃO] Indica se existe sessão de dados 4G detectada.
  loga(String("Rede 4G: ") + (rede4G ? "ONLINE" : "OFFLINE"));
  // [EXPLICAÇÃO] Mostra se existe fix GNSS na leitura mais recente.
  loga(String("GNSS: ") + (fixGNSS ? "FIX" : "SEM FIX"));
  // [EXPLICAÇÃO] Mostra quantidade de satélites e indicador celular CSQ.
  loga("Sat: " + String(satTotal) + " | CSQ: " + String(csq));
  // [EXPLICAÇÃO] Só imprime coordenadas se já foi calculada posição válida.
  if (temUltimaPosicao)
    // [EXPLICAÇÃO] Mostra a última latitude e longitude em graus decimais.
    loga("Lat/Lon: " + String(latitude, 6) + " / " + String(longitude, 6));
  // [EXPLICAÇÃO] Mostra a entrada optoacoplada atualmente ligada ao GPIO34.
  loga(String("PC817 (GPIO34): ") + (optoLigado ? "LIGADO" : "DESLIGADO"));
  // [EXPLICAÇÃO] Mostra o resultado/etapa de SMS atual.
  loga("SMS: " + statusSMS);
  // [EXPLICAÇÃO] Mostra resultado da última requisição Firebase.
  loga(String("Firebase: ") + (ultimoFirebaseOK ? "OK" : "AINDA SEM SUCESSO"));
}

// [EXPLICAÇÃO] FUNÇÃO executarComando(): interpreta textos enviados via USB ou Bluetooth.
void executarComando(String s) {
  // [EXPLICAÇÃO] Limpa espaços e transforma tudo em maiúsculas, tornando comandos insensíveis à caixa.
  s.trim(); s.toUpperCase();
  // [EXPLICAÇÃO] Não faz nada para linhas vazias.
  if (!s.length()) return;
  // [EXPLICAÇÃO] STATUS mostra um relatório rápido do módulo.
  if (s == "STATUS") status();
  // [EXPLICAÇÃO] GPS força uma consulta GNSS fora do ciclo periódico.
  else if (s == "GPS") atualizarGNSS();
  // [EXPLICAÇÃO] SMS inicia um SMS de teste manual, independente do PC817.
  else if (s == "SMS") {
    // [EXPLICAÇÃO] Guarda ENVIADO/FALHOU conforme resultado do SMS de teste.
    statusSMS = enviarSMS("Tachyon Atlas: SMS manual de teste.") ? "ENVIADO" : "FALHOU";
  }
  // [EXPLICAÇÃO] 4G tenta reabrir a conexão de dados móveis.
  else if (s == "4G") conectar4G();
  // [EXPLICAÇÃO] FIREBASE envia um JSON ao banco imediatamente.
  else if (s == "FIREBASE") enviarFirebase();
  // [EXPLICAÇÃO] Comandos que começam por AT são encaminhados ao modem para diagnóstico.
  else if (s.startsWith("AT")) at(s, 6000);
  // [EXPLICAÇÃO] Texto não reconhecido: apresenta os comandos disponíveis.
  else loga("Comandos: STATUS | GPS | SMS | 4G | FIREBASE | AT...");
}

// [EXPLICAÇÃO] Buffers separados para remontar linhas digitadas no USB e no Bluetooth.
String bufferUSB, bufferBT;
// [EXPLICAÇÃO] FUNÇÃO receberLinha(): transforma bytes digitados em comandos completos.
void receberLinha(Stream& entrada, String& buffer) {
  // [EXPLICAÇÃO] Processa enquanto o canal escolhido tem bytes novos.
  while (entrada.available()) {
    // [EXPLICAÇÃO] Recebe um caractere por vez do terminal.
    char c = entrada.read();
    // [EXPLICAÇÃO] Detecta Enter enviado como retorno de carro ou mudança de linha.
    if (c == '\r' || c == '\n') {
      // [EXPLICAÇÃO] Quando uma linha está completa, executa e limpa o buffer.
      if (buffer.length()) { executarComando(buffer); buffer = ""; }
    // [EXPLICAÇÃO] Caso contrário acumula caracteres, limitando a 110 para evitar crescimento excessivo.
    } else if (buffer.length() < 110) buffer += c;
  }
}

// [EXPLICAÇÃO] FUNÇÃO setup(): executa uma vez ao ligar/reiniciar o ESP32.
void setup() {
  // [EXPLICAÇÃO] Inicia a comunicação USB em 115200 baud. Configure o Monitor Serial igual.
  Serial.begin(115200);
// [EXPLICAÇÃO] Diretiva de compilação condiciona a presença desta parte do firmware.
#if USAR_BLUETOOTH
  // [EXPLICAÇÃO] AJUSTE DE NOME: o aparelho aparece como TachyonAtlas no Bluetooth Classic.
  SerialBT.begin("TachyonAtlas");
#endif
  // GPIO34 NAO possui pull-up interno. Resistor externo 10k obrigatorio.
  // [EXPLICAÇÃO] Configura GPIO34 como entrada. Ele não possui resistor de pull-up interno.
  pinMode(PIN_OPTO, INPUT);

  // ===== OPCIONAL 2o PC817 | PASSO 5A: setup =====
  // pinMode(PIN_OPTO_2, INPUT);                    // GPIO35 nao tem pull-up interno.
  // leituraBrutaAnterior2 = opto2Ligado = (digitalRead(PIN_OPTO_2) == LOW);
  // mudouBrutoEm2 = millis();                     // Inicializa debounce do sensor 2.

  // [EXPLICAÇÃO] Lê o estado do sensor imediatamente ao iniciar, antes do laço de operação.
  leituraBrutaAnterior = optoLigado = (digitalRead(PIN_OPTO) == LOW);
  // [EXPLICAÇÃO] Marca o instante inicial do debounce.
  mudouBrutoEm = millis();
  // [EXPLICAÇÃO] Inicia o relógio de sensor ligado, mesmo durante a inicialização.
  optoLigadoDesde = millis();
  // Evita SMS indevido so porque o sensor ja estava ON ao ligar o modulo.
  // [EXPLICAÇÃO] Evita mandar SMS somente porque o sensor já estava ligado ao inicializar.
  smsEmitidoNesteEvento = optoLigado;

  // [EXPLICAÇÃO] Configura UART2 do modem para 115200, 8 bits, sem paridade, 1 stop, RX16/TX17.
  SIM7600.begin(115200, SERIAL_8N1, PIN_RX_SIM, PIN_TX_SIM);
  // [EXPLICAÇÃO] Mostra cabeçalho de firmware carregado.
  loga("\n===== TACHYON ATLAS PCB =====");
  // [EXPLICAÇÃO] Informa quais canais de operação estão habilitados.
  loga("USB 115200 | Bluetooth TachyonAtlas | Sem Wi-Fi");
  // [EXPLICAÇÃO] Informa GNSS/4G/SMS via SIM7600 e a entrada do PC817.
  loga("GNSS + 4G + SMS via SIM7600 | PC817 GPIO34");
  // [EXPLICAÇÃO] Mostra estado inicial do PC817.
  loga("Sensor inicial: " + String(optoLigado ? "LIGADO" : "DESLIGADO"));

  // [EXPLICAÇÃO] Dá cinco segundos para a breakout terminar a inicialização antes de AT.
  delay(5000); // a breakout precisa estar ligada/inicializada
  // [EXPLICAÇÃO] Só executa configuração AT se a sincronização inicial respondeu.
  if (sincronizarModem()) {
    // [EXPLICAÇÃO] Seleciona SMS de texto, necessário para AT+CMGS neste firmware.
    atOK("AT+CMGF=1");
    // [EXPLICAÇÃO] Consulta se o GNSS já está ligado.
    String gps = at("AT+CGPS?", 3000);
    // [EXPLICAÇÃO] Se estiver desligado, solicita que o SIM7600 ative o GNSS.
    if (gps.indexOf("+CGPS: 1") < 0) at("AT+CGPS=1", 5000);
    // [EXPLICAÇÃO] Prepara internet celular pelo chip.
    conectar4G();
  }
  // Primeiro envio logo que puder. Interv. posterior de 10s.
  // [EXPLICAÇÃO] Faz o primeiro ciclo elegível imediatamente, sem aguardar 10 s inteiros.
  ultimoEnvioEm = millis() - INTERVALO_FIREBASE_MS;
  // [EXPLICAÇÃO] Mostra o estado inicial no Monitor Serial e Bluetooth.
  status();
}

// [EXPLICAÇÃO] FUNÇÃO loop(): repete continuamente leituras, alertas e tentativas de publicação.
void loop() {
  // [EXPLICAÇÃO] Atualiza o estado estável do PC817 antes de decidir alertas.
  atualizarOpto();

  // ===== OPCIONAL 2o PC817 | PASSO 5B: loop =====
  // atualizarOpto2();                            // Atualiza sensor 2 em todos os ciclos.
  // Se quiser SMS separado para sensor 2, crie um contador/flag propria para
  // cada evento, evitando usar smsEmitidoNesteEvento do primeiro sensor.


  // [EXPLICAÇÃO] Só entra no alerta se o sensor estiver ON e ainda não tiver enviado neste evento.
  if (optoLigado && !smsEmitidoNesteEvento &&
      // [EXPLICAÇÃO] Verifica que o sinal permaneceu ativo por pelo menos TEMPO_ALERTA_MS.
      (millis() - optoLigadoDesde >= TEMPO_ALERTA_MS)) {
    // [EXPLICAÇÃO] Marca evento como atendido ANTES de tentar SMS, portanto não há reenvio automático se falhar.
    smsEmitidoNesteEvento = true; // apenas um SMS por ativacao
    // [EXPLICAÇÃO] Texto de alerta de bancada; AJUSTE MENSAGEM aqui conforme o equipamento monitorado.
    String msg = "TACHYON ATLAS: sinal 12V ligado na PCB (lanterna de teste).";
    // [EXPLICAÇÃO] Se existe localização anterior, inclui link no SMS.
    if (temUltimaPosicao)
      // [EXPLICAÇÃO] Monta o início do link do Google Maps.
      msg += " Local: https://maps.google.com/?q=" +
             // [EXPLICAÇÃO] Acrescenta coordenadas para abrir localização no telefone.
             String(latitude, 6) + "," + String(longitude, 6);
    // [EXPLICAÇÃO] Envia SMS uma única vez e publica ENVIADO ou FALHOU.
    statusSMS = enviarSMS(msg) ? "ENVIADO" : "FALHOU";
  }

  // [EXPLICAÇÃO] Se perdeu 4G, tenta reconectar quando atingir o prazo de reconexão.
  if (!rede4G && millis() - ultimaTentativaRedeEm >= INTERVALO_RECONECTAR_MS)
    // [EXPLICAÇÃO] Executa tentativa de rede quando condição anterior for verdadeira.
    conectar4G();

  // [EXPLICAÇÃO] A cada INTERVALO_FIREBASE_MS, inicia novo ciclo de telemetria.
  if (millis() - ultimoEnvioEm >= INTERVALO_FIREBASE_MS) {
    // [EXPLICAÇÃO] Atualiza relógio que controla a periodicidade.
    ultimoEnvioEm = millis();
    // [EXPLICAÇÃO] Somente consulta GNSS e dados quando já conseguiu comunicação AT.
    if (modemOK) {
      // [EXPLICAÇÃO] Consulta sinal da rede celular para atualizar campo CSQ.
      atualizarCSQ();
      // [EXPLICAÇÃO] Consulta GNSS; pode manter última posição válida se não houver fix.
      atualizarGNSS();
      // [EXPLICAÇÃO] Publica JSON apenas se a flag de dados 4G estiver online.
      if (rede4G) enviarFirebase();
    // [EXPLICAÇÃO] Se não havia modem e ele voltou, passa pela rotina de reinicialização de conexão.
    } else if (sincronizarModem()) {
      // [EXPLICAÇÃO] Refaz a conexão 4G após restaurar UART.
      conectar4G();
    }
  }

  // [EXPLICAÇÃO] Processa comandos digitados no computador.
  receberLinha(Serial, bufferUSB);
// [EXPLICAÇÃO] Diretiva de compilação condiciona a presença desta parte do firmware.
#if USAR_BLUETOOTH
  // [EXPLICAÇÃO] Processa comandos digitados no aplicativo Bluetooth.
  receberLinha(SerialBT, bufferBT);
#endif
  // [EXPLICAÇÃO] Pausa curta de 5 ms para não ocupar 100% da CPU.
  delay(5);
}
