# Changelog

Mais recente primeiro.

## 2.0.0-etapa.12 — em teste (cristais de essência astral)

- **Os ovos da jornada viraram cristais de essência astral (pedido do Raphael em 16/12/2026).** A embalagem e ninho de TPU em forma de ovo não mudam.
- **Tela nova, entre a Jornada e o Eu:** o cristal no centro se enche de luz com os passos, com um anel em volta e a fileira dos que estão na mão embaixo (até 9; os outros esperam). Tocar num da fileira traz ele para o centro.
- **Despertar:** cheio, ele flutua e espera o toque. Aí treme, racha, dá um clarão e vira o card do bichinho novo, já guardado na Constelação, com "Usar rosto".
- **Três essências:** comum (azul), rara (roxa, pede 3 vezes mais passos) e lendária (dourada, 6 vezes). Cheio o do centro, os passos enchem o próximo. Trocar não perde a carga.
- **Proposta do firmware:** em cada signo, a primeira estrela dá um comum, a do meio um raro e a última um lendário (no 12º, sem o lendário): 35 cristais, de 30 a uns 11 mil passos. O raro é o melhor de 3 sorteios e o lendário, o melhor de 8.
- **No rosto:** um aro fininho na borda acompanha o cristal, só enquanto a pessoa anda.
- Comandos: `tela cristais`, `cristal <n>`, `despertar` e `aro`.
- Testado no PC e na Waveshare pelo monitor serial: ganhar, encher, trocar, despertar dois e reiniciar. O despertar roda a 17 quadros por segundo e o rosto com o aro, a 26. **Falta:** o toque com o dedo, o aro andando de verdade e a fileira com 9, que tem alvos pequenos (uns 2,6 mm cada).

## 2.0.0-etapa.11.2 — aprovada pelo Raphael em 16/12/2026 (onde você está e signos bloqueados)

- **Onde você está:** o bichinho marca na roleta o signo atual, e o meio diz "Você está aqui".
- **Bloqueados (pedido do Raphael em 16/12/2026):** os signos que faltam aparecem apagados; no topo, ganham um cadeado, ficam cinza e dizem "Bloqueado - Você está em Áries". Tocar não entra, só dá um tranquinho. Os completos continuam abertos.
- Testado no PC e na Waveshare pelo monitor serial.

## 2.0.0-etapa.11.1 — em teste (a roda dos signos vira roleta)

- **Roleta (pedido do Raphael em 16/12/2026):** a roda gira com o dedo, continua um pouco com o embalo e para com um signo no topo. O do topo é o escolhido: maior e na cor dele. Os outros ficam cinza.
- O meio mostra o signo escolhido, as estrelas feitas e o total de passos. Tocar no escolhido ou no meio entra nele; tocar em outro traz ele para o topo.
- Comando: `girar <casas>`.
- Testado no PC com um dedo de mentira e na Waveshare pelo monitor serial. Falta girar com o dedo de verdade.

## 2.0.0-etapa.11 — em teste (Astrolábio: o mapa da jornada)

- **Tela nova, entre a Constelação e o Eu:** cada signo é uma constelação e cada estrela é uma fase. O seu bichinho anda pela trilha conforme os passos, e o caminho andado fica colorido (uma cor por elemento: fogo, terra, ar e água).
- **Roda dos 12 signos:** tocar no mapa, ou deslizar para baixo, afasta para a roda, com o total de passos no meio. Tocar num signo entra nele.
- **Contador de passos:** na Waveshare, quem conta é o próprio sensor, que continua ligado com o toy dormindo. Na dev240, um programa conta, só acordado. Só vale depois de 8 passos seguidos no mesmo ritmo.
- **Metas (proposta):** 91 fases, de 10 a 10 mil passos, 136.205 no total. O total fica guardado na placa e nada regride. Nenhum aviso, som ou luz.
- Comandos: `tela jornada`, `signo <0 a 12>`, `passos` e `passos <quantos>`.
- Testado no PC: metas, mapa, todas as fases dentro do vidro e o contador com caminhada, corrida, chacoalhada e vibração de mentira. Na Waveshare, pelo monitor serial: telas, swipes a 33 quadros por segundo, passos guardados ao reiniciar.
- **Não testado: andar de verdade.** O sensor aceitou a função de contar, mas ainda não contou nenhum passo real, nem acordado nem dormindo. Também falta o toque com o dedo.
- O MPU6050 da dev240 não respondeu neste teste (provável mau contato nos fios), então ela está sem passos.
- **Ainda não existe:** ovos e tela Nebulosa, prazo da estrela final, amigo especial e o negativo do 12º signo.

## 2.0.0-etapa.10.3 — em teste (encontro dormindo)

- **Encontro no bolso:** dormindo, o toy liga o rádio por uns 50 ms a cada 10 s para dar um "oi" e, a cada 10 min, escuta por 13 s. Um toy acordado encontra um que dorme em uns 10 s; dois dormindo, em até 10 min. Não depende de os relógios estarem iguais.
- Quem está escutando responde ao "oi" na hora, então os dois ficam sabendo.
- **Correção:** depois de um sono leve no cabo, ele podia achar que tinham acabado de ligar a energia e "comer".
- Comandos: `ronda <segundos>` encurta o tempo entre as escutas, para testar; `radio` conta os "ois" e as respostas.
- Testado no PC (500 pares dormindo: o pior caso foi 571 s) e entre as duas placas: um dormindo e um acordado; os dois dormindo, com a ronda em 30 s (a dev240 não dorme de verdade, só segue o horário do rádio). Num dos testes a Waveshare acordou antes da hora e registrou um dedo na tela; não fui eu que toquei, então **falta o Raphael confirmar o acordar com toque**.
- **Falta medir o consumo.** Pela conta, o rádio soma uns 3 mA em média ao sono. Dois toys que só passam um pelo outro, dormindo, podem não se encontrar.

## 2.0.0-etapa.10.2 — aprovada pelo Raphael em 16/12/2026 (brincadeira entre dois toys)

- **Brincadeira:** com dois toys encostados e os dois na tela do rosto, o amigo entra pela borda e eles brincam por 15 s, no mesmo tempo. São quatro: **pega-pega**, **espelho**, **dança** (só um alto-falante toca) e **troca de lugar**. Nunca repete a anterior.
- **Tchau:** afastar no meio, trocar de tela ou perder o sinal encerra nos dois, e o amigo sai pela borda. Até o fim, os dois ficam felizes. Juntos na mesa, só brincam de novo depois de 5 min ou ao afastar e encostar.
- **Correção na dev240:** com dois rostos na tela, o envio direto da PSRAM ficava sem dados e a placa reiniciava. Agora copia aos pedaços pela RAM interna, como a Waveshare.
- Comando: `brincar <0 a 3>`, em qualquer um dos dois.
- Testado no PC (combinação entre dois toys de mentira e desenho em `saida/brincadeira.png`) e entre a Waveshare e a dev240: as quatro brincadeiras, o tchau por distância e o fim juntos. Na brincadeira, a Waveshare faz de 15 a 24 quadros por segundo (28 no rosto parado) e a dev240, 31.
- **Falta:** o Raphael ver e aprovar o visual; três ou mais toys; testar dentro do case, que muda o sinal.

## 2.0.0-etapa.10.1 — em teste (primeiro encontro de verdade)

- **Correção:** um toy que ainda não sabia a hora contava um reencontro falso assim que ela era acertada.
- **Testado com duas placas** (Waveshare e dev240, lado a lado, pelo monitor serial): as duas se conheceram em poucos segundos; no dia seguinte (relógio adiantado) cada uma contou um reencontro; quando a dev240 trocou de rosto, a Waveshare ganhou outra carta; com a chavinha desligada, o rádio parou. Testes do PC passaram.
- A dev240 passou da 7.5 para a 10.1: 31 quadros por segundo e 85 KB de RAM interna livre. **O MPU6050 dela falha muito** (centenas de leituras ruins): provável mau contato nos fios.
- **Falta testar:** distância, paredes, mais de dois toys, bateria e consumo.

## 2.0.0-etapa.10 — em teste (Encontros pelo rádio, parte 1)

- **Encontro:** dois toys acordados e por perto trocam sozinhos um cartão com o DNA do rosto ativo, por ESP-NOW (rádio direto entre eles, sem rede nem internet). O outro entra como carta cinza na Constelação, que nunca vira rosto.
- **Reencontro:** conta no máximo um por dia. O laço aparece no card: Conhecido, Amigo (5 reencontros) e Melhor amigo (20).
- **Ao pegar o toy depois,** ele olha para cima e conta: curioso se conheceu alguém, feliz se reviu.
- **Ajustes:** "Encontros" virou uma chavinha, ligada de fábrica. Com fome (bateria baixa) ou dormindo, o rádio desliga.
- **Memória:** a RAM interna livre passou de 11 para 62 KB já com o rádio, com o bichinho guardado na PSRAM e faixas de desenho menores. Custo: de 30 para 28 quadros por segundo no rosto parado.
- Comandos: `encontros`, `encontrar [código]` (finge outro toy; a carta fica na Constelação) e `radio`.
- Testado no PC (cartão, reencontros, laço e coleção quase cheia) e, na Waveshare pelo monitor serial: o rádio liga e envia sem falhas, desliga e volta com a fome, a chavinha e o sono leve; encontro e reencontro fingidos. **Falta o principal: dois toys de verdade se encontrando** (só uma placa estava ligada). A dev240 compilou, mas não foi gravada. Consumo do rádio não medido.
- **Não feito:** encontro com os dois dormindo, a brincadeira ao encostar e a assinatura com a chave da família.

## 2.0.0-etapa.9.13 — aprovada pelo Raphael em 16/12/2026 (telas: Ajustes, Dados e card)

- **Ajustes:** além do silencioso (agora uma chavinha), funcionam o **volume** (5 níveis, com um som de amostra) e o **toque** (Leve, Normal ou Firme: quanto tempo de dedo parado vira carinho, 0,4, 0,6 ou 0,9 s). Ficam guardados ao desligar. Mexer no volume tira do silencioso. Encontros e Wi-Fi aparecem apagados, porque ainda não existem; a vibração saiu da lista até haver o shield.
- **Dados:** ganhou a fase (Filhote, Jovem, Adulto), os dias de vida e a raridade em cinco pontos.
- **Card da Constelação:** ganhou a data, "Nasceu 16 dez 2026" nos seus e "Desde..." nos amigos. "Elétrico" com acento.
- Comandos: `volume` e `toque`, um passo por vez.
- Testado no PC (desenho das telas e área de toque de cada ajuste) e, na Waveshare pelo monitor serial: os três ajustes mudam, volume e toque continuam depois de reiniciar, e as telas abrem. **Falta** o Raphael ver as telas, tocar nos ajustes com o dedo e ouvir os volumes. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.12 — em teste (festa dos marcos)

- Aos 7, 30 e 100 dias o bichinho faz uma festa de 6 s: feliz, balançando, com a musiquinha e estrelas em volta do rosto. Quanto maior o marco, mais estrelas; nos 100 dias a borda também se acende. No silencioso, sem som.
- Cada marco é comemorado uma vez por bichinho, com ele na tela do Rosto. Se o dia chegar com o toy dormindo ou em outra tela, a festa espera. Se passou mais de um marco, vale o maior.
- Comandos: `marco 7`, `marco 30`, `marco 100` mostram a festa; `marco limpar` esquece as que já foram feitas.
- Testado no PC e, na Waveshare pelo monitor serial: as festas pelo comando, e a de 7 dias saindo sozinha com o relógio adiantado, sem repetir depois de reiniciar. **Falta** o Raphael ver na tela. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.11 — em teste (fome, comendo, marcos no Diário)

- **Fome:** abaixo de 20% de bateria, a cara de base vira `faminto`, e volta ao normal em 25% ou ao carregar. Não é punição: o humor não cai e ele continua reagindo a tudo.
- **Comendo:** ao ligar na energia, come por 12 s. Quem liga já no cabo não come. O computador é reconhecido na hora; o carregador de parede, por um salto na tensão.
- **Diário:** os marcos de 7, 30 e 100 dias aparecem embaixo do nascimento e se enchem quando chegam. Contam dias inteiros de vida.
- Testado no PC e, na Waveshare pelo monitor serial, com bateria fingida: fome, carinho com fome, comer e voltar ao normal. **Falta testar:** com bateria de verdade, com carregador de parede (o limite do salto, 0,08 V, é uma estimativa) e os marcos na tela da placa. A dev240 compilou, mas não foi gravada.
- **Não feito:** animação especial dos marcos e o som "nham" da primeira vez do dia (`docs/ux/toy.md`).

## 2.0.0-etapa.9.10 — em teste (acordar com o dedo, idade em tempo real)

- **Correção: o toque não acordava o toy.** Dormindo fundo, o chip da tela desliga o toque junto com a imagem. Agora, fora do computador, o toy entra em sono leve: a tela fica preta, o toque continua vivo e ele volta na hora, sem reiniciar. PWR e BOOT também acordam. Contra a mesa, desvirar acende em até uns 2 s.
- **Idade em tempo real:** agora menos o nascimento, com o tempo desligado incluído. Substitui o contador da 9.6. A hora nunca volta para trás; se o relógio da placa parar, o toy retoma o último horário conhecido, guardado a cada 15 min. Comando `idade`; `hora atrasar` testa.
- **Bateria em 5%:** dorme fundo e, a cada 2 min, confere pela tensão se ligaram o carregador.
- Comandos: `leve <segundos>` testa o sono leve no computador; `leve` conta como foi o último. O comando `vida` saiu.
- `firmware/ferramentas/comandos.txt`: todos os comandos, explicados.
- Testado na Waveshare pelo monitor serial, na USB: 5 min de sono leve, 94% do tempo dormindo, nenhum alarme falso; relógio atrasado 1 dia e relógio sem energia, com o toy retomando o último horário; 5% fingido, dormiu e acordou sozinho ao ver a tensão de carga. Testes do PC passaram.
- **Falta testar:** acordar com o dedo, com o registro de quem acordou; tudo na bateria; ligar um carregador de parede nos 5%; consumo. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.9.1 — em teste (usar rosto, janela de comandos)

- "Usar rosto" volta a ir direto para o Rosto, já com o escolhido (pedido do Raphael).
- `firmware/ferramentas/comandos.bat`: janela simples para mandar comandos ao toy, sem o monitor serial do VS Code.

## 2.0.0-etapa.9.9 — em teste (bateria, sono profundo, Constelação na hora)

- **Constelação:** o bichinho que nasce entra na coleção na hora, com o rostinho pronto. Antes, só entrava quando outro tomava o lugar dele, e quem nascia e era trocado pelo BOOT se perdia.
- **Usar rosto** continua na Constelação (desfeito na 9.9.1).
- **Bateria:** leitura da tensão e da carga aproximada. Comando `bateria`; `bateria <%>` finge uma carga. A curva é a típica de uma LiPo, ainda não medida na nossa.
- **Sono profundo automático:** 1 min depois de a tela apagar, se não estiver num computador. Com 5% por 1 min, grava o tempo de vida e dorme. Só um toque (ou o PWR) acorda. Ao acordar, não toca a musiquinha.
- Se o toque não puder ser armado, ele acorda sozinho em 1 min, para nunca ficar preso num case sem botão.
- Testado no PC e na Waveshare pelo monitor serial: 4,18 V no USB, Constelação e "usar rosto". **Falta testar** com a bateria e com o dedo: dormir sozinho, acordar, e o caso dos 5%. A dev240 compilou, mas não foi gravada; ela não dorme sozinha.

## 2.0.0-etapa.9.8 — em teste (acordar com toque, shield opcional)

- **Cochilo:** só o toque acorda (decisão do Raphael). Desvirar o toy da mesa também acende. Movimento ainda adia o cochilo, mas não acorda.
- **Sono profundo de teste:** `dormir <segundos>` agora também acorda com um toque na tela. O monitor diz quem acordou.
- **Shield opcional:** ao ligar, procura o VCNL4040 e o DRV2605L e confere a identidade de cada um (0,5 ms). Comando `perifericos`. Sem shield, nada muda e o pino do LED fica em 0. Com shield, Ajustes mostra "+ shield" na versão.
- Testado na Waveshare pelo monitor serial: sem shield, diz "nenhum"; 2 min de sono profundo sem acordar sozinho. **Falta testar** acordar com o dedo, no cochilo e no sono profundo, e tudo com um shield de verdade. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.7 — substituída pela 9.8 (cochilo)

- Depois de 5 min sem toque, movimento, música ou comando, a tela fica preta e apaga. Toque ou movimento acorda; o toque que acorda não cutuca. Contra a mesa, a tela também fica preta.
- Comando `cochilo <segundos>` muda o tempo até reiniciar, para testar.
- O chip continua ligado: ainda não é o sono que economiza bateria. Isso espera a decisão de hardware (`docs/retorno-hardware-1512.md`).
- Testado na Waveshare pelo monitor serial: apagou depois de 10 s e acendeu com um comando. **Falta testar** acordar com o dedo e com movimento. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.6 — em teste (tempo de vida, imagem que passeia)

- **Tempo de vida:** o toy soma só o tempo ligado ou dormindo. Grava a cada 15 min e ao desligar pelo PWR. Comando `vida`.
- **Sono profundo, só para teste:** `dormir <segundos>`. Na Waveshare, dormiu 298 s e contou 298 s; a hora também continuou certa.
- **Fantasma:** o comando `fundo` mostra o que foi mandado para a tela. No relógio vão só a hora e a data, nada do bichinho: a marca está no vidro. Na Waveshare a imagem passeia até 5 pontos, devagar, para as bordas não ficarem paradas. Ainda não se sabe se isso basta.
- Testado no PC e na Waveshare pelo monitor serial, na USB: 31 quadros por segundo. **Falta testar:** gravar ao desligar pelo PWR, dormir e acordar na bateria, e o passeio da imagem a olho. A dev240 compilou, mas não foi gravada.
- **Não feito do `handoff-idade-1512.md`:** dormir com 5% de bateria (o firmware ainda não lê a bateria) e a idade de cada bichinho (em aberto no handoff).

## 2.0.0-etapa.9.5.1 — substituída pela 9.6 (limpeza do fantasma)

- Comando `limpar <minutos>` (30 se não disser): chiado preto e branco na tela toda e, no fim, um cinza-escuro liso até um toque. Serve para tentar tirar a marca do bichinho e para saber se ela está no vidro. O efeito ainda não foi confirmado.

## 2.0.0-etapa.9.5 — aprovada pelo Raphael em 15/12/2026 (levantar para ver a hora, animações ociosas)

- **Levantar para ver a hora:** toy abaixado por 1 s e trazido rápido para a frente do rosto = o relógio desce e some em 5 s. Só no Rosto e se o toy souber a hora. Pegar da mesa com a tela para cima não conta, nem logo depois de ficar tonto.
- **Animações ociosas:** a cada 20 a 60 s (era 40 a 90), olha em volta, boceja ou cantarola, nunca a mesma duas vezes seguidas e sem som. O peso vem da personalidade e do humor; das 21h às 6h ele boceja mais.
- Comandos: `levantar`, `ociosa`.
- Testado no PC (sensor simulado: 4 jeitos de levantar, 2 min andando sem disparar; 20 min parado, com pelo menos 7 ociosas a cada 5 min) e na Waveshare pelo monitor serial. Testado pelo Raphael: tudo funcionando. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.4 — aprovada pelo Raphael em 15/12/2026 (reações do corpo)

- **De cabeça para baixo:** depois de 1 s ele fica confuso (pose `curioso` por enquanto) e, 1 s depois, a imagem gira até ficar de pé, com uma sobra de mola. O toque gira junto. Ao desvirar, volta.
- **Tela contra a mesa:** parado por 2 s, a tela apaga e nada dispara. Desvirou, acende.
- **Tonto:** agora são 3 trancos acima de 2,5 g, para lados contrários, em 1,5 s. Dura de 3 a 5 s, e continuar sacudindo estica.
- **Silencioso:** virou o primeiro item de Eu → Ajustes e fica guardado ao desligar. Virar de cabeça para baixo não mexe mais no som.
- Comandos: `virar` (liga e desliga), `mesa` (liga e desliga), `silencioso`.
- Testado no PC (sensor simulado, incluindo caminhar e correr 30 s sem tonto) e na Waveshare pelo monitor serial: giro a 28 quadros por segundo, rosto virado a 25, Silencioso mantido depois de reiniciar. Testado na mão pelo Raphael: tudo funcionando. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9.3.1 — em teste (sentido da Constelação, hora)

- Constelação: o mapa segue o dedo, como no celular (pedido do Raphael depois de testar).
- Hora: `firmware/ferramentas/acertar-hora.bat` acerta o toy pela hora do computador. O toy avisa no monitor se o chip de relógio ficou sem energia.
- **Achado:** sem a pilha própria do relógio, a hora se perde sempre que a energia é cortada.

## 2.0.0-etapa.9.3 — substituída pela 9.3.1 (mapa da Constelação, data no relógio)

- **Constelação:** um mapa só, em colmeia, no lugar das páginas de 7. A câmera mostra o rosto do centro e os 6 vizinhos; deslizar na direção de um vizinho leva a câmera até ele. Da borda lateral, troca de tela. Toque no centro abre o card; toque num vizinho vai até ele.
- O limite passa de 300 para 600 bichinhos (a gaveta de teste continua com 300).
- **Relógio:** mostra o dia da semana e o dia do mês, e some em 5 s.
- Corrigido: no swipe, uma tela clara aparecia como um círculo sobre um retângulo preto. Na Waveshare os cantos não são mais pintados de preto.
- Comandos: `camera <0 a 5>`, `card`, `vidro` (teste do fantasma: cinza liso, chiado de 20 s e cinza de novo).
- Testado no PC e na Waveshare pelo monitor serial: câmera a uns 27 quadros por segundo, rosto a 31 (medido num bichinho). **Falta testar com o dedo.** A dev240 compilou, mas não foi gravada.
- **Em aberto:** o fantasma na tela voltou a ser visto; o relógio da placa perdeu a hora uma vez, provavelmente por ficar sem energia (ver `HANDOFF.md`).

## 2.0.0-etapa.9.2 — substituída pela 9.3 (relógio)

- Deslizar da borda de cima: a hora desce por cima do rosto e some em 3 s. Tocar ou deslizar para cima fecha antes.
- O toy guarda a hora no relógio da placa. Comando `hora` (mostra) e `hora <segundos Unix> <fuso em minutos>` (acerta); no futuro, o ninho.
- Bichinho que entra na coleção grava a data; Eu → Diário mostra há quantos dias. Os guardados antes disso continuam sem data.
- Testado no PC e na Waveshare pelo monitor serial; a hora voltou certa depois de reiniciar. **Falta testar** com o dedo e com a placa desligada da energia. A dev240 compilou, mas não foi gravada; ela não tem relógio e esquece a hora ao desligar.

## 2.0.0-etapa.9.1 — aprovada pelo Raphael em 15/12/2026 (swipe e toque no vidro)

- Toda troca de tela agora é um swipe na direção do gesto; sai o "encolhe até um pontinho" da etapa 9. A tela segue o dedo; soltou cedo, ela volta.
- Da lateral: Rosto, Constelação e Eu. De baixo, no rosto: o próximo bichinho seu. De cima: reservado para o relógio, ainda não faz nada.
- Toque: cutuca no rosto, abre o card na Constelação, "usar rosto" no card. Deslizar ou segurar no meio do rosto continua sendo carinho.
- Comandos: `swipe esquerda|direita|cima|baixo` no lugar de `borda`, `mais`, `menos` e `voltar`.
- Testado no PC (dedo simulado) e na Waveshare pelo monitor serial: cerca de 33 quadros por segundo no swipe, depois de uns 50 ms para preparar as telas. Testado com o dedo pelo Raphael: aprovado. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.9 — estrutura aprovada pelo Raphael em 15/12/2026 (telas Constelação e Eu, pelo monitor)

- Três telas em carrossel: Rosto, Constelação e Eu. A atual encolhe até um pontinho e a próxima cresce; depois de 8 s sem mexer, volta ao rosto.
- **Constelação:** 7 rostinhos por página, ligados como uma constelação; coloridos = seus, cinza = amigos, anel amarelo = o ativo. O card mostra código, arquétipo, origem e raridade.
- **Usar rosto:** o bichinho do card vira o rosto da tela; o que estava na tela é guardado antes.
- **Eu:** fundo na cor do DNA; Dados, Diário, Dono e Ajustes. Os ajustes aparecem apagados, porque ainda não funcionam.
- Letra nova feita de riscos, com acentos, no lugar da Fredoka (proposta).
- Comandos: `tela`, `borda`, `mais`, `menos`, `card`, `usar`, `voltar`.
- Testado no PC (`teste_telas`, com imagens) e na Waveshare. A dev240 compilou, mas não foi gravada.

## 2.0.0-etapa.8.4 — aprovada pelo Raphael em 15/12/2026 (registro que sumia na queda de energia)

- Corrigido: na 8.3, um registro guardado podia sumir se a placa reiniciasse no meio da gravação (4 de 80 quedas no teste pesado). Agora cada registro é um item só na memória: 166 quedas, nenhuma perda. A causa está no `HANDOFF.md`.
- `colecao tortura [vagas]`: regrava poucas vagas, o caso mais perigoso.
- Testado: PC (todos os testes) e Waveshare. A dev240 compilou, mas não foi gravada.
- Cabo puxado 3 vezes no meio da gravação: os 300 registros voltaram inteiros.
- A "trava" no reinício é só a conexão USB que cai; o toy continua vivo. Causa em aberto.

## 2.0.0-etapa.8.3 — substituída pela 8.4 (Constelação guardada na placa)

- A coleção fica numa área só dela da flash, até 300 registros. Comando `colecao`.
- Mapa da flash próprio (`partitions.csv`); o bichinho de teste guardado não se perde.
- **Pendência:** num dos reinícios do teste a placa não voltou sozinha; causa em investigação (ver `HANDOFF.md`). Falta cortar a energia de verdade.

## 2.0.0-etapa.8.2 — em teste (contratos C1 e C7)

- `contracts/`: formato do código do nativo e das sementes (C1) e do registro de 32 bytes (C7), com vetores e um conferidor em Python.
- `firmware/contratos/`: os mesmos contratos em C++, com o teste `teste_contratos`.
- Comando `nativo`: mostra o código com que a placa vai nascer, sem trocar o bichinho.
- Testado no PC e na Waveshare (mesmo código nos dois). A dev240 compilou, mas não foi gravada. A coleção ainda não é guardada na flash.

## 2.0.0-etapa.8.1 — em teste (Waveshare: velocidade, travas e bateria)

- De 14 para 23 a 30 quadros por segundo, conforme o bichinho: desenho nos dois núcleos, desenhista mais rápido (saída dos testes no PC idêntica), cache com linhas de 64 bytes e QSPI a 40 MHz.
- Corrigido: listras, barra azul, trava e reinício. O DMA da tela lê de buffers internos, não mais da PSRAM.
- Bateria: o firmware segura a trava de energia (GPIO 7). Segurar o PWR 3 s desliga.
- Envio sincronizado com o TE da tela (GPIO 18).
- O "fantasma" do bichinho na tela foi resolvido, segundo o Raphael em 15/12/2026; a causa não foi confirmada (ver `HANDOFF.md`).
- A dev240 não foi gravada com estas mudanças (compilou na 8.2).

## 2.0.0-etapa.8 — em teste (Waveshare 1.46C)

- Placa nova `placas/ws146c`: tela SPD2010 412 × 412 em QSPI, toque SPD2010, microfone, alto-falante PCM5101 e movimento QMI8658 (eixos medidos `{2, 1, -3}`). Cada placa agora mora em `firmware/placas/<placa>/placa/`; escolha com `-DPLACA=ws146c`.
- Faixas da tela escolhidas conforme a memória livre (40, 24, 16 ou 8 linhas).
- Física dos olhos em passos de até 1/60 s: a 14 quadros por segundo a pupila ficava instável e sumia.
- Testado pelo Raphael na Waveshare: rosto, cores, BOOT, toque, sacudir, inclinar e pupila. Não resolvido: 12 a 15 quadros por segundo, rasgo na tela, microfone sensível. A dev240 só foi compilada depois da mudança de pastas.

## 2.0.0-etapa.7.5 — em teste (BOOT só para bichinho novo)

- O BOOT tem uma função só: segurar 0,6 s (o tempo do carinho) faz nascer um bichinho novo. Todas as outras interações são pelo módulo de toque.
- Chamado e tonto saíram do BOOT: ficam nos comandos `chamar` e `tonto`, e tonto também sacudindo. `Comportamento::entradas` agora recebe só o toque.
- Teste no PC atualizado: passou. Compilado e gravado na dev240.

## 2.0.0-etapa.7.4 — substituída pela 7.5 (BOOT sem carinho)

- Segurar o BOOT não faz mais carinho: só o bichinho novo aos 5 s. O carinho fica só no toque. Soltar depois de segurar não vira chamado.
- Teste no PC atualizado (`teste_comportamento.cpp`): passou. Compilado e gravado na dev240.

## 2.0.0-etapa.7.3 — testada pelo Raphael (bichinho novo segurando o BOOT)

- Segurar o BOOT por 5 s, a qualquer hora, faz nascer um bichinho sorteado (antes disso é o carinho de sempre). Saiu a janela de 3 s ao ligar da 7.2.
- Compilado e gravado na dev240; memória, `nascer novo` e `nascer padrao` conferidos pelo monitor. Segurar o BOOT de verdade ainda não testado.

## 2.0.0-etapa.7.2 — substituída pela 7.3 (feature de teste: bichinho novo ao ligar)

- Ao ligar, 3 s com o rosto curioso: apertar o BOOT faz nascer um bichinho sorteado (MAC + 64 bits aleatórios do hardware), que olha para você e toca o jingle. Sem apertar, volta o último bichinho.
- O bichinho atual fica guardado na memória do chip (`nvs`); toda troca pelo `nascer` também. Comando novo `nascer padrao`; `nascer novo` usa o mesmo sorteio com o MAC.
- Liga e desliga com `TESTE_NASCER_NO_BOOT` em `main/main.cpp`; sai antes do lançamento (lá vale o nativo).
- Numeração nova da Bíblia: `PROJECT_VER` = `2.0.0-etapa.7.2` (`0.N.x` antigo = `2.0.0-etapa.N.x`).
- Compilado com o ESP-IDF v6.1 e gravado na dev240: janela, sorteio, memória depois de reiniciar e `nascer padrao` conferidos pelo monitor; 31 a 32 quadros por segundo. O aperto de verdade no BOOT ainda não foi testado.

## 2026-12-10 — Bíblia de 09/12 aplicada

- Novos: `docs/origem/handoff-biblia-0912.md` e `docs/adr/ADR-005-conta-e-procedencia.md`. Atualizados: `CLAUDE.md` (regras 8 e 9, versão nova), `README.md`, `docs/DECISOES.md`, `docs/ARQUITETURA.md`, `docs/FRONTEND.md`, `docs/ux/`, `docs/PROCESSO.md` (versão `2.0.0-etapa.N`) e `docs/ROADMAP.md` (camadas v2.0, v2.1, v2.2).
- O pacote veio montado sobre uma cópia antiga (etapa 1) e voltava o firmware e o progresso; foi guardado como chegou na branch `biblia-0912-pacote` e juntado à mão, mantendo o progresso.
- TTP223 fora do projeto: o pino 13 continua lido enquanto o módulo estiver na protoboard.

## 0.7.1 — em teste (etapa 6: as 4 poses que faltavam)

- Poses tonto, dançando, comendo e faminto, feitas na Nebulosa 0.15.0 (`SPECIES0`, só ajustes de eixos) e exportadas para `pacote_teste.h` e `bichinho_teste.h`.
- O teste dourado continua 1.003 de 1.003 iguais; os rostos não mudaram, só entraram as 4 poses.
- Sacudir ou 7 apertos no BOOT agora mostram a pose tonto (antes: assustado); dançar mostra a pose dançando (antes: feliz). Comendo e faminto ficam no comando `pose` até existir o sistema de comida.
- Compilado com o ESP-IDF v6.1 e gravado na dev240: 13 poses, 31 a 32 quadros por segundo. Ainda não vistas pelo Raphael na tela.

## 0.7.0 — parte 1 aprovada (etapa 7, parte 1: MPU6050)

- Movimento (`firmware/movimento/`): olhos que escorregam ao inclinar; sacudir = tonto; queda = susto; batidinha = cutucada; de cabeça para baixo por 2 s = emburrado e silencioso rápido (liga/desliga o som). Caminhar e correr não contam.
- MPU6050 por I2C na dev240 (SDA 14, SCL 21), lido 100 vezes por segundo no núcleo 1 (`main/sensores.cpp`). Sem o sensor, o resto funciona igual; ao ligar, a placa diz o que achou nas linhas I2C.
- Física do editor no toy (`firmware/nebulosa/fisica.*`, tradução do `stepPhysics`): olhos, boca, pupilas e bochechas soltos, presos pela moldura, batendo um no outro e amassando na batida. Sacudir solta tudo com gravidade; parado, as molas trazem de volta. Comandos `chacoalhar` (o botão do editor, funciona sem o sensor) e `gravidade` (soltos o tempo todo).
- Leituras quebradas do sensor (mau contato) são ignoradas. São quatro proteções: mediana de 3 leituras; cada leitura é feita duas vezes e só vale se as duas concordam; leitura que termina em FF (o sensor soltou a linha no meio) é recusada; o sensor só é religado depois de 10 falhas seguidas.
- As peças do rosto só se soltam chacoalhando de verdade (vai e volta: 3 viradas fortes em 1 s). Antes, inclinar rápido já desmontava o rosto.
- Tela: o quadro inteiro é desenhado na PSRAM e enviado de uma vez a 80 MHz (antes eram faixas a 40 MHz, enviadas enquanto o resto era desenhado). Isso tira o "rasgo" da imagem ao chacoalhar. Continuam 29 a 31 quadros por segundo.
- Eixos do sensor na dev240 medidos e gravados: `EIXOS_MOVIMENTO = {2, -1, 3}`.
- Chacoalhar um pouco mais sensível (0,55 g por "vai") e mais nítido: tranco 9× (era 6×), peças soltas com menos arrasto, soltas até 0,6 s depois de parar.
- Inclinar agora vale enquanto o toy estiver inclinado. Os olhos vão para o lado de baixo e ficam lá, e na física olhos, boca, pupilas e bochechas "pesam" para esse lado, presos pelas molas (`INCLINA_FISICA` = 3 em `main.cpp`). Em pé, girar para o lado vale para sempre; deitado, ele se acostuma com a posição em ~15 s. O tranco só puxa os olhos por ~0,5 s.
- Comportamento ganhou os eventos `Queda` e `Virado`, o olhar do movimento e o silencioso.
- Comandos: `movimento`, `calibrar`, `cair`, `virar`, `sacudir`.
- Teste no PC `teste_movimento.cpp`: passou.
- Compilado com o ESP-IDF v6.1 e gravado na dev240: `cair`, `virar` e o silencioso funcionam; 29 a 31 quadros por segundo. Com o MPU6050 trocado, o sensor responde (0x68, código 0x70) e lê 1 g parado; em 30 s parado, nenhum gesto falso. Ainda se perdem ~10% das leituras por mau contato no fio. Inclinar, chacoalhar e a física conferidos pelo Raphael com a mão em 09/12/2026: parte 1 aprovada.

## 0.6.0 — em teste (etapa 6, parte 1)

- Sorteio na placa (`firmware/nebulosa/sorteio.*`): o bichinho nasce do código, igual ao editor (tradução de `genome`, `phenotype` e `fxVarFor`).
- Pacote da espécie (`firmware/main/pacote_teste.h`) gerado pelo editor Nebulosa 0.14.0, pela ferramenta `ferramentas/sorteio/exportar.mjs`.
- Teste dourado no PC (`teste_sorteio.cpp`): 1.003 de 1.003 bichinhos iguais ao editor.
- Comando `nascer` (mostra, troca pelo código, sorteia um novo). O bichinho padrão continua `AB-3F9C-21E7-P`.
- Compilado com o ESP-IDF v6.1 e gravado na dev240: nasce em 5 ms, troca de bichinho na hora, 29 a 31 quadros por segundo.
- Nada congelado. Faltam (decisões do Raphael): terceiro olho, 12 amigos, congelar o G1, poses tonto/dançando/comendo/faminto.

## 0.5.0 — em teste (etapa 5)

- Ouvidos (`firmware/ouvidos/`): susto com barulho alto de repente e música com batida, da v1; novo: andamento e instante da batida.
- Sons (`firmware/sons/`): jingle, susto, carinho e a música da dança, da v1, sintetizados na hora.
- Dança no ritmo: o rosto desce na batida e inclina (`Animador::dancar`), sem perder quadros.
- Microfone (I2S 0) e alto-falante (I2S 1) na dev240; o alto-falante só liga quando tem som.
- Microfone 4 vezes mais baixo que na v1 (`>> 14`): com `>> 12` saturava nesta montagem.
- Comandos: `dancar`, `som <nome>`, `ouvidos`, `testar ouvidos`.
- Teste no PC `teste_ouvidos.cpp`: passou (palma, voz, música a 140 e a 120, próprio som); grava os sons em .wav.
- Compilado com o ESP-IDF v6.1 e gravado na dev240: 31 quadros por segundo, inclusive dançando. Palma e música de verdade ainda não testadas pelo Raphael.

## 0.4.0 — em teste (etapa 4)

- Comportamento (`firmware/comportamento/`): cutucada, carinho, chamado, tonto e barulho, cada um com sua reação; vida sozinho, saudade depois de 3 h, humor de 0 a 100.
- Sensor de toque (GPIO 13) e botão BOOT ligados aos gestos: toque rápido = cutucada, segurar = carinho; BOOT = chamado, 7 apertos em 3 s = tonto.
- Comandos no monitor: `cutucar`, `carinho`, `chamar`, `tonto`, `barulho`, `sozinho`, `estado`, `pose <nome>`, `pose auto`, `ajuda`.
- Animador ganhou `olhar_para` (o bichinho olha para um ponto por um tempo).
- Teste no PC `teste_comportamento.cpp`: passou.
- Compilado com o ESP-IDF v6.1 e gravado na dev240: todos os comandos com a reação certa, 31 quadros por segundo. Toque e BOOT de verdade ainda não testados.

## 0.3.0 — aprovada em 2026-12-09 (etapa 3)

- Aprovada pelo Raphael na placa: respira, pisca, olhar passeia, troca de pose suave pelo BOOT.


- Exportador no editor Nebulosa 0.13.0 (branch local `toy/exportador`): `firmware/main/bichinho_teste.h` com formas, poses, cores e personalidade do bichinho `AB-3F9C-21E7-P`. Formato em `firmware/nebulosa/especie.h`.
- Rosto em C++ (`firmware/nebulosa/rosto.*`): olhos, pupilas, boca, bochechas, terceiro olho, os 15 efeitos das formas e o rosto inteiro, traduzidos do editor.
- Animador (`firmware/nebulosa/animador.*`): molas, piscar, olhar que passeia, respiração, repouso das formas, troca suave de pose e de forma.
- Desenho em faixas de 40 linhas na RAM interna, com envio por DMA enquanto a próxima faixa é desenhada; 30 quadros por segundo no máximo.
- Comando `pose <nome>` no monitor serial (COM ou USB); `pose` lista as poses.
- Ferramenta `ferramentas/bichinho/exportar.mjs` e teste no PC `teste_bichinho.cpp` (15 casos contra o editor). Passou.
- Relógio do sistema a 1000 Hz (`sdkconfig.defaults`), para acertar o tempo entre quadros.
- Pilha da tarefa principal em 16 KB (com 3,5 KB a placa reiniciava a cada segundo).
- Mais rápido: cantos pretos calculados uma vez (`desenho::Cantos`), olho procedural pulado sob forma inteira, efeito tremido/ruído sem um seno por ponto, traço pula pixel já coberto.
- Botão BOOT passa para a próxima pose.
- Amplificador mudo (pinos 8, 17 e 18 presos em 0) até a etapa do som: parou o chiado.
- Compilado com o ESP-IDF v6.1 sem erros nem avisos e gravado na dev240: 30 a 31 quadros por segundo em todas as poses; `pose` funcionando pela USB.

## 0.2.0 — aprovada em 2026-12-09 (etapa 2)

- Aprovada pelo Raphael na placa: rosto igual ao print do editor, bordas lisas.

- Desenhador da Nebulosa na placa (`firmware/nebulosa/`): polígonos (nonzero), traços com cantos redondos e pontas redondas ou retas, transparência, recorte e recorte duplo, com borda lisa por cobertura analítica.
- Rosto padrão `AB-3F9C-21E7-P` gravado do editor Nebulosa 0.12.1 (`ba0fac8`) em `firmware/main/rosto_teste.h`, pela nova ferramenta `ferramentas/rosto-teste/gravar.mjs`, com print do editor em `firmware/docs/etapa2-editor-240.png`.
- Teste do desenhador no PC (`firmware/testes/pc/`): compara com uma conta exata e com o navegador, no rosto e numa cartela de traços, transparência e recortes. Passou.
- `main.cpp` desenha o rosto parado e mede quadros por segundo e tempo de desenho, conversão e envio.
- Compilado com o ESP-IDF v6.1, sem erros nem avisos, e gravado na dev240: roda sem erros, 8 quadros por segundo (desenho 83,8 ms, conversão 5,7 ms, envio 30,5 ms por quadro).
- Repositório git local criado (`main` com a etapa 1; branch `etapa-2-renderizador`).

## 0.1.0 — aprovada em 2026-12-09

- Aprovada pelo Raphael na placa: borda lisa, cores certas, imagem inteira, 10 quadros por segundo.
- Compilada pela primeira vez com o ESP-IDF v6.1 (sem erros nem avisos) e gravada na dev240.
- Monitor serial pelas duas entradas da placa (UART0 na entrada COM e USB nativa), em vez de só pela USB.

## 2026-12-09 (documentação; firmware continua 0.1.0)

- A versão do firmware passou a ficar em `PROJECT_VER` (`firmware/CMakeLists.txt`) e aparece no monitor serial ao ligar; regra de versão para agentes em `CLAUDE.md`.

- Jornada do zodíaco documentada (`docs/ux/toy.md`, `docs/DECISOES.md`, `docs/ROADMAP.md`): roda dos 12 signos, fases por passos, estrela final com prazo, amigos fixos da edição (ou badges, em aberto), aura ao completar os 12.
- Gestos de toque (carinho, seguir o dedo, cutucada que escala) em `docs/ux/toy.md` e `docs/FRONTEND.md`.
- `docs/PROCESSO.md`: tarefas, ciclo de etapa, versões, testes e repositórios. Web app em repositório separado.
- Etapa 6 ganhou dois passos antes de congelar o G1: consertar o terceiro olho e reservar os DNAs dos amigos.

## 0.1.0 — 2026-12-08 (etapa 1, em teste)

- Front-end: `docs/FRONTEND.md` (tela do toy, web app, página de Wi-Fi, página de atualização USB) e UX consolidada em `docs/ux/` (`toy.md`, `web-app.md`, `README.md` com fontes, mudanças e decisões em aberto).

- Firmware novo em ESP-IDF, sem o XiaoZhi (ADR-004, opção B).
- Etapa 1: placa `dev240` (ST7789 240 × 240, SPI 40 MHz), interface `placa.h`, quadro de teste com recorte redondo e bordas lisas por cobertura de subpixel, contador de quadros por segundo no monitor serial.
- Pinos da dev240 documentados, com o MPU6050 em SDA 14 e SCL 21.
- Documentação inicial: `README.md`, `CLAUDE.md`, `HANDOFF.md`, `docs/ARQUITETURA.md`, `docs/DECISOES.md`, `docs/ROADMAP.md`.
