# UX do toy

Frase-guia: **ele não responde, ele reage.** O que é ferramenta sai; o que é reação fica. Fontes e o que mudou: `README.md`.

## Princípios

1. **Ele percebe você antes de você fazer algo.** A proximidade acorda o olhar; o primeiro contato é sempre dele.
2. **Cada gesto tem uma resposta, e ela depende da personalidade.** O mesmo carinho derrete o carente e só acalma um pouco o ranzinza.
3. **Gestos físicos, não botões.** Tocar, aproximar, chacoalhar, apagar a luz, fazer barulho.
4. **Nunca punição.** Sente saudade, nunca adoece nem morre. Afeto sem culpa.
5. **Pouco texto.** Rosto primeiro, ícones grandes, no máximo 3 palavras por vez.
6. **Feedback em camadas:** rosto (principal), LED, vibração; som só quando faz sentido.
7. **O microfone nunca grava.** Só volume e batida, na hora, dentro do chip.

## Sentidos

| Sentido | Hardware | Interações |
| --- | --- | --- |
| Tato | Tela touch | Deslizes no rosto = carinho; segurar o dedo e arrastar devagar = os olhos seguem o dedo; cutucada (toque rápido) = reação que escala até ele ficar irritado |
| Presença | VCNL4040, proximidade | Acorda e olha; fica tímido se chegar muito perto; segue a mão com os olhos |
| Visão | VCNL4040, luz | Escureceu = boceja e dorme; luz forte de repente = aperta os olhos; amanhecer = acorda devagar |
| Equilíbrio | IMU | Física dos olhos; chacoalhar demais = tonto; de cabeça para baixo = estranha; encostar em outro = brincadeira |
| Audição | Microfone | Barulho alto = susto; música com batida = dança; silêncio longo = sonolento; assobio = olha em volta |
| Tempo | Relógio | Rotina do dia e marcos; deslizar da borda de cima ou virar o aparelho mostra a hora por 5 s |
| Energia | Bateria | Carregando = "come"; bateria baixa = fome |
| Passos | IMU | Jornada dos 12 signos e ovos chocando (v2.1) |
| Outros | Rádio ESP-NOW | Encontros, brincadeiras, laços, faróis de evento |

## Estados emocionais

| Estado | Quando | Rosto | LED | Vibração / som |
| --- | --- | --- | --- | --- |
| Órbita (dormindo) | Escuro, sozinho, madrugada | Olhos fechados em arco, boca pequena, respiração lenta | Mínimo, pulsando devagar | — |
| Despertar | Mão chegando ou pegou na mão | Olhos abrem devagar, boca em "o" | Esquenta aos poucos | Pulso leve |
| Curioso | Mão se aproximando, luz mudando | Olhos seguem a mão, um maior que o outro | Cor suave | — |
| Feliz / Supernova | Carinho, colo | Olhos em meia-lua, boca aberta com dentinhos | Rosa ou pêssego | Vibração curta e macia |
| Assustado | Som alto e seco, queda | Olhos arregalados, pupilas pequenas, boca em "O" tremendo | Pisca branco uma vez | Tremida curta |
| Tonto | Chacoalhado demais | Olhos em espiral, boca ondulada | Cor oscilando | Vibração irregular |
| Eclipse (emburrado) | Cabeça para baixo, ignorado muito tempo | Olhos semicerrados de lado, boca para baixo | Frio e fraco | — |
| Faminto | Bateria baixa | Olhos caídos e pidões | Esfria | Um suspiro raro |
| Comendo | Plugado | Olhos fechados de satisfação, boca mastigando | Pulso quente | "Nham" na primeira vez do dia |
| Dançando | Música estável | Olhos fechados curtindo, balança no ritmo | Na batida | — |
| Saudade | Muitas horas sem interação | Olhos marejados, lágrima | Azulado | — |
| Ronronando | Carinho contínuo | Olhos fechando de prazer | Pulso quente e lento | Vibração ronronante |

Poses que já existem na Nebulosa: neutro, feliz, assustado, sono, curioso, bravo, carinho, saudade. Faltam: **tonto, dançando, comendo, faminto**.

## Toque: carinho, olhar e cutucada (08/12/2026)

| Gesto | Como o toy reconhece | Reação |
| --- | --- | --- |
| Carinho | Deslizes no meio da tela, ou dedo parado (nunca tem outro sentido) | Feliz, depois ronronando |
| Seguir o dedo | Dedo apoiado e arrastado devagar | Os olhos acompanham o dedo pela tela |
| 1ª cutucada | Toque rápido | Surpresa: olha para o ponto tocado, sem piscar |
| 2ª e 3ª cutucadas (em poucos segundos) | Toques rápidos seguidos | Fecha os olhos num susto curto, como quem leva um toque na cara |
| 4ª cutucada em diante | Continua cutucando | Fica irritado (pose bravo); se insistir, emburra (Eclipse) e vira o rosto |
| Parou de cutucar | Alguns segundos sem toque | A irritação some devagar, mais rápido nos calmos e mais devagar nos ranzinzas |

O "fechar o olho" da cutucada é uma pose curta por cima da animação, como o piscar, então não briga com o piscar automático. A quantidade de cutucadas até irritar varia com a personalidade.

## Ciclo de vida

| Fase | Quando | Como ele é |
| --- | --- | --- |
| Ovo | Antes da primeira carga | Só um ovo na tela, que balança se chacoalhado |
| Nascimento | Primeira carga | Uma gota de luz se condensa; rosto e personalidade aparecem; código de dono e QR |
| Filhote | Dias 1 a 7 | Pisca muito, se assusta fácil; um sentido novo por dia, apresentado por um ícone pequeno |
| Jovem | Dias 8 a 30 | Rotina própria, mais personalidade, gestos aprendidos com amigos |
| Adulto | Dias 31 a 99 | Calmo, expressões mais ricas, reconhece o melhor amigo |
| Marco de 100 dias | Dia 100 em diante | Terceiro olho pode se abrir nos lendários; brilho no contorno (nome da fase em aberto) |

Marcos de 7, 30 e 100 dias têm animação especial e entram no diário. Nunca: morrer, adoecer, regredir de fase, perder um amigo.

## Navegação e telas (Bíblia, 09/12/2026)

O meio da tela é sempre do bichinho. Instrumentos só aparecem quando a pessoa pede e voltam sozinhos ao rosto.

| Gesto | O que faz |
| --- | --- |
| Deslizar no meio | Carinho |
| Segurar e arrastar no meio | Olhos seguem o dedo |
| Dedo parado | Carinho (ronrona); nunca tem outro sentido |
| Cutucar várias vezes | Escala: olha, fecha os olhos, fica irritado |
| Da borda de cima para baixo | Relógio por cima do rosto, some em 5 s (virar o aparelho também mostra) |
| De uma lateral | Troca de tela: swipe na direção do dedo, com as duas telas coladas |
| Da borda de baixo para cima | Troca de rosto entre os seus bichinhos coloridos |
| 8 s sem tocar | Volta ao rosto |

- **Telas laterais, em carrossel:** Rosto → Constelação → Astrolábio → Nebulosa → Eu → Rosto; dá a volta nos dois sentidos. Na v2.0: Rosto → Constelação → Eu → Rosto.
- **Gesto de borda:** deslize que começa na faixa `FAIXA_BORDA_PX` (em teste: 55 px, calibrar no case F2) e entra na tela.
- **Não existem:** menu radial, menu de cima, tela Rave.
- **Vocabulário dos canais:** o Rosto só mostra emoção (sem texto, números ou ícones). Relógio e telas laterais são instrumentos.
- **Qualquer coisa em no máximo dois gestos** a partir do rosto.
- **Estados automáticos** (dormir, dança, marco, medalha) interrompem só o rosto, nunca uma tela aberta pelo dono.
- **Teste pendente:** medir na 1.46C se o touch tem ruído perto da borda do case; um deslize de borda não pode disparar sozinho.
- Na dev240, sem touch, os gestos vêm do monitor serial (`swipe cima`, `swipe esquerda`...).
- Wireframe das 13 telas: aba UX do toy da Bíblia.

| Tela | O que tem |
| --- | --- |
| **Constelação** | A coleção: um mapa em colmeia com câmera, o rosto do centro maior e 6 vizinhos; arrastar o mapa, que segue o dedo, traz um vizinho para o centro. Coloridos = os seus bichinhos (nativo, ovos chocados, filhos); cinza = rostos encontrados e amigos especiais da jornada. Tocar no centro abre o card (nome, arquétipo, raridade, quando se conheceram, reencontros; nos seus, origem e pais). Seu: sair ou trocar o rosto ativo. Cinza: só sair |
| **Astrolábio** (v2.1) | Mapa dos 12 signos (ver abaixo) |
| **Nebulosa** (v2.1; nos docs, sempre "tela Nebulosa") | Ovo chocando no centro com anel de progresso; até 9 guardados numa fileira embaixo; tocar num guardado troca qual choca. Com 9, ovo novo só entra quando outro chocar |
| **Eu** | Sem rosto; fundo na cor do DNA do bichinho ativo. Quatro partes roladas pela borda: **Dados** (abre aqui: nome, idade, fase, raridade, origem e pais), **Diário** (marcos, um por tela), **Dono** (QR, código, registrado ou livre, apelido) e **Ajustes** (volume, vibração, sensibilidade, encontros, Wi-Fi, espelho, relatório de travamento, negativo depois do 12º signo, versão, créditos). Só os Ajustes mudam algo. Sem brilho manual. **Sem botão Liberar** |

## Encontros e brincadeira

- **Encontro:** automático, a qualquer distância que o rádio alcance; nada na hora. Os toys trocam um *cartão estelar* só com o DNA do rosto ativo; o outro entra como carta cinza na Constelação, redesenhada pela Nebulosa, que dá para ver e nunca para usar como rosto. Ao pegar o aparelho depois, ele olha para cima ("conheci alguém").
- **Reencontro:** sobe o contador e o laço (conhecido, amigo, melhor amigo).
- **Brincadeira:** encostar ou chegar muito perto; o rosto do amigo entra pela borda do lado do encosto. Pega-pega, espelho, dança junto, troca de lugar. Afastar no meio = tchau.
- **Bateria baixa:** encontros automáticos pausam; o encosto continua.
- **Poupar bateria:** desligar encontros automáticos no Eu; o encosto ainda registra o encontro.
- **Farol de evento:** um Astral Boy no estande emite e assina com a chave do evento; quem passa ganha a estrela do evento e uma pose especial naquele dia (v2.2).

## Bichinhos: nativo, ovos e filhos

| Tipo | Como nasce | Semente do DNA | Vai para outra pessoa? |
| --- | --- | --- | --- |
| Nativo | No primeiro ligar | `hash(MAC + edição)`, impresso no card | Nunca |
| Ovo (v2.1) | Fases da jornada | `hash64(MAC + edição + nº do ovo + 64 bits aleatórios do hardware)` | Por troca |
| Filho (v2.2) | Cruzamento por toque, os dois donos aceitam; cada aparelho gera o seu (2 por par de pais) | Cada gene de um dos pais por `hash64(DNA A + DNA B + MAC + aleatório)`, mutação rara | Por troca |

- O MAC em toda semente garante que dois aparelhos nunca geram o mesmo DNA, sem depender do servidor. O toy guarda só a origem e os pais de cada bichinho; um rosto ocupa cerca de 32 bytes.
- **Troca (v2.2) é transferência, não cópia,** com os dois aparelhos encostados e os dois donos confirmando: oferta (bichinho bloqueado, número de troca) → aceite (recibo com o mesmo número) → quem enviou só apaga ao receber o recibo. Energia caiu no meio: fica pendente até reencontrar ou o ninho conferir no servidor. Oferta e recibo assinados com chave criada dentro do aparelho.



## Jornada do zodíaco e ovos (v2.1; Bíblia, 09/12/2026)

> Desde 16/12/2026 (Raphael), os ovos da jornada são **cristais de essência astral**: enchem com os passos e despertam com um toque. Onde está escrito "ovo" e "chocar" abaixo, leia "cristal" e "despertar".

| Peça | Como funciona |
| --- | --- |
| Mapa | Estilo Super Mario World. Abre no signo atual; tocar fora afasta para a roda dos 12 signos, que gira com o dedo como uma roleta: o signo do topo é o escolhido, maior e colorido, e os outros ficam cinza; tocar no escolhido entra nele (Raphael, 16/12/2026) |
| Mundo | Cada signo é desenhado como a sua constelação; cada estrela é uma fase e um marcador anda pela trilha; a trilha andada fica colorida |
| Metas | Fase 1.1 pede 10 passos e dá o primeiro ovo, que choca com 30 passos. Sobe devagar até cerca de 10 mil passos no 12º signo (curva sai de um simulador) |
| Prêmio do signo | Completar cada signo de 1 a 11 dá um ovo lendário, além do amigo especial |
| Estrela final | Desafio com prazo que dá bônus e **nunca falha**: no prazo, o amigo especial chega com brilho; fora do prazo, chega igual ao completar a estrela |
| Amigo especial | 12 fixos da edição, desenhados pelo Raphael na Nebulosa e reservados no G1; entram como carta cinza e nunca viram rosto |
| Signo 12 | Libera o **negativo**: as cores do rosto e do fundo invertidas, ligado e desligado em Eu → Ajustes. Relógio, anel e outras telas ficam normais |
| Ovos | Guarda vários, choca um por vez (escolhido na tela Nebulosa); comum, raro e lendário pedem 1×, 3× e 6× os passos; passos contam para o ovo e a jornada ao mesmo tempo. Chocou: entra colorido na Constelação |
| No rosto | Anel fininho na borda acompanha o ovo, só enquanto a pessoa anda |
| Depois do 12º | Proposta: nova volta com metas fixas, um ovo por fase, raro um pouco mais provável a cada volta |

**Regras:** nada chama a pessoa (nenhum som, luz ou vibração avisa de meta, ovo ou prazo); nada se perde por ficar parado (ovos, fases e laços não regridem). Sem moedas nem loja.

## Rave: cortada da v2

O rosto sumia e era o recurso mais caro (desempenho, bateria, aviso de fotossensibilidade). A música fica com o estado Dançando. Histórico na aba "Modo rave (fora da v2)" da Bíblia; pode virar um projeto próprio de sintetizador de vídeo.

## Comodidades

- **Relógio:** deslizar da borda de cima ou virar o aparelho mostra a hora, o dia da semana e o dia do mês por 5 s, por cima do rosto. Único recurso de relógio.
- **Silencioso rápido:** de cabeça para baixo por 2 s silencia som e vibração.
- **Modo chaveiro:** escuro e sem proximidade = tela apaga; só um chacoalhão forte e proposital acorda.
- **Bateria visível:** fome quando baixa; "barriga enchendo" no carregador.
- **Atualização no ninho:** carregando com Wi-Fi salvo, ele "recebe uma transmissão do espaço" e atualiza sozinho.

## Engajamento

Surpresa (3 a 5 respostas possíveis por gesto, sorteadas com peso pela personalidade; reações raras de 1 em 50), progresso (fases e marcos) e social (Encontros). Sem notificações insistentes: ele só vibra em resposta a algo que a pessoa fez ou em marcos. Jornada e ovos chegam na v2.1; cruzamento, troca e selos na v2.2.

## Riscos de UX

| Risco | Cuidado |
| --- | --- |
| Deslize de borda disparando sozinho | Medir ruído do touch perto da borda da 1.46C antes de fechar os gestos |
| Toques sem querer na bolsa | Carinho exige mais de meio segundo; tela bloqueia no modo chaveiro |
| Chacoalhar no bolso | Movimento contínuo de caminhada é ignorado |
| Novidade passa em 2 semanas | Fases, atualizações no ninho e encontros |
| Pessoa sem amigos com Astral Boy | Eventos e farol nas feiras |

**Para validar:** dar o toy a 5 pessoas por uma semana e anotar o que fazem sem ser ensinadas, quantas vezes por dia o pegam e o que mostram aos outros.
