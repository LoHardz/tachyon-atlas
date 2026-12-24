# Guia do Firebase

O Firebase Realtime Database guarda a última leitura do aparelho. O ESP32 escreve nele e o site lê.

## Criar o banco

1. Entre no [console do Firebase](https://console.firebase.google.com/) com uma conta Google e crie um projeto.
2. No menu do projeto, abra **Realtime Database** e crie um banco.
3. Escolha iniciar no modo **bloqueado**.
4. Copie o endereço que aparece no topo da página do banco.

O endereço costuma ter um destes formatos. Copie o seu exatamente como aparece:

```text
https://SEU-PROJETO-default-rtdb.firebaseio.com
https://SEU-PROJETO-default-rtdb.REGIAO.firebasedatabase.app
```

## Onde colocar o endereço

**No firmware**, mantenha o final `/gps.json` e a linha de baixo:

```cpp
const char* FIREBASE_URL =
  "https://SEU-PROJETO-default-rtdb.firebaseio.com/gps.json"
  "?x-http-method-override=PUT";
```

**No site**:

```js
const FIREBASE = 'https://SEU-PROJETO-default-rtdb.firebaseio.com/gps.json';
```

Os dois precisam apontar para o mesmo banco.

## Regras de acesso

Esta versão do firmware **não faz login** no Firebase. Com o banco bloqueado, ele recusa os envios.

Para um teste curto de bancada, você pode abrir somente o caminho `/gps`, na aba **Regras**:

```json
{
  "rules": {
    ".read": false,
    ".write": false,
    "gps": {
      ".read": true,
      ".write": true
    }
  }
}
```

**Com essas regras, qualquer pessoa que souber o endereço pode ver a localização e alterar os dados.** Use apenas em teste e bloqueie de novo ao terminar, trocando os dois `true` por `false`. Para uso real, é preciso acrescentar autenticação ao projeto. Veja [Segurança e privacidade](seguranca.md).

## Dados enviados

Cada envio substitui o anterior. O banco guarda só a última leitura, sem histórico.

| Campo | Tipo | Significado |
|---|---|---|
| `device_online` | booleano | Sempre `true` quando há envio. Sozinho, não prova que o aparelho está ligado agora |
| `internet_4g` | booleano | Estado da conexão de dados |
| `gps_fix` | booleano | `true` se a posição é atual |
| `status` | texto | `GPS OK` ou `SEM SATELITE` |
| `latitude`, `longitude` | número ou `null` | Última posição conhecida, em graus decimais |
| `altitude` | número | Metros |
| `velocidade_kmh` | número | km/h |
| `satelites` | número | Soma dos três campos abaixo |
| `satelites_gps`, `satelites_glonass`, `satelites_beidou` | número | Satélites por sistema |
| `hdop` | número | Qualidade geométrica da posição. Menor é melhor |
| `sinal_4g_csq` | número | Sinal de 0 a 31. O valor 99 significa sem leitura |
| `opto_ligado`, `lanterna_ligada` | booleano | Entrada de 12 V. Os dois têm sempre o mesmo valor |
| `sensor_12v` | texto | `LIGADO` ou `DESLIGADO` |
| `sms_status` | texto | `AGUARDANDO`, `AGUARDANDO_8S`, `ENVIADO` ou `FALHOU` |
| `ultima_atualizacao` | número | Horário do servidor, em milissegundos |
| `uptime_ms` | número | Tempo desde que o ESP32 ligou |
| `maps` | texto | Link do Google Maps, presente depois da primeira posição |

Exemplo com coordenadas fictícias:

```json
{
  "device_online": true,
  "internet_4g": true,
  "gps_fix": true,
  "status": "GPS OK",
  "latitude": -23.5505000,
  "longitude": -46.6333000,
  "altitude": 760.0,
  "velocidade_kmh": 0.0,
  "satelites": 11,
  "satelites_gps": 5,
  "satelites_glonass": 5,
  "satelites_beidou": 1,
  "hdop": 1.5,
  "sinal_4g_csq": 24,
  "opto_ligado": true,
  "lanterna_ligada": true,
  "sensor_12v": "LIGADO",
  "sms_status": "AGUARDANDO_8S",
  "ultima_atualizacao": 1767225600000,
  "uptime_ms": 123456,
  "maps": "https://maps.google.com/?q=-23.5505000,-46.6333000"
}
```

Próximo passo: [ESP32](esp32.md).
