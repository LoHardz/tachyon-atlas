# Tachyon Atlas

Rastreador GPS open source com **ESP32** e **SIM7600G-H**. Ele descobre a posição por satélite, envia os dados pela rede 4G, avisa por SMS quando um sinal de 12 V fica ligado e mostra tudo em um mapa no navegador.

Um projeto da Tachyon Systems.

![Arquitetura do Tachyon Atlas](docs/imagens/arquitetura.png)

> **Estado do projeto: protótipo de bancada.** GNSS, SMS, 4G e envio ao Firebase já funcionaram em testes anteriores. A placa atual (PCB V1), com tudo integrado, ainda não passou pela [lista completa de testes](docs/testes-e-limitacoes.md). Não é um alarme veicular certificado nem um equipamento de emergência.

## O que ele faz

- Lê a posição, a altitude, a velocidade e os satélites pelo receptor GNSS que já vem no SIM7600G-H.
- Publica os dados no Firebase pela rede 4G, com alvo de um envio a cada 10 segundos. Não usa Wi-Fi.
- Detecta um sinal de 12 V por meio de um optoacoplador PC817.
- Tenta enviar um SMS quando esse sinal fica ligado por 8 segundos, uma vez por acionamento, com o link do mapa se já houver posição.
- Mostra posição, sinal da operadora, satélites e sensor em um painel web.
- Aceita comandos de diagnóstico pelo cabo USB ou por Bluetooth.

## Por onde começar

Siga os guias nesta ordem:

| Passo | Guia | O que você vai fazer |
|---|---|---|
| 1 | [Conexões](docs/conexoes.md) | Separar as peças e ligar os fios |
| 2 | [Firebase](docs/firebase.md) | Criar o banco de dados que recebe a posição |
| 3 | [ESP32](docs/esp32.md) | Configurar e gravar o programa na placa |
| 4 | [SIM7600 (GSM, 4G e GPS)](docs/sim7600.md) | Preparar o chip e testar sinal, SMS e GPS |
| 5 | [Site com mapa](docs/site.md) | Abrir o painel e, se quiser, publicar na internet |
| 6 | [Celular](docs/celular.md) | Receber os SMS, abrir o mapa e usar o Bluetooth |

Para entender ou resolver algo:

- [Como o projeto funciona por dentro](docs/como-funciona.md)
- [Solução de problemas](docs/solucao-de-problemas.md)
- [Testes e limitações](docs/testes-e-limitacoes.md)
- [Segurança e privacidade](docs/seguranca.md)

## Ligações principais

| De | Para |
|---|---|
| SIM7600 `T` (TXD) | ESP32 GPIO16 |
| SIM7600 `R` (RXD) | ESP32 GPIO17 |
| SIM7600 `G` | GND comum |
| SIM7600 `V` | 5 V estáveis (confira a sua breakout) |
| PC817 pino 4 | ESP32 GPIO34, com resistor de 10 kΩ para 3V3 |
| PC817 pino 3 | GND do ESP32 |

**Nunca ligue 12 V direto em um pino do ESP32.** O circuito completo está no [guia de conexões](docs/conexoes.md).

## Arquivos do repositório

```text
firmware/
  TachyonAtlas/             programa do ESP32
  TachyonAtlas_Comentado/   o mesmo programa, explicado linha a linha
site/
  index.html                painel com mapa
  index_comentado.html      o mesmo painel, explicado linha a linha
docs/                       guias e diagramas
```

As duas versões de cada arquivo executam o mesmo código. Use a comentada para estudar e a outra para trabalhar.

## Antes de usar

O código vem com valores de exemplo. Troque estes três pelos seus:

| Valor | Onde fica |
|---|---|
| `TELEFONE` | firmware |
| `APN` da operadora | firmware |
| Endereço do Firebase | firmware **e** site |

**Não publique sua cópia com o telefone e o endereço do banco preenchidos.** Quem tiver o endereço de um banco aberto consegue ver onde o aparelho está. Veja [Segurança e privacidade](docs/seguranca.md).

## Como contribuir

Relatos de teste, correções e melhorias são bem-vindos. Veja [CONTRIBUTING.md](CONTRIBUTING.md).

## Licença

[MIT](LICENSE). Você pode usar, modificar e distribuir, mantendo o aviso de autoria.
