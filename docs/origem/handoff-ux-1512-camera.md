# Handoff UX 15/12/2026: câmera da Constelação e do Astrolábio

De: UX (Bíblia do Produto, aba UX do toy, rev 60). Para: agente de código do firmware.
Esboço: docs/origem/esboco-camera-constelacao-astrolabio.png

## DECIDIDO (Raphael, 15/12)

### Constelação: um mapa só, sem páginas
- Substitui as páginas de 7 rostos. A coleção é um mapa único em colmeia (grid hexagonal), até 600 rostos.
- O rosto inicial (nativo) fica no centro (0,0). Cada rosto novo entra na próxima célula de uma espiral hexagonal, na ordem em que chegou. A posição é derivada do índice na coleção; não precisa ser gravada.
- A tela é uma câmera: mostra 7 rostos, o do centro maior e em evidência (borda branca) e os 6 vizinhos menores.
- Swipe na direção de um vizinho (6 direções, incluindo diagonais; escolher a mais próxima do ângulo do gesto) anima a câmera suave até ele (~250 ms, ease-out), e ele cresce enquanto o antigo encolhe.
- Ao abrir a tela, a câmera começa no rosto ativo.
- Toque no centro abre o card; segurar parado continua sendo carinho; deslize da borda lateral continua trocando de tela.
- Rostos coloridos e apagados seguem a tabela já existente.

### Astrolábio: câmera segue a estrela atual
- Roda dos 12 signos; tocar num signo entra no canvas daquele signo.
- A estrela onde o bichinho está fica sempre no centro da tela, marcada pelo rosto.
- Ao avançar de fase, a câmera viaja pela trilha até a próxima estrela.
- Arrastar o dedo espia o resto da trilha; ao soltar, a câmera volta à estrela atual.

## PROPOSTA (técnica, confirmar na implementação)
- Desenhar só as células dentro do círculo da câmera (≤ ~19 durante a animação); nunca renderizar o mapa inteiro.
- Cache de miniaturas em PSRAM só para os visíveis + 1 anel; gerar o rosto a partir do DNA sob demanda.
- Memória: 600 × registro da Constelação (C7, 32 bytes) ≈ 19 KB, já na flash.

## EM ABERTO
- Coleção cheia (600): o que acontece com novos encontros.

## Afeta quem?
- Firmware (telas Constelação e Astrolábio). Web app: o espelho da Constelação pode usar o mesmo layout em espiral.
