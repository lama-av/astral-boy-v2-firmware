# Changelog

Mais recente primeiro.

## 2026-12-09 (documentação; firmware continua 0.1.0)

- A versão do firmware passou a ficar em `PROJECT_VER` (`firmware/CMakeLists.txt`) e aparece no monitor serial ao ligar; regra de versão para agentes em `CLAUDE.md`.

- Jornada do zodíaco documentada (`docs/ux/toy.md`, `docs/DECISOES.md`, `docs/ROADMAP.md`): roda dos 12 signos, fases por passos, estrela final com prazo, amigos fixos da edição (ou badges, em aberto), aura ao completar os 12.
- Gestos de toque (carinho, seguir o dedo, cutucada que escala) em `docs/ux/toy.md` e `docs/FRONTEND.md`.
- `docs/PROCESSO.md`: tarefas, ciclo de etapa, versões, testes e repositórios. Web app em repositório separado.
- Etapa 6 ganhou dois passos antes de congelar o G1: consertar o terceiro olho e reservar os DNAs dos amigos.

## 0.1.0 — 2026-12-08 (etapa 1, em teste)

- Front-end: `docs/FRONTEND.md` (tela do toy, web app, página de Wi-Fi, página de atualização USB) e UX consolidada em `docs/ux/` (`toy.md`, `web-app.md`, `README.md` com fontes, mudanças e decisões em aberto).

- Firmware novo em ESP-IDF, sem o XiaoZhi (ADR-004, opção B).
- Etapa 1: placa `dev240` (ST7789 240 × 240, SPI 40 MHz), interface `placa.h`, quadro de teste com recorte redondo e bordas lisas por cobertura de subpixel, contador de quadros por segundo no monitor serial.
- Pinos da dev240 documentados, com o MPU6050 em SDA 14 e SCL 21.
- Documentação inicial: `README.md`, `CLAUDE.md`, `HANDOFF.md`, `docs/ARQUITETURA.md`, `docs/DECISOES.md`, `docs/ROADMAP.md`.
