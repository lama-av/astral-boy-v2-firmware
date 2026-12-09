# HANDOFF — Astral Boy v2

Passagem de contexto. Atualize ao fim de cada sessão de trabalho.

**Última atualização:** 09/12/2026

## Onde paramos

- **Versão:** 0.2.0 (etapa 2), em teste. A 0.1.0 (etapa 1) foi **aprovada** pelo Raphael na placa em 09/12/2026; falta ele criar a tag `v0.1.0`.
- **Git local:** o repositório foi criado em 09/12/2026 só no PC (nada enviado ao GitHub). `main` = etapa 1 aprovada (commit `b129ee5`). A etapa 2 está na branch `etapa-2-renderizador`.

### Etapa 2 (0.2.0): desenhador e rosto padrão parado

- **Desenhador** em `firmware/nebulosa/desenho.h/.cpp`: polígonos preenchidos (regra nonzero), traços com cantos redondos e pontas redondas ou retas, transparência e recorte (inclusive recorte dentro de recorte), tudo com borda lisa por cobertura analítica. C++ puro, sem nada de placa: roda igual no PC.
- **Rosto de teste:** em vez de escrito à mão, o rosto padrão `AB-3F9C-21E7-P` (equilibrado, PETG) foi **gravado do editor** Nebulosa 0.12.1 (commit `ba0fac8`), neutro e parado, do mesmo jeito do teste dourado da Nebulosa. Ferramenta: `ferramentas/rosto-teste/gravar.mjs` (usa o Playwright instalado na pasta da Nebulosa). Ela gera `firmware/main/rosto_teste.h`, o print do editor no tamanho da placa (`firmware/docs/etapa2-editor-240.png`) e uma cartela de teste (traços, transparência, recortes) para o PC.
- **Teste no PC** (`firmware/testes/pc/rodar.ps1`, com o compilador do Visual Studio 2022): desenha o rosto e a cartela com o mesmo código da placa e compara com (1) uma conta exata e lenta (cada pixel dividido em 576 pontinhos) e (2) o que o navegador desenhou. **Resultado em 09/12/2026: PASSOU.** Rosto: 99,57% dos pixels iguais à conta exata (até 4 níveis de 255), 98,22% iguais ao editor. A própria conta exata só bate 98,11% com o editor: o navegador foge da conta nas bordas (o recorte dele encolhe quase meio pixel). Diferenças que sobram, conhecidas: canto agudo de traço e pixel onde borda de forma cruza borda de recorte.
- **Na placa:** `main.cpp` redesenha o rosto a cada quadro e mostra no monitor os quadros por segundo e o tempo de desenho, conversão e envio. Compilado com o ESP-IDF v6.1 sem erros nem avisos e **gravado na dev240 em 09/12/2026** (porta COM8, entrada USB nativa da placa): roda sem erros, **8 quadros por segundo**; por quadro, desenho 83,8 ms, conversão para RGB565 5,7 ms, envio para a tela 30,5 ms. O desenho é o gargalo: para os 30 quadros por segundo da etapa 3, ele precisa ficar umas 5 vezes mais rápido (ideias: redesenhar só o que muda, rascunho na RAM interna em vez da PSRAM, cantos pretos calculados uma vez só, e desenhar enquanto o quadro anterior é enviado).
- **Esperando do Raphael:** comparar a tela com `firmware/docs/etapa2-editor-240.png`: rosto igual, sem serrilhado.
- **Para o Raphael decidir:** o desenhador está em `firmware/nebulosa/`, mas pelo plano o núcleo C++ da Nebulosa mora no repositório dela (`core/`). Proposta: deixar aqui até a etapa 3 e mudar para lá quando o exportador e o animador entrarem.
- **Próximo passo:** etapa 3 (exportador no editor + animador com molas, piscar, olhar e respiração, a 30 quadros por segundo). Os tempos medidos na placa nesta etapa dizem quanto o desenhador precisa acelerar.

### Etapa 1 (0.1.0), aprovada

- Compilada pela primeira vez com o ESP-IDF v6.1 em 09/12/2026, gravada na dev240 (porta COM10, entrada COM da placa, chip CH343): liga sem erros, PSRAM de 8 MB e flash de 16 MB OK, tela ligada, 10 quadros por segundo. Aprovada: borda lisa, cores certas, imagem inteira.
- As mensagens do monitor saem pelas duas entradas da placa (COM e USB); antes saíam só pela USB, e o Raphael liga pela COM (`firmware/sdkconfig.defaults`).

### Ambiente no PC

- EIM (ESP-IDF Installation Manager) GUI v0.20.1 e ESP-IDF v6.1 em `C:\Espressif` (instalados em 02/11/2026). No terminal: `. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1` e depois `idf.py build`. O `C:\Espressif\tools\eim_idf.json` apontava a versão selecionada para um id que não existe; foi corrigido para o v6.1 (cópia do original em `eim_idf.json.bak`).
- Teste do desenhador: Visual Studio 2022 com C++ (já instalado). Ferramenta de gravação do rosto: Node 26 e o Playwright da pasta da Nebulosa.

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
