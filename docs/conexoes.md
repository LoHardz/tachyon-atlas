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
| Conversor de 12 V para 5 V | 1 | Alimenta o ESP32 e o SIM7600. Veja [qual escolher](#qual-conversor-de-5-v-usar) |
| Chave liga/desliga | 1 | Simula o equipamento de 12 V |
| LED vermelho comum | 1 | Mostra que o sinal está ligado |
| Resistor de 2,2 kΩ | 1 | Limita a corrente do LED e do PC817 |
| Resistor de 10 kΩ | 1 | Pull-up do GPIO34 |

### Qual conversor de 5 V usar

O recomendado é um **conversor buck** (chaveado), como nos diagramas.

O protótipo original usou um regulador linear comum, cujo modelo ainda será informado aqui. Ele pode funcionar em testes, mas transforma em calor toda a diferença entre 12 V e 5 V. Com 0,5 A, são 3,5 W de calor. Com 1 A, são 7 W. Sem dissipador adequado, ele esquenta muito e pode desligar.

A corrente também importa. O fabricante do SIM7600G-H pede que a alimentação do módulo suporte **picos acima de 2 A**. Quanto disso chega à entrada de 5 V depende da breakout, então consulte o manual dela e deixe folga. Se a tensão cair durante a transmissão, o modem ou o ESP32 pode reiniciar.

Referência: [SIM7600G-H Hardware Design, SIMCom](https://files.waveshare.com/upload/e/e6/SIM7600G_SIM7600G-H_Hardware_Design_V1.00.pdf).

Nas tabelas abaixo, "conversor" vale para os dois tipos.

## 1. Alimentação

Faça esta parte com tudo desligado.

| De | Para |
|---|---|
| Fonte 12 V (+) | Entrada (+) do conversor |
| Fonte 12 V (GND) | GND do conversor |
| Saída 5 V do conversor | Pino `VIN` ou `5V` do ESP32 DevKit |
| Saída 5 V do conversor | Pino `V` da breakout SIM7600 |
| GND do conversor | GND do ESP32 **e** `G` da breakout |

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

Confirme também que a sua breakout usa **3,3 V nos pinos `T` e `R`**. O chip SIM7600 trabalha com 1,8 V, e quem faz a adaptação é a breakout.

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

Como o conversor compartilha o GND, este circuito protege o pino contra os 12 V, mas não isola totalmente os dois lados.

### O que você deve medir

| Chave | LED | GPIO34 | Leitura do programa |
|---|---|---|---|
| Desligada | Apagado | Perto de 3,3 V | `DESLIGADO` |
| Ligada | Aceso | Perto de 0 V | `LIGADO` |

A lógica é invertida: pino em nível baixo significa que há 12 V na entrada. A corrente calculada no ramo de 12 V é de cerca de 4 mA. É uma estimativa, não uma medição.

## 4. Conferência antes de ligar

- [ ] Não há curto entre 12 V, 5 V, 3V3 e GND.
- [ ] O conversor está entregando 5 V, medido antes de ligar as placas.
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
