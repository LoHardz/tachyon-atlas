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

O arquivo funciona em qualquer hospedagem de páginas estáticas. Pense antes de publicar: o endereço do banco fica visível no código da página. Com o banco aberto, todo visitante pode descobrir a localização do aparelho. Leia [Segurança e privacidade](seguranca.md).

O mapa usa [MapLibre GL JS](https://maplibre.org/maplibre-gl-js/docs/) e [OpenFreeMap](https://openfreemap.org/).
