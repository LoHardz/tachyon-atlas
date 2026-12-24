# Guia de conexões

Este guia mostra como ligar a fonte, o ESP32, o SIM7600G-H e a entrada de 12 V.

![Diagrama de conexões](imagens/conexoes.png)

O desenho é um diagrama de referência, não o arquivo de fabricação da placa. Se você montar uma PCB, confira cada trilha com o multímetro.

## Peças

| Item | Quantidade | Para que serve |
|---|---|---|
| ESP32 DevKit (ESP32-WROOM) | 1 | Executa o programa |
| SIM7600G-H em placa breakout | 1 | 4G, SMS e GPS |
| Antena LTE | 1 | Rede celular |
| Antena GNSS | 1 | Satélites |
| Chip (SIM) com dados e SMS | 1 | Acesso à operadora |
| Optoacoplador PC817 | 1 | Lê o sinal de 12 V sem levar 12 V ao ESP32 |
| Fonte de bancada de 12 V | 1 | Alimentação |
| Conversor buck de 12 V para 5 V | 1 | Alimenta o ESP32 e o SIM7600 |
| Chave liga/desliga | 1 | Simula o equipamento de 12 V |
| LED vermelho comum | 1 | Mostra que o sinal está ligado |
| Resistor de 2,2 kΩ | 1 | Limita a corrente do LED e do PC817 |
| Resistor de 10 kΩ | 1 | Pull-up do GPIO34 |

O buck precisa aguentar os picos de corrente do modem, não só o consumo médio. O valor exato depende da sua breakout, então consulte o manual dela.

## 1. Alimentação

Faça esta parte com tudo desligado.

| De | Para |
|---|---|
| Fonte 12 V (+) | Entrada (+) do buck |
| Fonte 12 V (GND) | Entrada (−) do buck |
| Saída 5 V do buck | Pino `VIN` ou `5V` do ESP32 DevKit |
| Saída 5 V do buck | Pino `V` da breakout SIM7600 |
| GND do buck | GND do ESP32 **e** `G` da breakout |

Dois cuidados evitam queimar peças:

- **ESP32:** os 5 V só podem entrar no `VIN`/`5V` de um DevKit, que tem regulador. Um módulo ESP32-WROOM solto trabalha com 3,3 V.
- **SIM7600:** os 5 V são para a **breakout** usada no projeto, indicada no código como de 5 a 10 V. O módulo SIM7600 sem placa tem outra alimentação. Confira o que está escrito na sua.

## 2. ESP32 e SIM7600

| SIM7600 | ESP32 | Observação |
|---|---|---|
| `T` (TXD) | GPIO16 (RX2) | O modem fala, o ESP32 escuta |
| `R` (RXD) | GPIO17 (TX2) | O ESP32 fala, o modem escuta |
| `G` | GND | O GND precisa ser comum |
| `K` (PWRKEY) | Não ligado | O programa não aciona este pino |
| `S` (SLEEP) | Não ligado | Não é usado |

Os fios são cruzados: o `T` de um lado vai no `RX` do outro.

Confirme também que a sua breakout usa **3,3 V nos pinos `T` e `R`**. O chip SIM7600 trabalha com um nível menor, e quem faz a adaptação é a breakout.

Algumas breakouts ligam o modem sozinhas. Outras exigem um pulso no `K`. Se o modem não responder, veja o manual da sua placa.

### Antenas

Ligue a antena LTE no conector LTE e a antena GNSS no conector GNSS. São conectores diferentes: se forem trocados, o aparelho pode ficar sem posição ou sem sinal.

## 3. Entrada de 12 V com o PC817

**Lado de 12 V**, tudo em série:

```text
+12 V → chave → resistor 2,2 kΩ → LED (+ para −) → PC817 pino 1
PC817 pino 2 → GND da fonte de 12 V
```

**Lado do ESP32:**

```text
3V3 → resistor 10 kΩ → GPIO34
GPIO34 → PC817 pino 4
PC817 pino 3 → GND do ESP32
```

| Pino do PC817 | Nome | Vai para |
|---|---|---|
| 1 | Ânodo | Cátodo (−) do LED indicador |
| 2 | Cátodo | GND de 12 V |
| 3 | Emissor | GND do ESP32 |
| 4 | Coletor | GPIO34 |

O resistor de 10 kΩ é obrigatório. O GPIO34 não tem pull-up interno e, sem o resistor, a leitura fica aleatória.

Como o buck comum compartilha o GND, este circuito protege o pino contra os 12 V, mas não isola totalmente os dois lados.

### O que você deve medir

| Chave | LED | GPIO34 | Leitura do programa |
|---|---|---|---|
| Desligada | Apagado | Perto de 3,3 V | `DESLIGADO` |
| Ligada | Aceso | Perto de 0 V | `LIGADO` |

A lógica é invertida: pino em nível baixo significa que há 12 V na entrada. A corrente calculada no ramo de 12 V é de cerca de 4 mA. É uma estimativa, não uma medição.

## 4. Conferência antes de ligar

- [ ] Não há curto entre 12 V, 5 V, 3V3 e GND.
- [ ] O buck está entregando 5 V, medido antes de ligar as placas.
- [ ] Todos os GNDs estão unidos.
- [ ] `T` está no GPIO16 e `R` no GPIO17.
- [ ] O LED e o PC817 estão na posição certa.
- [ ] O resistor de 10 kΩ está entre 3V3 e GPIO34.
- [ ] As duas antenas estão nos conectores corretos.

## Instalação em carro

O circuito foi pensado para bancada, com 12 V regulados. A rede elétrica de um carro tem surtos, ruído e variações de tensão. Antes de instalar em um veículo, seria preciso projetar fusível e proteção contra inversão de polaridade e surtos, o que esta versão não inclui.

## Segundo sensor de 12 V (opcional)

O programa comentado traz um exemplo desativado para um segundo PC817 no GPIO35. O circuito é igual, com outro PC817, outro resistor de entrada e outro pull-up de 10 kΩ.

Para ativar, procure `OPCIONAL 2o PC817` em [TachyonAtlas_Comentado.ino](../firmware/TachyonAtlas_Comentado/TachyonAtlas_Comentado.ino) e em [index_comentado.html](../site/index_comentado.html). O exemplo só lê e mostra o sensor. Um segundo SMS exigiria programar um temporizador próprio.

Próximo passo: [Firebase](firebase.md).
