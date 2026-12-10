# Astral Boy v2 — firmware

Firmware novo em ESP-IDF, sem o XiaoZhi (ADR-004). Começa na placa de teste **dev240** (ESP32-S3 N16R8 + tela ST7789 de 240 × 240 na protoboard) e depois ganha a pasta `placas/ws146c` para a Waveshare 1.46C.

## Feature de teste (2.0.0-etapa.7.2): bichinho novo ao ligar

Ao ligar (ou depois do botão RESET), espere a tela acender: por 3 s o rosto fica curioso. Aperte o **BOOT** nesse tempo e nasce um bichinho novo, sorteado (ele olha para você e toca a musiquinha). Sem apertar, volta o último bichinho, que fica guardado na memória do chip. Não segure o BOOT enquanto aperta o RESET: assim a placa entra no modo de gravação.

No monitor: `nascer novo` sorteia, `nascer padrao` volta ao `AB-3F9C-21E7-P`; toda troca fica guardada. Para tirar a função: `TESTE_NASCER_NO_BOOT = false` em `main/main.cpp` (no lançamento, o bichinho de cada toy é o nativo, do MAC + edição).

## Etapa 3 (versão 0.3.0): o seu bichinho

O que deve aparecer: o bichinho AB-3F9C-21E7-P vivo, a 30 quadros por segundo: respira (sobe e desce devagar), pisca de vez em quando (às vezes duas vezes seguidas), o olhar passeia e as pupilas tremem de leve. Cada pose tem um print do editor em `docs/etapa3/<pose>.png` para comparar.

No monitor: `Astral Boy v2 - versao 0.3.0` ao ligar, a lista de poses e, a cada segundo, `NN quadros por segundo | por quadro: animar X ms, desenhar Y ms (cantos C, conversao V), esperar a tela Z ms | pose P`. O alto-falante fica mudo nesta etapa.

Para trocar de pose, digite no monitor e aperte Enter: `pose feliz` (ou `assustado`, `sono`, `curioso`, `bravo`, `carinho`, `saudade`, `astral`, `neutro`). `pose` sozinho lista as poses. (Até a etapa 3 o BOOT trocava de pose; desde a etapa 4 ele é o "chamado".)

Para digitar no monitor: no terminal do VS Code com o ESP-IDF, rode `idf.py -p COM8 monitor`, digite o comando e aperte Enter (as letras podem não aparecer enquanto digita). Ctrl + ] sai do monitor. O rosto vai até a pose pelas molas, e as formas (olho de sono, boca em anel) se transformam devagar.

### Teste no PC (sem placa)

Na pasta `testes/pc`, rode `powershell -ExecutionPolicy Bypass -File rodar.ps1`. Agora são dois testes: o do desenhador (etapa 2) e o do bichinho (`teste_bichinho`: 15 casos do rosto em C++ contra o editor, e o animador rodando 60 s). Termina com `RESULTADO GERAL: PASSOU` ou `FALHOU`. Imagens em `testes/pc/saida/` (`caso-N-comparar.png`, `animacao.png`).

### Exportar o bichinho do editor de novo

Na raiz do repositório: `node ferramentas/bichinho/exportar.mjs "<pasta da Nebulosa>"` (precisa do editor 0.13.0 ou mais novo). Regera `main/bichinho_teste.h`, os casos do teste no PC e os prints das poses. Também dá para baixar só o `bichinho_teste.h` pelo editor: menu ⋯ > Exportar bichinho para o toy.

## Etapa 2 (versão 0.2.0, aprovada): rosto padrão parado

O que deve aparecer: o rosto padrão do editor (AB-3F9C-21E7-P: olhos brancos grandes, pupilas escuras, boca lilás pequena, bochechas rosa cortadas pela borda) dentro do círculo, com os cantos pretos. Tem que ficar igual a `docs/etapa2-editor-240.png` (o print do editor no tamanho da tela) e sem degraus nas bordas.

Na etapa 2, o monitor mostrava `Astral Boy v2 - versao 0.2.0` ao ligar e, a cada segundo, `NN quadros por segundo | por quadro: desenho X ms, conversao Y ms, envio Z ms`.

### Teste do desenhador no PC

O `rodar.ps1` (precisa do Visual Studio com C++) desenha o rosto e uma cartela de teste com o mesmo código da placa, compara com uma conta exata e com o navegador, e termina com `RESULTADO: PASSOU` ou `FALHOU`. As imagens lado a lado ficam em `testes/pc/saida/` (editor | conta exata | placa | diferença).

### Regravar o rosto do editor

Na raiz do repositório: `node ferramentas/rosto-teste/gravar.mjs "<pasta da Nebulosa>"`. Regera `main/rosto_teste.h`, `docs/etapa2-editor-240.png` e os arquivos de referência do teste do PC.

## Etapa 1 (versão 0.1.0, aprovada): tela acesa

O que deve aparecer: um círculo azul-escuro do tamanho da tela, com os quatro cantos pretos (a tela redonda simulada), um círculo claro no meio que cresce e diminui devagar, e uma bochecha rosa cortada pela borda. As bordas precisam estar lisas, sem degraus. A imagem de referência está em `docs/etapa1-previa.png`.

### Como gravar (VS Code com a extensão ESP-IDF)

1. Abra a pasta `firmware` no VS Code (Arquivo → Abrir Pasta).
2. Na barra de baixo, escolha o alvo **esp32s3** (ícone de chip). Se perguntar, use a ponte **ESP-USB Bridge / USB JTAG**.
3. Escolha a porta COM da placa (ícone de tomada).
4. Clique em **Build, Flash and Monitor** (ícone de chama).
5. No monitor, devem aparecer `Tela ST7789 240x240 ligada` e, a cada segundo, `NN quadros por segundo`.

### Se algo sair errado

| O que aparece | O que mudar em `placas/dev240/placa.cpp` |
| --- | --- |
| Cores trocadas (azul vira amarelo, preto vira branco) | `INVERTER_CORES` para `false` |
| Imagem cortada ou deslocada | `DESLOCAMENTO_Y` para `80` |
| Tela branca ou preta, nada desenhado | Conferir os fios da tela; mandar o texto do monitor |
| Poucos quadros por segundo | Normal na etapa 1; melhora quando o quadro passar a ser desenhado só onde mudou |

## Pastas

```
firmware/
  main/            app_main, sensores, áudio, o pacote da espécie (pacote_teste.h) e o bichinho exportado
  nebulosa/        desenhador, sorteio, rosto, animador e física (C++ puro, roda no PC)
  comportamento/   eventos, reações, humor, saudade
  ouvidos/         susto e música (volume e batida, na hora; nada gravado)
  sons/            jingle, susto, carinho, música da dança
  movimento/       acelerômetro: olhar, inclinar, chacoalhar, queda, virado
  placas/dev240/   tudo que é da placa de teste: tela, BOOT, microfone, alto-falante, MPU6050, serial
  testes/pc/       testes no PC, com as referências do editor (rodar.ps1)
  docs/            imagens de referência
```

## Pinos da placa dev240

| Peça | Pinos |
| --- | --- |
| Tela ST7789 (SPI) | CLK 4 · MOSI 5 · CS 6 · DC 7 · RST 15 · luz de fundo 16 |
| Microfone INMP441 | WS 11 · SCK 10 · DIN 12 |
| Amplificador MAX98357A | DOUT 8 · BCLK 17 · LRCK 18 |
| Toque TTP223 (saiu do projeto em 09/12/2026; lido enquanto estiver na protoboard) | 13 |
| Botão BOOT | 0 |
| Divisor da bateria | 9 |
| MPU6050 (I2C) | SDA 14 · SCL 21 (o 9 está com o divisor da bateria) |
