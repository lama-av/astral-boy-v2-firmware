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
| Audição | Microfone | Barulho alto = susto; música com batida = rave; silêncio longo = sonolento; assobio = olha em volta |
| Tempo | Relógio | Rotina do dia e marcos; virar o aparelho mostra a hora por 3 s |
| Energia | Bateria | Carregando = "come"; bateria baixa = fome |
| Outros | Rádio ESP-NOW | Encontros, brincadeiras, laços |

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
| Dançando → rave | Música estável | Olhos fechados curtindo; depois abre o rave | Na batida | — |
| Saudade | Muitas horas sem interação | Olhos marejados, lágrima | Azulado | — |
| Ronronando | Carinho contínuo | Olhos fechando de prazer | Pulso quente e lento | Vibração ronronante |

Poses que já existem na Nebulosa: neutro, feliz, assustado, sono, curioso, bravo, carinho, saudade. Faltam: **tonto, dançando, comendo, faminto**.

## Toque: carinho, olhar e cutucada (08/12/2026)

| Gesto | Como o toy reconhece | Reação |
| --- | --- | --- |
| Carinho | Deslizes rápidos e repetidos no meio da tela (para baixo ou de baixo para cima) | Feliz, depois ronronando |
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

## Navegação e telas

Tudo começa e termina no rosto; nenhuma tela fica a mais de dois toques dele. Segurar 2 s volta um nível; 8 s sem toque volta ao rosto. Ver a tabela de telas em `../FRONTEND.md`.

| Destino | O que tem |
| --- | --- |
| **Constelação** | Amigos (rosto, nome, laço, dia do encontro), presentes, selos de evento, medalhas; girar na borda passa os itens |
| **Eu** | Nome, idade, fase, raridade, código de dono e QR, Liberar, Conectar ao Wi-Fi, encontros automáticos, espelho da Constelação, relatório de travamento, sensibilidade, volume, versão e créditos |
| **Rave** | Pelo menu ou sozinho com música |

### Navegação pelas bordas (decidido em 08/12/2026)

O meio da tela é sempre do bichinho: deslizar ali é carinho, em qualquer direção. Os menus só abrem com um deslize que **começa na borda** da tela redonda (um anel de uns 20 px na Waveshare).

| Deslize que começa na borda | Abre |
| --- | --- |
| De cima para baixo | Menu em sobreposição translúcida por cima do rosto (ajustes rápidos, Conectar Wi-Fi, encontros automáticos) |
| Da esquerda ou da direita | Troca de tela entre as telas irmãs: Rosto, Constelação, Relógio, Viagem pelo espaço (passos) e Eu (sobre o bichinho) |
| De baixo para cima | Reservado para uma função importante no futuro |

**Transição entre telas:** enquanto o dedo arrasta a partir da lateral, a tela atual encolhe até virar um ponto numa fileira de pontinhos de navegação. O dedo escolhe o lado; ao soltar (ou ao passar do meio do caminho), o pontinho escolhido cresce até ocupar a tela inteira. Soltar antes do meio volta para onde estava.

Na dev240, que não tem touch, os deslizes vêm do monitor serial (`borda cima`, `borda esquerda`...) até a Waveshare chegar.


## Encontros e brincadeira

- **Encontro:** automático, a qualquer distância que o rádio alcance; nada na hora. Ao pegar o aparelho depois, ele olha para cima ("conheci alguém") e a Constelação ganha uma estrela.
- **Reencontro:** sobe o contador e o laço (conhecido, amigo, melhor amigo).
- **Brincadeira:** encostar ou chegar muito perto; o rosto do amigo entra pela borda do lado do encosto. Pega-pega, espelho, dança junto, troca de lugar. Afastar no meio = tchau.
- **Bateria baixa:** encontros automáticos pausam; o encosto continua.
- **Poupar bateria:** desligar encontros automáticos no Eu; o encosto ainda registra o encontro.

## Jornada do zodíaco (09/12/2026)

Os passos do dia levam o bichinho por um mapa do céu, como um RPG que roda sozinho.

| Peça | Como funciona |
| --- | --- |
| Mapa | Roda com os 12 signos em volta da borda redonda; gira para escolher, toca para dar zoom. O centro mostra a coleção de amigos especiais |
| Mundo | Cada signo é um mundo; a constelação vira uma trilha estilo Mario World, com o bichinho andando de estrela em estrela |
| Fase comum | Cada estrela pede uma quantidade de passos, sem prazo; bateu, passa |
| Estrela final | Desafio com prazo (ex.: 200 passos em 1 hora), começado quando o dono quiser; falhar não tira nada |
| Amigo especial | Vencer a estrela final libera um encontro pronto e travado, que entra dourado nos rostos conhecidos; nunca vira skin. São 12 amigos fixos da edição (os mesmos para todo mundo), desenhados pelo Raphael na Nebulosa, um por signo, com a personalidade do signo |
| Prêmios | Cada signo: o amigo e o signo aceso na roda (a "insígnia"). Completar os 12: além do amigo de Peixes, um efeito único sobre o rosto (aura) |
| Dificuldade | Começa com centenas de passos em Áries e sobe até cerca de 10 mil em Peixes |
| Reação | Animado durante o desafio, comemora ao vencer, tranquilo ao falhar |

A roda é visualmente diferente dos rostos conhecidos (céu solto), para as duas telas não se confundirem. Sem moedas nem loja.

## Rave

Mini sintetizador de vídeo baseado no Artificial Life do VSERPI, nas cores do rosto, em faixas chapadas e onda quadrada. Abre sozinho com 4 a 8 s de batida estável ou pelo menu; também funciona sem música, como instrumento (bater no aparelho 4 vezes acerta o BPM). LFOs presos ao BPM detectado (70 a 180). Inclinar, girar, arrastar o dedo e sacudir mexem na imagem. Sai com o dedo parado 2 s (um anel enche a borda), tela para baixo ou 5 s sem batida. A passagem rosto ⇄ rave é a única coreografia fixa: o rosto se desfaz em faixas a partir do ponto entre os olhos e volta do mesmo jeito. Sem limitador de flashes: precisa de aviso de fotossensibilidade.

## Comodidades

- **Relógio ao olhar:** virar o aparelho mostra a hora por 3 s, com ele "segurando" os números. Único recurso de relógio.
- **Silencioso rápido:** de cabeça para baixo por 2 s silencia som e vibração.
- **Modo chaveiro:** escuro e sem proximidade = tela apaga; só um chacoalhão forte e proposital acorda.
- **Bateria visível:** fome quando baixa; "barriga enchendo" no carregador.
- **Atualização no ninho:** carregando com Wi-Fi salvo, ele "recebe uma transmissão do espaço" e atualiza sozinho.

## Engajamento

Surpresa (3 a 5 respostas possíveis por gesto, sorteadas com peso pela personalidade; reações raras de 1 em 50), progresso (fases e marcos) e social (Encontros). Sem notificações insistentes: ele só vibra em resposta a algo que a pessoa fez ou em marcos. Previstos para depois do lançamento: medalhas e viagem pelo espaço contada em passos (detalhes no doc de origem).

## Riscos de UX

| Risco | Cuidado |
| --- | --- |
| Toques sem querer na bolsa | Carinho exige mais de meio segundo; tela bloqueia no modo chaveiro |
| Chacoalhar no bolso | Movimento contínuo de caminhada é ignorado |
| Novidade passa em 2 semanas | Fases, atualizações no ninho e encontros |
| Pessoa sem amigos com Astral Boy | Eventos e farol nas feiras |
| Flashes do rave | Aviso na caixa e no manual |

**Para validar:** dar o toy a 5 pessoas por uma semana e anotar o que fazem sem ser ensinadas, quantas vezes por dia o pegam e o que mostram aos outros.
