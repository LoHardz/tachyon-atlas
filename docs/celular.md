# Guia do celular

O celular entra no projeto de quatro formas: para preparar o chip do rastreador, receber os alertas por SMS, abrir o mapa e, no Android, usar o Bluetooth. Não há aplicativo próprio para instalar.

São **dois números diferentes**:

- **Chip do rastreador:** fica no SIM7600. Precisa de internet e SMS.
- **Seu celular:** recebe os alertas. É o número que vai no firmware.

## 1. Preparar o chip do rastreador

Coloque o chip por alguns minutos em um celular.

1. **Teste a internet.** Desligue o Wi-Fi e abra uma página.
2. **Teste o SMS.** Envie uma mensagem para o seu número.
3. **Desative o PIN.** Procure por "PIN do SIM" nas configurações do celular e desligue o bloqueio. Será preciso digitar o PIN atual, que costuma vir no cartão do chip. Não tente adivinhar: após algumas tentativas erradas, o chip é bloqueado.
4. **Encontre a APN.** No Android, procure por "APN" ou "Pontos de acesso" nas configurações. Anote o campo **APN**, não o campo **Nome**. Se não aparecer, consulte a operadora.

Coloque a APN no firmware:

```cpp
const char* APN = "APN_DA_OPERADORA";
```

Depois, com tudo desligado, coloque o chip no SIM7600.

## 2. Escolher quem recebe os alertas

No firmware, troque o número de exemplo:

```cpp
const char* TELEFONE = "+55DDDNUMERO";
```

Use `+55`, DDD e número, tudo junto, sem espaços, parênteses ou traços. O programa aceita um único destinatário.

[Grave o firmware](esp32.md) e envie `SMS` no Monitor Serial. A mensagem "Tachyon Atlas: SMS manual de teste." deve chegar. Se não chegar, veja também a pasta de spam do aplicativo de mensagens.

**Não publique o arquivo com o seu número.**

## 3. Abrir o mapa

O painel se adapta à tela do celular. Para abrir nele, o site precisa estar publicado, como explica o [guia do site](site.md). Leia antes o aviso sobre privacidade.

Com a página aberta, você pode criar um atalho pelo menu do navegador, em **Adicionar à tela inicial**.

O SMS de alerta também traz um link do Google Maps quando o aparelho já encontrou uma posição. Ele funciona sem o painel.

## 4. Usar o Bluetooth no Android

Serve para testar de perto, sem cabo:

1. Pareie com **TachyonAtlas** nas configurações de Bluetooth.
2. Instale um aplicativo de terminal Bluetooth serial (SPP).
3. Conecte e envie `STATUS`.

A lista de comandos está no [guia do ESP32](esp32.md#5-comandos). O iPhone não oferece esse tipo de conexão para aplicativos comuns.
