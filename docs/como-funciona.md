# Como o projeto funciona

## Caminho dos dados

1. O SIM7600 calcula a posição a partir dos satélites.
2. O ESP32 pede essa posição por comandos AT e lê a entrada de 12 V.
3. O ESP32 monta um texto JSON e o entrega ao modem.
4. O modem envia o JSON ao Firebase por HTTPS, pela rede 4G.
5. O site busca o JSON e atualiza o mapa.

O SMS segue outro caminho: vai do modem para o celular, sem passar pelo Firebase nem pelo site.

![Percurso de um evento de 12 V](imagens/evento-12v.png)

## Firmware

![Fluxograma do firmware](imagens/fluxo-firmware.png)

**Ao ligar (`setup`)**, o programa inicia USB, Bluetooth e GPIO34, espera 5 segundos, procura o modem, prepara o SMS, liga o GNSS e conecta ao 4G.

**Em repetição (`loop`)**, ele lê o sensor, decide se deve enviar SMS, tenta reconectar se não houver 4G, publica os dados e atende aos comandos.

| Função | Papel |
|---|---|
| `loga` | Escreve mensagens no USB e no Bluetooth |
| `telefoneValido` | Confere o formato do número |
| `descartarUART`, `lerAte` | Limpam e leem a comunicação com o modem |
| `at`, `atOK` | Enviam um comando AT e esperam a resposta |
| `atualizarOpto` | Lê o PC817 com filtro de 100 ms |
| `separarCSV`, `gpsDecimal` | Interpretam a resposta do GNSS |
| `atualizarGNSS` | Atualiza a posição e guarda a última válida |
| `atualizarCSQ` | Lê o sinal da operadora |
| `sincronizarModem` | Procura o modem, com até 8 tentativas |
| `conectar4G` | Configura a APN e confirma se recebeu IP |
| `enviarSMS` | Envia uma mensagem |
| `jsonFirebase`, `enviarFirebase` | Montam e publicam os dados |
| `status`, `executarComando`, `receberLinha` | Comandos por USB e Bluetooth |

### Por que os 10 segundos são aproximados

O programa faz uma coisa por vez. Enquanto espera o modem, ele não lê o sensor. Um envio pode aguardar até 60 segundos pela resposta HTTP, e um SMS, até 35 segundos. Por isso o intervalo entre envios e o momento do SMS podem atrasar.

## Firebase

![Campos do Firebase](imagens/campos-firebase.png)

O modem faz um `POST` com `x-http-method-override=PUT`. O Firebase trata isso como uma substituição, e o caminho `/gps` guarda sempre só a última leitura. A descrição de cada campo está no [guia do Firebase](firebase.md).

## Site

![Fluxograma do site](imagens/fluxo-site.png)

O site decide se o aparelho está online pela **idade do último dado**, e não pelo campo `device_online`, que continuaria `true` mesmo com o aparelho desligado.

## Referências

- [Manual de comandos AT, SIMCom](https://files.waveshare.com/wiki/CM5-DUAL-ETH-BASE/SIM7500_SIM7600_Series_AT_Command_Manual_V2.00.pdf)
- [SIM7600G-H, SIMCom](https://www.simcom.com/product/SIM7600G-H_R2.html)
- [ESP32-WROOM-32, Espressif](https://documentation.espressif.com/esp32-wroom-32_datasheet_en.html)
- [UART no Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/serial.html)
- [PC817, Sharp](https://global.sharp/products/device/lineup/data/pdf/datasheet/PC817XxNSZ1B_e.pdf)
- [API REST do Realtime Database](https://firebase.google.com/docs/reference/rest/database)
- [MapLibre GL JS](https://maplibre.org/maplibre-gl-js/docs/)
- [OpenFreeMap](https://openfreemap.org/quick_start/)
