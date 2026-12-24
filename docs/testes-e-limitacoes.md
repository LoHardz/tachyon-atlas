# Testes e limitações

## O que já foi comprovado

| Parte | Situação |
|---|---|
| Comunicação com o modem, registro na rede e IP | Funcionou em testes anteriores |
| Posição por GNSS | Funcionou em testes anteriores |
| Envio de SMS, recebido no celular | Funcionou em testes anteriores |
| Envio ao Firebase por 4G (HTTP 200) | Funcionou com uma versão anterior do firmware |
| Compilação do firmware atual para ESP32 | Verificada |
| Placa atual (PCB V1) com tudo integrado | **Pendente** |

## Lista de testes da placa

Se você montar o projeto, estes resultados ajudam muito. Anote a versão do pacote ESP32, o modelo da breakout e as tensões medidas, e abra uma *issue*.

### Elétrica e sensor

- [ ] Sem curtos nem polaridade invertida
- [ ] Conversor estável em 5 V e sem superaquecer durante a transmissão
- [ ] Chave desligada: GPIO34 em nível alto
- [ ] Chave ligada: LED aceso e GPIO34 em nível baixo
- [ ] Pulso menor que 100 ms é ignorado

### Rede e posição

- [ ] Modem responde e reconhece o chip
- [ ] Registro na operadora e IP válido
- [ ] Posição, satélites e HDOP coerentes
- [ ] Envio com resposta 2xx e dados corretos no banco
- [ ] Sem antena GNSS, a última posição é mantida
- [ ] Comportamento quando o 4G cai
- [ ] Comportamento quando o Firebase recusa a escrita

### SMS

- [ ] Uma mensagem após 8 segundos de sinal
- [ ] Nenhuma repetição com o sinal ligado por mais de 30 segundos
- [ ] Nova mensagem depois de desligar e religar
- [ ] Nenhuma mensagem se o sinal já estava ligado na inicialização

### Site e uso prolongado

- [ ] Painel correto no computador e no celular
- [ ] Muda para offline depois de desligar o aparelho
- [ ] Vários ciclos seguidos de SMS e envio sem travar ou reiniciar

## Limitações conhecidas

- **Reconexão 4G:** depois de conectar uma vez, o firmware não detecta a queda da internet. É preciso enviar `4G` ou reiniciar. O mesmo vale para um modem que pare de responder.
- **SMS sem nova tentativa:** se o envio falhar, só há outra tentativa em um novo acionamento.
- **Uma tarefa por vez:** as esperas do modem atrasam a leitura do sensor e o alerta.
- **Sem login no Firebase:** o firmware depende de um banco aberto para escrita.
- **Conexão segura não verificada:** o firmware não configura a checagem do certificado do servidor.
- **Sem histórico:** só a última posição é guardada.
- **Um aparelho por banco:** dois aparelhos no mesmo caminho apagariam os dados um do outro.
- **SMS sempre ativo:** não existe modo armado e desarmado.

## Ideias para o futuro

- Reconexão automática e nova tentativa de SMS
- Autenticação no Firebase, com um caminho por aparelho
- Histórico de posições
- Mais sensores: ignição, porta e bateria
- Economia de energia
- Proteção elétrica para uso em veículos

Aviso por e-mail e acionamento de cargas por MOSFET foram discutidos, mas **não existem** nesta versão.
