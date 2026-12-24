# Guia do site

O painel é um único arquivo, [`site/index.html`](../site/index.html). Ele consulta o Firebase a cada 3 segundos e mostra a posição no mapa. O site só lê dados: não envia SMS nem comandos ao aparelho.

## Abrir no computador

1. Abra `site/index.html` em um editor de texto.
2. Troque o endereço em `FIREBASE` pelo do seu banco, mantendo `/gps.json` no final.
3. Se quiser, troque `POSICAO_INICIAL`, que é onde o mapa abre antes da primeira posição. A ordem é **longitude, latitude**.
4. Salve e abra o arquivo no navegador. É preciso ter internet para carregar o mapa.

## O que cada estado significa

| Painel | Significado |
|---|---|
| **Online** | Dados recentes e posição atual |
| **Online • Sem fix GNSS** | Dados recentes, mas sem posição nova |
| **Offline** | Nenhum dado novo nos últimos 45 segundos, ou banco vazio |
| **Falha de consulta** | O navegador não conseguiu ler o Firebase |

Se o aparelho perder os satélites, o mapa mantém o último ponto e mostra **Última conhecida**.

A hora aparece no fuso `America/Sao_Paulo`. O painel compara a hora do Firebase com a do seu computador, então um relógio errado pode fazer o aparelho parecer offline.

## Ajustes

| O que mudar | Procure por | Valor |
|---|---|---|
| Intervalo de consulta | `setInterval(buscar, 3000)` | 3 s |
| Prazo para ficar offline | `OFFLINE_APOS_MS` | 45 s |
| Aproximação do mapa | `zoom: 16` | 16 |
| Cores | `:root` | |
| Fuso horário | `timeZone` | `America/Sao_Paulo` |

## Publicar na internet

Publique só se precisar abrir o mapa em outro lugar. Antes, entenda o risco:

> **Quem abrir a página consegue ver o endereço do banco e a localização do aparelho.** Mesmo com um endereço difícil de adivinhar, a página é pública. Para um teste, mostre uma posição que não revele sua casa e bloqueie o banco ao terminar. Para uso real, acrescente login antes de publicar.

Uma opção sem custo é o GitHub Pages, que no plano gratuito exige um repositório público:

1. Entre no [GitHub](https://github.com/) e [crie um repositório](https://github.com/new) **separado** para o seu painel, por exemplo `meu-painel`. Marque **Public**.
2. Na página do repositório vazio, clique em **uploading an existing file**. Se ele já tiver arquivos, use **Add file → Upload files**.
3. Envie o seu `index.html`, já com o endereço do banco, e clique em **Commit changes**.
4. Abra **Settings → Pages**.
5. Em **Source**, escolha **Deploy from a branch**.
6. Em **Branch**, escolha `main` e a pasta `/ (root)`. Clique em **Save**.
7. Espere até 10 minutos e abra o endereço mostrado nessa página:

   ```text
   https://SEU-USUARIO.github.io/meu-painel/
   ```

Para tirar do ar, abra **Settings → Pages** e cancele a publicação, ou apague o repositório. Em seguida, bloqueie as regras do banco.

Referência: [guia do GitHub Pages](https://docs.github.com/en/pages/quickstart).

O mapa usa [MapLibre GL JS](https://maplibre.org/maplibre-gl-js/docs/) e [OpenFreeMap](https://openfreemap.org/).

Próximo passo: [celular](celular.md).
