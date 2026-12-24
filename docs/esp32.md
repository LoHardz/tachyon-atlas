# Guia do ESP32

Aqui você configura o programa, grava na placa e aprende os comandos de diagnóstico.

## Qual ESP32 usar

Use um DevKit com **ESP32-WROOM**, o modelo clássico. O programa usa Bluetooth Classic, que não existe no ESP32-S2, S3, C3 ou C6. O ESP32-WROVER também não é indicado, porque costuma reservar os GPIO16 e GPIO17 para a memória.

## 1. Preparar a Arduino IDE

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software).
2. Em **Arquivo → Preferências**, no campo de URLs adicionais de placas, cole:

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

3. Em **Ferramentas → Placa → Gerenciador de placas**, procure `esp32` e instale o pacote da **Espressif Systems**.
4. Selecione a placa **ESP32 Dev Module**.

Nenhuma biblioteca extra é necessária. `BluetoothSerial` já vem no pacote do ESP32.

## 2. Baixar e configurar

No GitHub, clique em **Code → Download ZIP** e descompacte. Abra `firmware/TachyonAtlas/TachyonAtlas.ino` e ajuste:

```cpp
const char* APN = "APN_DA_OPERADORA";
const char* TELEFONE = "+55DDDNUMERO";
const char* FIREBASE_URL =
  "https://SEU-PROJETO-default-rtdb.firebaseio.com/gps.json"
  "?x-http-method-override=PUT";
```

- **`TELEFONE`**: número que recebe os SMS, com `+55`, DDD e número, sem espaços ou traços. Enquanto estiver com o texto de exemplo, o programa não envia SMS.
- **`APN`**: endereço de acesso à internet da operadora do chip. O [guia do celular](celular.md) mostra como descobrir.
- **`FIREBASE_URL`**: endereço do seu banco, conforme o [guia do Firebase](firebase.md).

### Outros ajustes

| Constante | Valor | O que controla |
|---|---|---|
| `INTERVALO_FIREBASE_MS` | 10000 | Alvo entre envios (10 s) |
| `TEMPO_ALERTA_MS` | 8000 | Tempo ligado antes do SMS (8 s) |
| `DEBOUNCE_MS` | 100 | Filtro contra oscilação da chave |
| `INTERVALO_RECONECTAR_MS` | 30000 | Espera entre tentativas de conexão 4G |
| `USAR_BLUETOOTH` | 1 | Troque por 0 para desligar o Bluetooth |

O texto do SMS está na função `loop()`, na variável `msg`.

## 3. Gravar

1. Ligue o ESP32 ao computador com um cabo USB que transmita dados.
2. Escolha a porta em **Ferramentas → Porta**.
3. Clique em **Carregar**.
4. Se a IDE ficar parada em `Connecting...`, segure o botão **BOOT** da placa até a gravação começar.

Evite alimentar a placa pelo USB e pelo buck ao mesmo tempo, a menos que o manual do seu DevKit permita.

O firmware foi compilado e coube na partição padrão da placa ESP32 Dev Module, com o pacote Arduino ESP32 4.0.0. Ele ocupa cerca de 83% do espaço de programa.

## 4. Ver se funcionou

Abra o **Monitor Serial** em **115200 baud**, com final de linha **Nova linha**. Ao ligar, aparece algo assim, misturado às respostas do modem:

```text
===== TACHYON ATLAS PCB =====
USB 115200 | Bluetooth TachyonAtlas | Sem Wi-Fi
GNSS + 4G + SMS via SIM7600 | PC817 GPIO34
Sensor inicial: DESLIGADO
[4G] CONECTADO, IP RECEBIDO

=== TACHYON ATLAS | STATUS ===
Modem: OK
Rede 4G: ONLINE
```

Quando um envio dá certo:

```text
[FIREBASE] HTTP 200 | ATUALIZADO
```

## 5. Comandos

Digite no Monitor Serial e pressione Enter. Maiúsculas e minúsculas funcionam igual.

| Comando | O que faz |
|---|---|
| `STATUS` | Mostra um resumo de tudo |
| `GPS` | Consulta a posição agora |
| `SMS` | Envia um SMS de teste, que pode ser cobrado pela operadora |
| `4G` | Tenta conectar à internet de novo |
| `FIREBASE` | Envia os dados agora |
| `AT...` | Repassa um comando ao modem, por exemplo `AT+CSQ` |

### Pelo Bluetooth

1. Pareie o celular com o aparelho **TachyonAtlas**.
2. Abra um aplicativo de terminal Bluetooth serial (SPP) no Android. O iPhone não oferece esse tipo de conexão para aplicativos comuns.
3. Envie os mesmos comandos.

O Bluetooth mostra os resumos. As respostas completas do modem aparecem só no USB.

O pareamento não pede uma senha definida pelo projeto, e quem estiver por perto e conectar pode enviar comandos. Fora da bancada, use `USAR_BLUETOOTH 0`.

Próximo passo: [SIM7600](sim7600.md).
