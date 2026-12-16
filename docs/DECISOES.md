# Decisões

Registro das decisões do Raphael, mais recentes primeiro. Mudou uma decisão? Escreva a nova linha e marque a antiga como substituída, sem apagar.

## 2026-12-15

| Tema | Decisão |
| --- | --- |
| Troca de tela (substitui "encolhe até um pontinho" de 09/12) | Sempre um swipe na direção do gesto |
| Estrutura das telas Constelação e Eu | Aprovada; a qualidade visual melhora mais para a frente |
| Constelação (substitui a grade em páginas) | Um mapa só, em colmeia, com câmera; até 600 rostos. Fonte: `docs/origem/handoff-ux-1512-camera.md` |
| Sentido do gesto na Constelação (substitui o do handoff da câmera) | O mapa segue o dedo, como no celular: puxar para a esquerda leva ao vizinho da direita |
| Relógio (substitui os 3 s) | Some em 5 s e mostra também o dia da semana e o dia do mês |
| Motor Nebulosa | Não mexer por enquanto; foco na placa. Suspende a parte do motor do `docs/origem/handoff-ux-1512-corpo.md` |
| Silencioso (substitui virar de cabeça para baixo) | Primeiro item de Eu → Ajustes, sem gesto. Fonte: `docs/origem/handoff-ux-1512-corpo.md` |
| De cabeça para baixo (substitui emburrado + silencioso) | Fica confuso e o rosto gira até ficar de pé. Mesma fonte |
| Tela contra a mesa | Apaga a tela; nada dispara até desvirar. Mesma fonte |
| Idade do bichinho | Conta o tempo real, desligado inclusive (decisão de 15/12/2026, com a bateria de backup do relógio). A hora nunca volta para trás. Substitui a regra de contar só o tempo ligado. Fonte: `docs/origem/handoff-idade-1512.md` |
| Dormir em vez de desligar | O case não tem botão: o toy dorme sozinho e acorda só com toque. 5 min é proposta do firmware |
| Bateria | O toy terá bateria |
| Shield | Em aberto: pode sair. Ver `docs/retorno-hardware-1512.md` |
| Usar rosto | Vai direto para o Rosto, com o bichinho escolhido |
| Bichinho novo | Entra na Constelação no instante em que nasce |
| Letra das telas | O Raphael vai trazer um pacote de fontes; a letra de riscos é provisória |

## 2026-12-10

| Tema | Decisão |
| --- | --- |
| 12 amigos da jornada | Adiados: desenhar só antes de congelar o `G1` |
| Congelar o `G1` | Só no lançamento (recomendação seguida pelo Raphael) |
| Poses tonto, dançando, comendo e faminto | Feitas por ajuste de eixos no `SPECIES0` (Nebulosa 0.15.0), a pedido do Raphael |
| Núcleo C++ da Nebulosa | Autorizado levar `firmware/nebulosa/` para o `core/` da Nebulosa (uma cópia só). O firmware troca para a da Nebulosa quando houver tag, depois do teste dourado |
| BOOT na dev240 | Só faz bichinho novo, segurando 0,6 s (o tempo do carinho). Todas as outras interações pelo módulo de toque; chamado e tonto saem do BOOT |
| Código do nativo (C1) | `fmix64(FNV-1a 64)` de `"AB1N"` + MAC + linha + pacote + tentativa. Formato em `contracts/C1-codigo.md` (fonte: `docs/origem/handoff-contratos-1012.md`) |
| Registro do bichinho (C7) | 32 bytes por rosto da Constelação, formato 1. Formato em `contracts/C7-registro.md` (mesma fonte) |
| Bichinho novo (teste) | Feature de teste na dev240: segurar o BOOT 5 s a qualquer hora (substitui a janela de 3 s ao ligar, do mesmo dia); sai antes do lançamento |

## 2026-12-09 (Bíblia; fonte: `handoff-biblia-0912.md`, aba Conselho de Design)

| Tema | Decisão |
| --- | --- |
| Conta (substitui "sem e-mail" de 06/12) | O toy funciona sem conta. Login com Google ou link no e-mail pelo Firebase Authentication; sem Apple. Worker só confere o token. ADR-005 |
| Liberar (substitui a opção D de 08/12) | Só no site, logado. O toy não tem botão Liberar |
| Toy perdido | Marcar "perdido" no site; ninguém reivindica nem troca os bichinhos dele; ovos e filhos vão para um toy novo da mesma conta pelo ninho; o nativo fica preso ao toy |
| Procedência | Página viva: origem, criado por, pais, dono atual por apelido (opcional), número de donos. Histórico nunca apagado no servidor (revisa o ADR-002). ADR-005 |
| Bichinhos | Nativo (`hash(MAC + edição)`, nunca trocado), ovos (jornada) e filhos (cruzamento, 2 por par). O toy guarda só origem e pais |
| Constelação | É a coleção: grade de rostinhos; coloridos = seus, cinza = encontrados e amigos especiais |
| Encontro | Troca um cartão estelar só com o DNA do rosto ativo; o outro vira carta cinza, nunca rosto |
| Troca | Transferência em 3 passos (oferta, aceite, efeito), assinada com chave criada no aparelho; só na v2.2 |
| Navegação (substitui a de 08/12) | Cima = relógio; laterais = Rosto, Constelação, Jornada, Ninho, Eu; baixo = trocar rosto; 8 s volta ao rosto. Sem menu radial nem menu de cima |
| Jornada (substitui as linhas de jornada de 09/12 abaixo) | Mapa estilo Mario World; fase 1.1 = 10 passos e o primeiro ovo (choca com 30); até ~10 mil passos no 12º; estrela final com prazo que só dá bônus e nunca falha; amigo especial entra cinza; 12º dá efeito no rosto. Nada chama a pessoa; nada regride |
| Cristais (16/12/2026) | Os ovos da jornada viram **cristais de essência astral**: enchem com os passos e, com um toque, despertam um bichinho. Onde os documentos dizem "ovo" da jornada, leia cristal. O ovo de TPU da embalagem continua |
| Roda dos signos (16/12/2026) | Roleta: gira com o dedo; o topo é a seleção, maior e colorida; os outros ficam cinza. Só se entra no signo atual e nos completos; os que faltam têm cadeado, e o bichinho marca onde a pessoa está |
| Amigos ou badges | Resolvido: amigos (substitui a linha "em aberto") |
| Rave | Cortada da v2; a música fica com o estado Dançando |
| TTP223 | Fora; carinho na tela inteira |
| NFC | Só NTAG213 com espelho de UID, link `astralboy.com.br/b?id=`; sem NTAG424 nem Worker de checagem |
| Selos de evento | Farol por rádio assinado com chave do evento; sobe na fila do ninho |
| Registro | Fila no toy (certidões, trocas, faróis), enviada por HTTPS no ninho |
| Escopo | v2.0 lançamento; v2.1 jornada, ovos, Ninho; v2.2 cruzamento, troca, selos, espelho, figurinhas |
| Versão do firmware | `2.0.0-etapa.N` até o lançamento; lançamento = `2.0.0`; depois `2.1.0`, `2.2.0` |
| Bateria | LiPo 1000 mAh (40 × 30 × 8 mm), MX1.25 |

## 2026-12-08

| Tema | Decisão |
| --- | --- |
| Firmware | Novo em ESP-IDF, sem o XiaoZhi (ADR-004, opção B). Da v1 só vêm os ouvidos (`astral_ears.h`), as musiquinhas (`astral_music.h`), as regras de `React()` e os pinos |
| Rosto | Desenhado ao vivo pela Nebulosa portada para C++, com renderizador próprio; sem LVGL até os menus pedirem |
| Bichinho de partida | O padrão do editor, AB-3F9C-21E7-P (equilibrado, PETG), antes de portar o sorteio |
| Tela de teste | ST7789 240 × 240 com a tela redonda simulada (rosto num círculo, cantos pretos) |
| Sensores que faltam | Simulados pelo botão BOOT, pelo toque TTP223 e por comandos no monitor serial |
| MPU6050 | SDA no GPIO 14, SCL no GPIO 21 (o 9 é do divisor da bateria) |
| Repositório | `lama-av/astral-boy`, com a v1 numa branch; pasta local `ASTRAL BOY COMPANION` |
| Atualização | Pelo Wi-Fi, sozinho, enquanto carrega no ninho; USB como reserva (substitui "só pela USB") |
| O que sai do toy pelo Wi-Fi | Certidão de nascimento (código AB, edição, sorteio, versão, data); pedido de Liberar; espelho da Constelação só se o dono ativar; relatório de travamento só se o dono ativar (desligado de fábrica, ligado nas peças de teste). Nada de voz, nunca |
| Celular perdido | O próprio toy pede o Liberar (substituída em 09/12: entra com a mesma conta em outro celular) |
| Repositório (substitui a linha acima) | Repositório novo para a v2 (opção A: firmware, web, worker, tools, contracts e docs juntos, abertos em janelas separadas do VS Code). `lama-av/astral-boy-v2-firmware` (nome atual); `lama-av/astral-boy` fica intocado como documentação da v1 |
| Nebulosa | Continua no repositório próprio; o firmware e o site usam uma versão marcada (tag) dela |
| Modo rave | Fica por último (substituída em 09/12: cortada) |
| Marco de 100 dias | Mantido (sem lua) |
| Viagem pelo espaço (contador de passos) | Mantida no projeto |
| Navegação | Deslizes que começam na borda: cima abre menu translúcido; laterais trocam de tela (Rosto, Constelação, Relógio, Viagem, Eu) com transição de pontinhos; baixo reservado; meio da tela é carinho |
| Estrela viajante | Cortada |
| Toque | Deslizes = carinho; segurar e arrastar = olhos seguem o dedo; cutucada escala (olha → fecha os olhos → irritado → emburrado) |
| Web app | Repositório separado (substitui a opção A); contratos ficam neste repositório e o web app usa uma versão marcada |

## 2026-12-06

| Tema | Decisão |
| --- | --- |
| Hospedagem | Um Worker da Cloudflare com arquivos estáticos (site + API) e D1, plano grátis |
| Login | Sem e-mail (substituída em 09/12: conta Firebase) |
| Código de dono | Fixo, com botão Liberar no site (sem gesto de renovação no toy) |
| Livro de fabricação | Não (ADR-003, opção A); o censo vem da certidão enviada pelo toy |
| Endereço | Grátis da Cloudflare (`*.workers.dev`); escolher o nome da conta antes de gravar os adesivos |
| Nome do bichinho | Dado e trocado no site |
| Kit Maker | Registra pela placa com firmware aberto, como "feito à mão" |
| Suporte manual | Não |
| Jornada (09/12/2026) | Roda dos 12 signos; fases comuns só por passos (sem prazo, sem prêmio); estrela final com desafio de prazo libera um amigo especial, que entra dourado nos rostos conhecidos e nunca vira skin; signos 1–11 não dão customização (opção A); signo 12 dá um efeito único sobre o rosto (aura); sem moedas nem loja |
| Amigos da jornada (09/12/2026) | 12 DNAs fixos da edição, desenhados à mão na Nebulosa, reservados no G1 (o sorteio da venda pula eles); todo signo tem amigo; aura ao completar os 12; terceiro olho continua no gene |
| Em aberto (09/12/2026) | Prêmio de cada signo: amigos (proposta atual) ou só badges; decidir antes da etapa 6 |
