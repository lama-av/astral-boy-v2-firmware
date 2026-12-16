# Relatório do firmware para o planejador (15/12/2026)

- **De:** agente de código do firmware (VS Code). **Para:** o planejador, que cuida da Bíblia e dos handoffs de UX.
- **Versão:** `2.0.0-etapa.9.9.1`, em teste, na branch local `corpo`. No GitHub, a `main` está na `2.0.0-etapa.9.5`.

## 1. Motor Nebulosa: parado por decisão do Raphael

Em 15/12 o Raphael pediu para **ignorar o motor Nebulosa por enquanto e focar na placa**. Vale sobre a autorização citada no `handoff-ux-1512-corpo.md`. Não mexi no motor, e estes itens ficam suspensos até ele liberar:

| Item do handoff do corpo | Por que depende do motor |
| --- | --- |
| 1b. Piscar desencontrado e pose `confuso` | `nebulosa/animador` e `SPECIES0` |
| 3. Pose `bocejo` | `SPECIES0` |

**Feito sem o motor (9.4, aprovado pelo Raphael na placa):**
- Cabeça para baixo: confuso com a pose `curioso`, e o rosto gira até ficar de pé. O giro em ângulo livre (1c) não usou nem o caminho A nem o B: o firmware gira uma foto da tela, a 28 quadros por segundo.
- Tonto com os números novos, tela apagada contra a mesa e Silencioso em Ajustes.
- Um acréscimo meu: a tela só apaga se o aparelho também estiver imóvel. Sem isso, ela apagaria na mão de quem olha o toy deitado na cama.

**Feito na 9.5, aprovado pelo Raphael na placa:**
- Olhar em volta, bocejo (com a pose `sono`, até existir a `bocejo`) e cantarolar, a cada 20 a 60 s.
- Levantar para ver a hora. Fica 5 s, como a borda de cima. Dois limites: braço pendurado com o toy já de pé não é percebido, e levantar devagar sem parar no caminho também mostra a hora.

## 2. O que mudou desde a 8.4

| Entrega | Estado |
| --- | --- |
| Telas Rosto, Constelação e Eu, com swipe e toque (9 e 9.1) | Aprovadas na placa |
| Relógio pela borda de cima (9.2), com dia da semana e do mês (9.3) | Em teste |
| Constelação como mapa único com câmera (9.3) | Em teste; sentido do gesto já corrigido a pedido dele |
| Reações do corpo (9.4) | Aprovadas na placa |
| Levantar para ver a hora e animações ociosas (9.5) | Aprovados na placa |

**Decisões do Raphael que mudam a Bíblia:**
- Na Constelação, o mapa segue o dedo (ver seção 3).
- Toda troca de tela é um swipe na direção do gesto. Sai o "encolhe até um pontinho".
- O relógio some em **5 s**, não em 3 s, e mostra também o dia da semana e o dia do mês.
- O Raphael vai trazer um pacote de fontes. A letra de hoje é provisória.

## 3. Câmera da Constelação: o que foi feito

Feito como no `handoff-ux-1512-camera.md`: colmeia em espiral, 7 rostos na tela, 6 direções, 250 ms freando no fim, começo no rosto ativo, toque no centro abre o card, limite de 600. Roda a cerca de 27 quadros por segundo.

**Escolhi onde o handoff não dizia. Confirmar ou corrigir:**

| Ponto | Como ficou |
| --- | --- |
| Ordem da espiral | Cada anel começa à direita do centro e gira no sentido anti-horário. O espelho no web app precisa usar a mesma ordem (`firmware/telas/mapa.cpp`) |
| Centro do mapa | O primeiro rosto guardado. O nativo ainda não é criado pelo firmware |
| Tocar num vizinho | A câmera vai até ele |
| Fim do mapa | A câmera dá uma puxadinha e volta |
| Rosto ativo | Anel amarelo, por fora da borda branca quando está no centro |
| Segurar parado na Constelação | Não abre o card, mas também não faz carinho: só o Rosto reage a carinho hoje |

**Sentido do gesto, diferente do handoff:** depois de testar na mão, o Raphael pediu para inverter. O mapa segue o dedo, como no celular: puxar para a esquerda traz o vizinho da direita. Corrigir na Bíblia e no esboço.

**Astrolábio:** não começou. Ele depende da jornada (signos, fases e passos), que ainda não existe no firmware, e está fora das telas da v2.0.

## 4. Achados na placa

- **O relógio perde a hora quando a energia é cortada.** Confirmado lendo o chip PCF85063: ele volta parado em 01/01/2000. Ela sobrevive a reinícios. A Waveshare anuncia nesta placa um conector para uma bateria recarregável só do relógio; sem ela, o toy desligado acorda sem hora até passar pelo ninho.
- **Fantasma na tela:** o Raphael ainda vê a marca do bichinho, mais forte no relógio. A marca troca para o rosto atual e continua depois de desligar e ligar. O firmware não manda nada do bichinho na tela do relógio (conferido na placa), então é retenção no vidro, temporária. Na 9.6 a imagem passeia 5 pontos para evitar. Conferido hoje: os comandos de início da tela são idênticos aos do exemplo oficial da Waveshare (402 de 402), o que descarta configuração errada. A suspeita principal é retenção de imagem no vidro. O comando `vidro` mostra um cinza liso, sem nada desenhado: se o bichinho aparecer ali, a marca está no vidro. Se for confirmado, a UX precisa evitar imagem parada por muito tempo.
- **Data dos bichinhos:** é gravada quando o bichinho entra na coleção, se o toy souber a hora. Sem hora, fica 0 e a tela não mostra idade.

- **Tempo de vida (`handoff-idade-1512.md`), feito na 9.6:** contador, gravação a cada 15 min e sono medido pelo PCF85063 (298 s dormindo, 298 s contados). O sono nos 5% foi feito na 9.9 e falta testar com a bateria. A idade por bichinho está em aberto. **Substituído na 9.10:** a idade conta o tempo real, com a bateria do relógio.
- **Dormindo, o relógio não perde a hora** (testado na USB). Se o botão PWR fizer o toy dormir em vez de cortar a energia, a hora deve se manter enquanto houver bateria. Depende do consumo dormindo, ainda não medido.

## 5. Decisões que preciso

1. **Hora sem energia:** o produto leva a bateria do relógio (espaço no case e custo), ou o toy mostra `--:--` até o próximo ninho?
2. **Coleção cheia (600):** o que acontece com um encontro novo? Já estava em aberto no handoff.
3. **Carinho na Constelação:** "segurar parado continua sendo carinho" deve fazer o rosto do centro reagir? Hoje os rostinhos são imagens paradas.
4. **Levantar para ver a hora:** o handoff do corpo diz 3 s. Deixei em 5 s, como a borda de cima. Confirma?
