# Decisões

Registro das decisões do Raphael, mais recentes primeiro. Mudou uma decisão? Escreva a nova linha e marque a antiga como substituída, sem apagar.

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
| Celular perdido | O próprio toy pede o Liberar ao servidor, assinado (opção D) |
| Repositório (substitui a linha acima) | Repositório novo para a v2 (opção A: firmware, web, worker, tools, contracts e docs juntos, abertos em janelas separadas do VS Code). `lama-av/astral-boy-v2-firmware` (nome atual); `lama-av/astral-boy` fica intocado como documentação da v1 |
| Nebulosa | Continua no repositório próprio; o firmware e o site usam uma versão marcada (tag) dela |
| Modo rave | Fica por último: só depois de toda a base rodando na placa |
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
| Login | Sem e-mail: o celular que registrou é o dono |
| Código de dono | Fixo, com botão Liberar no site (sem gesto de renovação no toy) |
| Livro de fabricação | Não (ADR-003, opção A); o censo vem da certidão enviada pelo toy |
| Endereço | Grátis da Cloudflare (`*.workers.dev`); escolher o nome da conta antes de gravar os adesivos |
| Nome do bichinho | Dado e trocado no site |
| Kit Maker | Registra pela placa com firmware aberto, como "feito à mão" |
| Suporte manual | Não |
| Jornada (09/12/2026) | Roda dos 12 signos; fases comuns só por passos (sem prazo, sem prêmio); estrela final com desafio de prazo libera um amigo especial, que entra dourado nos rostos conhecidos e nunca vira skin; signos 1–11 não dão customização (opção A); signo 12 dá um efeito único sobre o rosto (aura); sem moedas nem loja |
| Amigos da jornada (09/12/2026) | 12 DNAs fixos da edição, desenhados à mão na Nebulosa, reservados no G1 (o sorteio da venda pula eles); todo signo tem amigo; aura ao completar os 12; terceiro olho continua no gene |
| Em aberto (09/12/2026) | Prêmio de cada signo: amigos (proposta atual) ou só badges; decidir antes da etapa 6 |
