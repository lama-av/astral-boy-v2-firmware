# Arquitetura

Resumo para quem programa. A versão completa, com diagramas, está no doc [Astral Boy — Arquitetura do software final](https://claude.ai/artifact/1wFmoCQPsHvi4EPMTBcEP3) (abas: principal, Back-end em detalhe, Sistemas em detalhe, Rosto sem XiaoZhi).

## As quatro peças

| Peça | Onde roda | Faz |
| --- | --- | --- |
| Firmware | ESP32-S3 (dev240 agora, Waveshare 1.46C depois) | Rosto vivo, sensores, Encontros por ESP-NOW, coleção de bichinhos, fila de registros, atualização no ninho |
| Nebulosa (C++) | Na placa e, depois, no navegador (WebAssembly) | DNA → rosto, personalidade e cores; poses, molas, desenho |
| Back-end | Cloudflare: um Worker (site + API) e o banco D1; login pelo Firebase | Contas, dono, procedência, fila do ninho, censo, espelho, arquivos de atualização |
| Bancada | PC do Raphael (Python) | Grava firmware assinado e queima as chaves no eFuse |

O toy fala com o mundo por pontes: o **rádio** (outros Astral Boys), a **tela** (código de dono e QR), o **adesivo NFC** (abre a página), a **USB** (reserva e Kit Maker) e o **Wi-Fi no ninho** (atualização, hora e a fila de registros: certidões, trocas, faróis de evento).

## Firmware

```
firmware/
  main/            app_main, sensores, áudio, pacote da espécie exportado do editor
  placas/dev240/   tela ST7789, BOOT, microfone, alto-falante, MPU6050 da protoboard
  placas/ws146c/   (futuro) tela SPD2010 redonda, touch, QMI8658, PCF85063
  nebulosa/        motor de rostos em C++: desenho, sorteio, rosto, animador, física
  comportamento/   eventos, reações, humor (depois: estados, coleção)
  ouvidos/ sons/   ouvidos e sons da v1
  movimento/       gestos do acelerômetro
  (depois)         rádio, fila do ninho, memória da coleção
```

- **Interface da placa (`placa.h`):** o único lugar que conhece chips e pinos. Portar para a Waveshare = escrever `placas/ws146c`.
- **Dois núcleos:** núcleo 1 só desenha; núcleo 0 cuida de sensores, rádio, áudio, USB e comportamento. As tarefas conversam por filas de eventos.
- **Escala:** o editor desenha num quadrado de 412 unidades; a placa multiplica por `largura ÷ 412` (0,58 na dev240). Na tela quadrada, o rosto fica dentro de um círculo, como na tela redonda.
- **Dados, não código:** poses, emoções, formas e cores vêm do save do editor, convertido na compilação. Só eixos novos do rig, efeitos novos ou regras novas do sorteio pedem C++.

## Back-end

Um Worker com arquivos estáticos (site) e rotas `/api/` (reivindicar, nome, liberar, perdido, meus, e as rotas assinadas do toy: fila, espelho). Confere o token do Firebase (Google ou link no e-mail). Banco D1: `bichinhos`, `aparelhos`, `contas`, `historico` (nunca apagado; o dono atual sai dele), `eventos e selos`. Conta e procedência: `adr/ADR-005-conta-e-procedencia.md` (revisa o ADR-002). O rosto nunca é guardado, é refeito a partir do código AB.

**Fila do ninho:** todo bichinho nasce no toy e funciona sem servidor. Certidões (nativo, ovos, filhos), trocas e encontros com faróis vão para uma fila na memória, assinados pelo aparelho, e sobem por HTTPS quando ele carrega no ninho. Respostas: aceito (marca feito), DNA repetido (recusa; sinal de cópia), assinatura inválida (descarta e avisa discretamente).

**NFC:** só NTAG213 com espelho de UID (`astralboy.com.br/b?id=`), programados em lote pelo fornecedor. Código de dono = conta entre o código AB e a chave do eFuse; o servidor refaz para conferir; para de valer depois de reivindicado.

## Segurança

- Chave da edição (carimbo do dono e pedidos do toy) e chave da família (Encontros) no eFuse, lidas só pelo periférico HMAC.
- Boot seguro e flash criptografado nas peças de venda; firmware assinado offline; volta automática para a versão anterior; contador de versão contra downgrade.
- Endereço de rádio aleatório trocado todo dia.
- Faróis de evento assinam com uma chave do evento; trocas de bichinho assinam com uma chave criada dentro de cada aparelho.
