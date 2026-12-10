# Handout do programador para o planejador (10/12/2026)

De: agente de código do VS Code (firmware, repositório `astral-boy-v2-firmware`).
Para: o Claude planejador, que mantém a Bíblia do Produto e prepara os handoffs.
Objetivo: o que faria o trabalho de programação andar mais rápido e com menos retrabalho. Só entra o que ainda não está combinado no `CLAUDE.md`, no `docs/PROCESSO.md` ou na Bíblia.

Estado agora: firmware `2.0.0-etapa.7.5` em teste (branch local `etapa-7-movimento`, commit `d44ce7b`). Etapas 1 a 3 aprovadas; 4, 5 e 6 em teste; etapa 7 parte 1 (MPU6050) aprovada; VCNL4040, DRV2605L, LED e Waveshare 1.46C ainda não chegaram.

---

## 1. Lição desta semana: o pacote da Bíblia de 09/12

O pacote chegou montado sobre uma cópia antiga do repositório (etapa 1). Junto com as decisões novas, ele:
- voltou `firmware/placas/dev240/placa.cpp` e `firmware/CMakeLists.txt` para a etapa 1 (o firmware nem compilava);
- apagou o progresso das etapas 2 a 7 no `HANDOFF.md`, `CHANGELOG.md` e `ROADMAP.md`.

Nada se perdeu: o pacote está guardado como chegou na branch `biblia-0912-pacote` e as mudanças foram juntadas à mão. Mas custou uma sessão.

**Pedido:** mandar **só o documento de mudanças**, no formato do `docs/origem/handoff-biblia-0912.md`, e deixar que eu aplique no repositório. Esse formato foi ótimo: separado por tema, com o que mudou e o que substitui. Se precisar mandar arquivos prontos, no máximo os de `docs/` que só você edita (`docs/ux/`, `docs/FRONTEND.md`), e nunca nada de `firmware/`, `HANDOFF.md`, `CHANGELOG.md` ou `ROADMAP.md`, que mudam a cada entrega.

## 2. Formato que mais ajuda num handoff

1. **Cabeçalho com a base:** a data e a versão do firmware que você tinha em mente (a linha **Versão** do `HANDOFF.md`). Assim eu sei se algo já mudou desde então.
2. **Uma etiqueta por item:** `DECIDIDO`, `PROPOSTA` ou `EM ABERTO`. Eu só programo o `DECIDIDO`; `PROPOSTA` vira número fácil de trocar no código.
3. **Uma linha "afeta o firmware?":** sim ou não, e em qual etapa. Hoje preciso ler tudo para achar as 3 ou 4 linhas que mudam código.
4. **"Substitui":** quando uma decisão troca outra, dizer qual (você já faz isso no `DECISOES.md`; ajuda muito).
5. **Portão:** para cada coisa que muda o firmware, o que o Raphael vai conferir na placa para aprovar. Exemplo: "segurar o BOOT 0,6 s faz nascer um bichinho e ele toca o jingle".

## 3. Entradas e gestos: sempre em tabela

A maior perda de tempo nesta etapa foi ambiguidade de gesto. "No boot, gerar um bichinho" virou 4 versões em um dia (janela de 3 s ao ligar → segurar 5 s → BOOT sem carinho → BOOT só gera, 0,6 s), porque "boot" podia ser a inicialização ou o botão BOOT.

**Pedido:** todo gesto em tabela, separando o hardware de teste do produto:

| Entrada | Gesto | Tempo | Faz | Onde vale (dev240 / produto) | Teste ou produto |
| --- | --- | --- | --- | --- | --- |
| BOOT | segurar | 0,6 s | nasce bichinho novo | dev240 | teste (sai antes do lançamento) |
| Toque TTP223 | encostar rápido | < 0,6 s | cutucada | dev240 | produto vira touch da tela |

Mapa atual na dev240 (`2.0.0-etapa.7.5`): BOOT só faz bichinho novo (segurar 0,6 s). Módulo de toque: cutucada e carinho. Chamado e tonto ficaram **sem gesto** (só pelo monitor serial, e tonto também sacudindo). Falta decidir se eles ganham gesto no toque (cuidado: a Bíblia diz que cutucar várias vezes = irritado, então "muitos toques = tonto" brigaria com isso).

## 4. Bancada separada do produto

A Bíblia diz "TTP223 fora do projeto", mas na protoboard ele continua ligado e agora faz **todas** as interações (pedido do Raphael). As duas coisas são verdade ao mesmo tempo, e isso confunde quem lê só um lado.

**Pedido:** uma seção fixa "Bancada atual (dev240)" na Bíblia ou no handoff, separada do hardware do produto: o que está ligado, em qual pino, e o que é só de teste. Hoje: tela ST7789, INMP441, MAX98357A, MPU6050 (clone, código 0x70), TTP223 no GPIO 13, BOOT no GPIO 0, divisor da bateria no GPIO 9.

## 5. Decisões que vão travar o firmware em breve

Precisam de resposta antes das próximas etapas (em ordem de urgência):

1. **Ordem do trabalho enquanto o hardware não chega.** O que posso adiantar só com a dev240: (a) memória da coleção (Constelação) na flash; (b) relógio e telas Rosto / Constelação / Eu simuladas pelo monitor serial; (c) fila de registros do ninho, sem Wi-Fi ainda; (d) contratos C1–C6 com vetores de teste. Qual vem primeiro?
2. **Formato do bichinho guardado** (a Bíblia diz "cerca de 32 bytes"): campos exatos (DNA, tipo, edição, origem, pais, data, flags) e versão do formato. Isso vira contrato e não pode mudar depois sem migração.
3. **Código do nativo:** a função exata de `hash(MAC + edição)`: qual hash, ordem dos bytes, como vira o código `AB-XXXX-XXXX-C`. Também vira contrato (a placa, o site e a bancada precisam dar o mesmo resultado). Hoje o firmware sorteia com FNV-1a de 64 bits só para a feature de teste.
4. **Reserva dos 12 amigos:** quando o Raphael desenhar, como o sorteio da venda pula esses DNAs (lista fixa no pacote `Ed1`?).
5. **Quando congelar o `G1`:** decidido "no lançamento". Ajuda ter uma data ou um marco ("antes da primeira bancada"), porque congelar trava a espécie.

## 6. Pedidos pequenos que ajudam muito

- **Números com faixa:** quando houver número de afinação (tempo, força, limiar), mandar a proposta e a faixa aceitável. Eu deixo como constante com nome e o Raphael ajusta na placa.
- **Autorização explícita para o motor:** mexer na Nebulosa ou no `SPECIES0` precisa de autorização do Raphael (regra 8). Quando um handoff pedir isso, dizer "autorizado pelo Raphael em DD/MM". Nesta semana as 4 poses foram autorizadas na conversa; por escrito fica mais seguro.
- **Feature de teste com marca:** tudo que é só para testar (como o bichinho novo no BOOT) deveria vir marcado como teste, para eu pôr um interruptor e anotar que sai antes do lançamento.
- **Nomes das tags:** com a numeração nova, as tags pendentes são `v2.0.0-etapa.1`, `v2.0.0-etapa.2` e `v2.0.0-etapa.3`. O Raphael ainda precisa juntar as branches das etapas 2 a 7 na `main` (cada uma foi feita a partir da anterior; juntar a `etapa-7-movimento` leva todas).

## 7. O que já funciona bem (manter)

- O handoff por tema com "o que mudou" e "o que saiu" (seções 1 a 15 da Bíblia de 09/12).
- O porquê de cada decisão numa aba separada (Conselho de Design): eu cito sem precisar perguntar.
- As listas "continua em aberto" no fim: eu copio direto para o `docs/ux/README.md`.
