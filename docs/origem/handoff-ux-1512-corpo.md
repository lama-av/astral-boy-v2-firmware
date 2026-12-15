# Handoff de UX de 15/12/2026 para o firmware: reações do corpo e animações ociosas

- **De:** UX (dona da Bíblia), repassado pelo planejador do firmware. **Para:** agente de código do VS Code.
- **Data:** 15/12/2026. **Versão base:** `2.0.0-etapa.8.4` (linha "Versão" do `HANDOFF.md` de 15/12).
- **Fonte:** Bíblia do Produto, aba UX do toy, seções "Reações do corpo" e "Animações ociosas" (texto também em `UX/biblia-ux-do-toy.md` da pasta do projeto). Decisões pedidas pelo Raphael em 15/12.
- **Afeta o firmware?** Sim: `movimento/`, `comportamento/` e o compositor. Os itens 1b, 1c e 3 também tocam o **motor Nebulosa**: poses novas no editor, piscar desencontrado no `nebulosa/animador` e giro no `nebulosa/desenho`.
- **Motor: autorizado pelo Raphael em 15/12/2026** (cartão de decisão, opção "Autorizo tudo"). Vale para o giro dos pontos no desenhador, o piscar desencontrado no animador e as poses `confuso` e `bocejo` no `SPECIES0`. O sorteio e o teste dourado não podem mudar.

Legenda: `DECIDIDO` = implementar · `PROPOSTA` = constante com nome, fácil de trocar · `EM ABERTO` = não implementar ainda.

## Mapa dos gestos do corpo

| Entrada | Gesto | Detecção (PROPOSTA, com faixa) | Faz | Substitui |
|---|---|---|---|---|
| IMU | Cabeça para baixo (ponta da gota para o chão) | Inclinação > **135°** (faixa 120°–150°; peso em Y < −0,71 g) por **1 s** (0,6–1,5 s) | **Confuso** e depois o rosto gira até ficar de pé (item 1) | `Gesto::Virou` = emburrado + silencioso após 2 s |
| IMU | Tela virada para baixo (deitado, vidro contra a mesa) | Peso em Z < −0,8 g por **2 s** (1,5–3 s) | **Apaga a tela** para economizar bateria (decidido pelo Raphael em 15/12). Ao desvirar, a tela acende de novo. Apagada, as reações não disparam | Silencioso por cabeça para baixo; a proposta da UX de silenciar com a tela para baixo |
| IMU | Chacoalhar demais | **3 trancos > 2,5 g** além do peso (2,0–3,0 g), com troca de direção, em **1,5 s** | **Tonto** por **3 a 5 s** (mais curto nos calmos); chacoalhar de novo só estica | `SACUDIR_PICOS = 7`, `SACUDIR_PICO = 2,0 g` |
| IMU | Inclinar | 20°–135° | Olha para o lado de baixo (já existe) | — |

**Silencioso:** fica sem gesto. Passa a ser o **primeiro item de Eu → Ajustes** ("Silencioso": liga e desliga o som e a vibração). Substitui o item 9 do `handoff-ux-1012.md` só nesse ponto.

Todas só valem **com a tela acesa**. No modo chaveiro, no escuro, nada dispara.

## 1. Cabeça para baixo: Confuso + giro do rosto

**1a. Detecção e estados — DECIDIDO.** Troque o `Virou` atual pelo `Confuso`. A sequência é:
1. fica 1 s de cabeça para baixo;
2. entra no Confuso por ~1 s;
3. o rosto gira até ficar de pé para quem olha, com uma sobra de mola no fim;
4. enquanto o aparelho continuar virado, o rosto fica de pé;
5. ao desvirar, ele gira de volta, já sem confusão.

**1b. Aparência do Confuso — DECIDIDO (motor autorizado em 15/12/2026).** Os olhos piscando desencontrados e a boca "hã?" pedem:
- uma pose `confuso` no editor, que o Raphael desenha e exporta;
- piscar cada olho num tempo diferente, o que é uma mudança no `nebulosa/animador`.

Até o Raphael desenhar e exportar a pose `confuso`, use `curioso` no lugar. O piscar desencontrado pode entrar já no animador.

**1c. Giro — recomendação do planejador:**
- **Ficar de pé enquanto virado — DECIDIDO, sem mexer no motor.** Um giro de 180° exato é só inverter a ordem dos pixels do quadro pronto na PSRAM. É barato e sem perda. O toque também precisa ser invertido (x → L−x, y → A−y), para o carinho e os gestos de borda continuarem certos.
- **A animação do giro (ângulo livre, ~0,4 s) — DECIDIDO: caminho A** (motor autorizado em 15/12/2026).
  - **A (recomendado):** girar os pontos antes de desenhar, com um `definir_giro()` no `Quadro`, ao lado do `definir_escala()`. Como tudo é polígono e traço, é exato e custa quase nada. O fundo é um círculo, então não muda, e o sorteio também não. A física precisa girar a gravidade junto. Mexe no `nebulosa/desenho`, então precisa de autorização.
  - **B (sem tocar no motor):** encolher até virar um ponto, trocar para 180° e crescer de volta, usando a escala que já existe.

  O B fica só como reserva, se o A derrubar o quadro abaixo de 23 por segundo.
- **Portão:** virar a Waveshare de cabeça para baixo e, em ~1 s, o rosto gira suave até ficar de pé, com sobra de mola. O teste dourado continua com 1.003 de 1.003. Desvirar faz ele voltar. Carinho e deslize de borda funcionam virados. O quadro continua entre 23 e 30 por segundo.

## 2. Tonto — DECIDIDO (números: PROPOSTA)

- Trocar o critério pelo da tabela, com troca de direção obrigatória entre os trancos.
- O LED oscilando e a vibração irregular só entram quando o LED e o DRV2605L estiverem ligados.
- **Risco:** correr com o toy no bolso pode passar de 2,5 g. A troca de direção e o limiar precisam continuar barrando isso.
- **Portão:** o `teste_movimento.cpp` continua passando caminhar 30 s e correr 30 s sem tonto, e passa a ter um caso "3 trancos de 2,6 g em 1,2 s = tonto". Na placa: chacoalhar forte dá tonto, e andar com a placa na mão não dá.

## 3. Animações ociosas — DECIDIDO

- **Lógica (DECIDIDO):** troque a "vida sozinho" de 40 a 90 s por um sorteio a cada **20 a 60 s** (PROPOSTA), com peso pela personalidade e nunca a mesma duas vezes seguidas. Nenhuma toca som nem vibra.
- **Lançamento, 3 animações:**

| Animação | Precisa de pose nova? | Mais comum em |
|---|---|---|
| Olhar em volta | Não: sacadas lentas com o animador de hoje | Curiosos |
| Bocejo e espreguiçada | Sim: pose `bocejo` no editor (autorizado em 15/12; o Raphael desenha e exporta) | Calmos; mais à noite |
| Cantarolar | Não necessariamente: o balanço da dança sem música, com olhos semicerrados e boca sorrindo (pose `feliz`) | Alegres |

  "Depois" (seguir uma estrela, cochilo curto): não implementar.
- **A v1 tinha bocejo, olhar em volta e assobio:** porte a lógica de sorteio, não os GIFs.
- **Portão:** em 5 minutos parado, aparecem pelo menos 5 animações ociosas, nunca a mesma duas vezes seguidas e sem som.

## 4. Eclipse — DECIDIDO

Cabeça para baixo e chacoalhar nunca disparam Eclipse.

## 5. Levantar o aparelho para olhar a hora — DECIDIDO (números: PROPOSTA)

Resolvido pela UX em 15/12: o "virar o aparelho mostra a hora por 3 s" da tabela de sentidos é **levantar para olhar**, como um relógio de pulso. Não é virar de cabeça para baixo.

| Entrada | Gesto | Detecção (PROPOSTA, com faixa) | Faz |
|---|---|---|---|
| IMU | Levantar para olhar | Trazer o aparelho de baixo para a frente do rosto em **menos de 1 s** (0,6–1,5 s), terminando com a tela para cima e de pé (inclinação abaixo de **45°**, faixa 30°–60°) | Mostra a hora por cima do rosto por **3 s** (2–5 s) |

- Nunca dispara de cabeça para baixo nem durante a tontura.
- **Portão:** com a placa na mão, baixar o braço e levantar para olhar mostra a hora em 8 de 10 tentativas. Andar com a placa na mão por 1 minuto mostra a hora no máximo 1 vez.
