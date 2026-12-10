# Regras para agentes de código (Claude, Copilot, qualquer IA)

Leia `HANDOFF.md` antes de mexer em qualquer coisa.

## Quem é o dono

Raphael Magalhães (LAMA), artista 2D e 3D, pouca experiência com código. Explique em português, simples e passo a passo. Ele aprova cada etapa antes da próxima.

## Regras que não podem ser quebradas

1. **Nunca dar push, publicar ou criar release sem aprovação do Raphael.** Trabalhe numa branch local; ele revisa e publica.
2. **Nenhuma chave secreta no repositório:** chave da edição, chave da família, chave de assinatura do firmware, token da bancada. Elas vivem no eFuse, nos Segredos da Cloudflare e em backup offline.
3. **O toy nunca grava nem envia voz.** O microfone só mede volume e batida, na hora, dentro do chip.
4. **O toy só usa a internet no ninho** (carregando, com Wi-Fi salvo) para atualizar, acertar a hora e enviar só o que está na lista fechada de `docs/DECISOES.md`.
5. **O rosto de um bichinho nunca muda depois que nasce.** Mesmo DNA + mesma edição = mesmo rosto, na placa, no site e em qualquer versão futura. Sorteio `G1` e pacote `Ed1` congelam no lançamento.
6. **Nada de código de placa fora de `firmware/placas/<placa>/`.** O resto do firmware só conhece a interface `placa.h`.
7. **Não apagar, mover ou renomear arquivos de `docs/`** sem o Raphael pedir.
8. **Não mexer no motor (Nebulosa) nem no SPECIES0** sem autorização dele.
9. **O toy não tem botão Liberar** e guarda só a origem e os pais de cada bichinho.

## Versão

- Antes de começar, leia a seção Versões de `docs/PROCESSO.md` e a linha **Versão** do `HANDOFF.md`, e diga ao Raphael em qual versão está trabalhando (ex.: "trabalhando na 2.0.0-etapa.2").
- A versão mora num lugar só: `PROJECT_VER` em `firmware/CMakeLists.txt`. O toy mostra ela no monitor serial ao ligar.
- Entrega nova de uma etapa: `PROJECT_VER` = `2.0.0-etapa.N`. Correção de uma etapa já entregue: acrescente `.1`, `.2`... Depois do lançamento: `2.0.x`, `2.1.0`, `2.2.0`. Escreva a versão no título da entrega no `CHANGELOG.md` e na linha Versão do `HANDOFF.md`, com o estado (em teste ou aprovada).
- A tag no GitHub só é criada pelo Raphael, depois que ele aprova na placa.

## A cada entrega

- Atualizar `HANDOFF.md`, `CHANGELOG.md` e, se mudou uma decisão, `docs/DECISOES.md` e `docs/ROADMAP.md`.
- Dizer o que foi testado de verdade e o que não foi (por exemplo, "não compilado com o ESP-IDF").

## Ferramentas

- ESP-IDF (release/v6.1) pela extensão do VS Code, no Windows.
- Placa de teste: ESP32-S3 N16R8 + ST7789 240 × 240 (`placas/dev240`). Placa final: Waveshare ESP32-S3-Touch-LCD-1.46C (`placas/ws146c`, ainda não existe).
