# Segurança e privacidade

Uma localização pode revelar onde alguém mora, trabalha e quando está fora de casa.

## Não publique

- O endereço do seu banco Firebase
- O número de telefone que recebe os alertas
- Coordenadas reais em exemplos, imagens ou relatos de erro
- Senhas, chaves ou arquivos de credenciais

As mensagens do Monitor Serial contêm coordenadas. Apague-as antes de colar em uma *issue*.

Se algo privado já foi enviado ao GitHub, apagar em uma nova versão não basta, porque o histórico continua acessível. No caso do Firebase, bloqueie as regras do banco imediatamente.

## Banco de dados

Um banco com leitura e escrita abertas permite que outras pessoas vejam a posição ou enviem posições falsas. Use essa configuração só em testes curtos.

Um uso real precisa, no mínimo, de:

- login do aparelho e dos usuários;
- regras que limitem quem lê e quem escreve;
- um caminho separado por aparelho.

Consulte a documentação sobre [regras](https://firebase.google.com/docs/database/security) e [autenticação REST](https://firebase.google.com/docs/database/rest/auth). O firmware atual ainda não implementa isso.

## Uso responsável

Rastreie apenas veículos e objetos seus, ou com autorização. Rastrear uma pessoa sem consentimento pode ser crime.

O projeto é um protótipo. Não dependa dele como única proteção de um veículo nem em situações de emergência.
