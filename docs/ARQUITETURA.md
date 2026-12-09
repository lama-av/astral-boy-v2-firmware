# Arquitetura

Resumo para quem programa. A versão completa, com diagramas, está no doc [Astral Boy — Arquitetura do software final](https://claude.ai/artifact/1wFmoCQPsHvi4EPMTBcEP3) (abas: principal, Back-end em detalhe, Sistemas em detalhe, Rosto sem XiaoZhi).

## As quatro peças

| Peça | Onde roda | Faz |
| --- | --- | --- |
| Firmware | ESP32-S3 (dev240 agora, Waveshare 1.46C depois) | Rosto vivo, sensores, Encontros por ESP-NOW, atualização no ninho |
| Nebulosa (C++) | Na placa e, depois, no navegador (WebAssembly) | DNA → rosto, personalidade e cores; poses, molas, desenho |
| Back-end | Cloudflare: um Worker (site + API) e o banco D1 | Registro de dono, censo, espelho da Constelação, arquivos de atualização |
| Bancada | PC do Raphael (Python) | Grava firmware assinado e queima as chaves no eFuse |

O toy fala com o mundo por pontes: o **rádio** (outros Astral Boys), a **tela** (código de dono e QR), o **adesivo NFC** (abre a página), a **USB** (reserva e Kit Maker) e o **Wi-Fi no ninho** (atualização, hora, certidão, Liberar, espelho).

## Firmware

```
firmware/
  main/            app_main
  placas/dev240/   tela ST7789, depois toque, MPU6050, áudio da protoboard
  placas/ws146c/   (futuro) tela SPD2010 redonda, touch, QMI8658, PCF85063
  nebulosa/        (etapa 2+) motor de rostos em C++
  servicos/        (etapa 4+) ouvidos e sons da v1, eventos, console serial, memória
  app/             (etapa 4+) comportamento, estados, rave
  dados/           (etapa 3+) especie.json exportado do editor
```

- **Interface da placa (`placa.h`):** o único lugar que conhece chips e pinos. Portar para a Waveshare = escrever `placas/ws146c`.
- **Dois núcleos:** núcleo 1 só desenha; núcleo 0 cuida de sensores, rádio, áudio, USB e comportamento. As tarefas conversam por filas de eventos.
- **Escala:** o editor desenha num quadrado de 412 unidades; a placa multiplica por `largura ÷ 412` (0,58 na dev240). Na tela quadrada, o rosto fica dentro de um círculo, como na tela redonda.
- **Dados, não código:** poses, emoções, formas e cores vêm do save do editor, convertido na compilação. Só eixos novos do rig, efeitos novos ou regras novas do sorteio pedem C++.

## Back-end

Um Worker com arquivos estáticos (site) e rotas `/api/` (registro, nome, liberar, meus, sair, e as rotas assinadas do toy: nascimento, liberar, espelho). Banco D1 com 4 tabelas: `donos`, `bichinhos`, `historico`, `espelhos`. Sem e-mail e sem dado pessoal. Detalhes na aba Back-end em detalhe.

## Segurança

- Chave da edição (carimbo do dono e pedidos do toy) e chave da família (Encontros) no eFuse, lidas só pelo periférico HMAC.
- Boot seguro e flash criptografado nas peças de venda; firmware assinado offline; volta automática para a versão anterior; contador de versão contra downgrade.
- Endereço de rádio aleatório trocado todo dia.
