# Solução de problemas

Comece enviando `STATUS` no Monitor Serial, em 115200 baud. O primeiro item que não estiver certo costuma indicar onde procurar.

## O modem não responde

Mensagem: `[ERRO] SIM7600 nao respondeu AT`

- Veja se `T` está no GPIO16 e `R` no GPIO17.
- Confirme o GND comum.
- Meça os 5 V na breakout com ela ligada.
- Verifique se a sua breakout precisa de um pulso no `K` (PWRKEY) para ligar.

## O ESP32 reinicia sozinho

A causa mais provável é queda de tensão nos picos do modem. Use um conversor buck com mais folga de corrente e fios mais curtos ou grossos. Se o seu conversor for um regulador linear, veja se ele está quente demais: ao superaquecer, ele pode cortar a saída. Veja [qual conversor usar](conexoes.md#qual-conversor-de-5-v-usar).

## Não conecta ao 4G

| Mensagem | O que conferir |
|---|---|
| `Aguardando registro na operadora...` | Antena LTE, cobertura, chip ativo e PIN desativado |
| `Erro configurando APN` | APN escrita corretamente |
| `SEM IP / SEM DADOS` | Plano de dados e APN. Confira se você trocou o texto `APN_DA_OPERADORA` |

## O 4G caiu e não voltou

O programa só tenta reconectar sozinho enquanto não tiver conseguido uma conexão. Se a internet cair **depois** de conectada, ele não percebe a queda. Envie `4G` ou reinicie o ESP32. É uma [limitação conhecida](testes-e-limitacoes.md).

## O Firebase falha

Mensagem: `[FIREBASE] HTTP ... | FALHA`

| Código | Causa provável |
|---|---|
| 401 ou 403 | As regras do banco não permitem a escrita |
| 404 | Endereço errado |
| -1 | O modem não devolveu um código a tempo |
| 700 ou mais | Erro do próprio modem, como falha de rede ou de conexão segura. Consulte o manual AT |

## Sem posição

- Leve a antena GNSS para céu aberto e espere alguns minutos.
- Confira se ela está no conector GNSS, não no LTE.
- Envie `AT+CGPS?`. Se a resposta for `+CGPS: 0`, envie `AT+CGPS=1`.

O painel pode mostrar 0 satélites mesmo com posição válida. Isso acontece quando o programa usa o comando alternativo `AT+CGPSINFO`, que não informa a quantidade.

## O SMS não chega

- Envie `SMS` para testar sem o sensor.
- Se aparecer `Configure TELEFONE`, falta trocar o número de exemplo.
- Confirme se o plano do chip permite SMS.
- No teste automático, mantenha o sinal ligado por mais de 8 segundos.
- Se o sinal já estava ligado na inicialização, desligue e ligue de novo.

## O sensor lê errado

- **Muda sozinho:** falta o resistor de 10 kΩ entre 3V3 e GPIO34.
- **Sempre desligado:** confira a posição do LED e do PC817. Se o LED não acende, não passa corrente.
- **Sempre ligado:** confira se o GPIO34 está em curto com o GND.

## O site mostra Offline ou falha

- Abra o endereço do banco com `/gps.json` no navegador. Você deve ver os dados.
- `Permission denied` indica que as regras não permitem leitura.
- `null` indica que o ESP32 ainda não gravou nada nesse endereço.
- Confirme se firmware e site usam o mesmo endereço.
- Confira o relógio do computador.
