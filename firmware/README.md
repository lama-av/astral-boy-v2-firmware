# Astral Boy v2 — firmware

Firmware novo em ESP-IDF, sem o XiaoZhi (ADR-004). Começa na placa de teste **dev240** (ESP32-S3 N16R8 + tela ST7789 de 240 × 240 na protoboard) e depois ganha a pasta `placas/ws146c` para a Waveshare 1.46C.

## Etapa 1: tela acesa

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
  main/            app_main e o desenho (por enquanto, o teste da etapa 1)
  placas/dev240/   tudo que é da placa de teste: pinos, tela; depois toque, MPU6050, áudio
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
