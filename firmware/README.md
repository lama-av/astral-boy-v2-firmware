# Astral Boy v2 — firmware

Firmware novo em ESP-IDF, sem o XiaoZhi (ADR-004). Começa na placa de teste **dev240** (ESP32-S3 N16R8 + tela ST7789 de 240 × 240 na protoboard) e depois ganha a pasta `placas/ws146c` para a Waveshare 1.46C.

## Etapa 2 (versão 0.2.0): rosto padrão parado

O que deve aparecer: o rosto padrão do editor (AB-3F9C-21E7-P: olhos brancos grandes, pupilas escuras, boca lilás pequena, bochechas rosa cortadas pela borda) dentro do círculo, com os cantos pretos. Tem que ficar igual a `docs/etapa2-editor-240.png` (o print do editor no tamanho da tela) e sem degraus nas bordas.

No monitor: `Astral Boy v2 - versao 0.2.0` ao ligar e, a cada segundo, `NN quadros por segundo | por quadro: desenho X ms, conversao Y ms, envio Z ms`.

### Teste no PC (sem placa)

Na pasta `testes/pc`, rode `powershell -ExecutionPolicy Bypass -File rodar.ps1` (precisa do Visual Studio com C++). Ele desenha o rosto e uma cartela de teste com o mesmo código da placa, compara com uma conta exata e com o navegador, e termina com `RESULTADO: PASSOU` ou `FALHOU`. As imagens lado a lado ficam em `testes/pc/saida/` (editor | conta exata | placa | diferença).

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
  main/            app_main e o rosto de teste (rosto_teste.h, gerado pela ferramenta)
  nebulosa/        desenhador: polígonos, traços, transparência, recorte (C++ puro, roda no PC)
  placas/dev240/   tudo que é da placa de teste: pinos, tela; depois toque, MPU6050, áudio
  testes/pc/       teste do desenhador no PC, com as referências do navegador
  docs/            imagens de referência
```

## Pinos da placa dev240

| Peça | Pinos |
| --- | --- |
| Tela ST7789 (SPI) | CLK 4 · MOSI 5 · CS 6 · DC 7 · RST 15 · luz de fundo 16 |
| Microfone INMP441 | WS 11 · SCK 10 · DIN 12 |
| Amplificador MAX98357A | DOUT 8 · BCLK 17 · LRCK 18 |
| Toque TTP223 | 13 |
| Botão BOOT | 0 |
| Divisor da bateria | 9 |
| MPU6050 (I2C) | SDA 14 · SCL 21 (o 9 está com o divisor da bateria) |
