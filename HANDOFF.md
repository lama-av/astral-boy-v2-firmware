# HANDOFF — Astral Boy v2

Passagem de contexto. Atualize ao fim de cada sessão de trabalho.

**Última atualização:** 09/12/2026

## Onde paramos

- **Versão:** 0.1.0 (etapa 1), em teste na placa. Vira aprovada quando o Raphael conferir e criar a tag `v0.1.0`.

- **Firmware, etapa 1 entregue, aguardando teste na placa.** Projeto ESP-IDF novo, sem o XiaoZhi, em `firmware/`. Desenha um círculo de 240 px com borda lisa e cantos pretos, um círculo que respira e uma bochecha cortada pela borda. O desenho foi conferido rodando no PC (`firmware/docs/etapa1-previa.png`); o projeto **não** foi compilado com o ESP-IDF ainda.
- **Esperando do Raphael:** gravar a etapa 1 e contar se as bordas ficaram lisas, se as cores saíram certas e quantos quadros por segundo aparecem no monitor.
- **Próximo passo:** etapa 2, o renderizador das formas do rosto (polígonos, traços, transparência, recorte), com um rosto escrito à mão.

## Documentação de front-end

`docs/FRONTEND.md` e `docs/ux/` consolidam a UX de todos os docs de origem, com o que mudou depois. Decisões de UX em aberto: `docs/ux/README.md` (medalhas ligadas a recursos cortados, quando a jornada entra, amigos ou badges nos signos).

## Pendências do Raphael (sem pressa)

- Decidir se cada signo da jornada dá um amigo ou só uma badge; se forem amigos, desenhar os 12 na Nebulosa (antes da etapa 6)
- Contar o que não funciona bem no terceiro olho, para consertar antes de congelar o G1

## Processo

Tarefas, versões, testes e repositórios: `docs/PROCESSO.md`. Web app vai para um repositório separado.

## Hardware na mesa

Protoboard dev240 montada: ESP32-S3 N16R8, tela ST7789 240 × 240, microfone INMP441, MAX98357A, bateria com divisor no GPIO 9, toque TTP223 no GPIO 13. MPU6050 à mão, falta ligar (SDA 14, SCL 21). Waveshare 1.46C, VCNL4040, DRV2605L, motor 1027 e LED SK6812 ainda não chegaram.

## Repositório

https://github.com/lama-av/astral-boy-v2-firmware (criado em 08/12/2026, vazio até o primeiro envio). Pasta local: `E:\CODE\AI PROJECTS\ASTRAL BOY COMPANION`. A v1 fica intocada em `lama-av/astral-boy`.

## Documentos de referência (fora do repo)

| Doc | Link |
| --- | --- |
| Arquitetura do software final (ADR-003 e ADR-004, back-end, sistemas) | https://claude.ai/artifact/1wFmoCQPsHvi4EPMTBcEP3 |
| Bíblia do Produto | https://claude.ai/artifact/5tTppkA7oX84gx5czZ8Cjq |
| UX do toy | https://claude.ai/artifact/ASBAKG9FcDbnTfzJdiJyPV |
| Encontros por ESP-NOW | https://claude.ai/artifact/3rkuKsC78kSoNGHghaxtBS |
| Modo rave | https://claude.ai/artifact/UE9u3xHhem6rjbf75MnQNF |
| Web App: arquitetura e sistema | https://claude.ai/artifact/JuoXzWhZCPr11mx47wFi7C |
| Nebulosa: arquitetura e DNA (ADR-001) | https://claude.ai/artifact/M76XWwdjbPJG9VSeup7UG2 |

Repositórios: firmware v1 em https://github.com/lama-av/astral-boy · Nebulosa em https://github.com/lama-av/Nebulosa-motor-de-rostos-
