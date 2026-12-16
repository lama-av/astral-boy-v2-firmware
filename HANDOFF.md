# HANDOFF — Astral Boy v2

Passagem de contexto. Atualize ao fim de cada sessão de trabalho.

**Última atualização:** 16/12/2026. Resumo para a equipe: `docs/relatorio-firmware-1612.md`

## Onde paramos

- **Versão:** `2.0.0-etapa.12`, **em teste**: cristais de essência astral (os antigos ovos). A 11.2 foi **aprovada pelo Raphael em 16/12/2026**, menos a contagem de passos andando: Astrolábio, o mapa da jornada, com contador de passos (pedido do Raphael em 16/12/2026, adiantado da v2.1). Inclui, em teste, a 10.3: encontro com os toys dormindo. A 10.2 (Encontros e brincadeira entre a Waveshare e a dev240) foi **aprovada pelo Raphael em 16/12/2026**. A 9.13 (telas Ajustes, Dados e card) foi **aprovada pelo Raphael em 16/12/2026**. Inclui, ainda em teste: festa dos marcos (9.12), fome, comendo e marcos no Diário (9.11), sono leve que acorda com o dedo e idade em tempo real (9.10), bateria (9.9), bichinho novo na Constelação na hora, acordar só com toque (9.8), detecção do shield, cochilo (9.7) e prevenção do fantasma (9.6). A 9.5 (levantar para ver a hora e animações ociosas) foi **aprovada pelo Raphael em 15/12/2026**. Na `main` do GitHub desde 16/12/2026; inclui a 9.4 (reações do corpo, **aprovada pelo Raphael em 15/12/2026**) e a `relogio` (9.2 a 9.3.1). A `main` do GitHub está na `2.0.0-etapa.9.5`, publicada em 15/12/2026 com aprovação do Raphael; da 9.5.1 em diante, só no PC.
- **Antes:** `2.0.0-etapa.8.4`, **aprovada pelo Raphael em 15/12/2026** (ver "Constelação na flash" abaixo): a coleção fica guardada na placa. Já na `main`; falta a tag.
- **Antes:** `2.0.0-etapa.8.2`, **em teste**: contratos C1 (código do nativo) e C7 (registro de 32 bytes), já na `main` (ver "Contratos" abaixo).
- **Antes:** `2.0.0-etapa.8.1`, **em teste**: a Waveshare ESP32-S3-Touch-LCD-1.46C (`placas/ws146c`) funciona: tela 412 × 412, toque, som, microfone e movimento conferidos pelo Raphael na placa em 11/12/2026. A 8.1 trouxe velocidade (23 a 30 quadros por segundo, conforme o bichinho), correção das travas, bateria e desligar pelo PWR. O "fantasma" na tela foi resolvido, segundo o Raphael em 15/12/2026 (ver "Etapa 8" abaixo).
- **Antes:** `2.0.0-etapa.7.5`, **em teste**: o BOOT só faz nascer um bichinho novo (segurar 0,6 s, o tempo do carinho); todas as outras interações são pelo módulo de toque (pedido do Raphael). Chamado e tonto saíram do BOOT (ficam nos comandos `chamar` e `tonto`, e tonto também sacudindo). A 7.4 tirou o carinho do BOOT. A 7.3 trouxe o "bichinho novo segurando o BOOT 5 s", que o Raphael testou e funcionou (nasceu o `AB-32CD-D785-A`); a 7.2 era a janela de 3 s ao ligar, que saiu. Numeração nova da Bíblia de 09/12/2026: `0.N.x` antigo = `2.0.0-etapa.N.x` (`docs/PROCESSO.md`). As tags que faltam ganham o nome novo: `v2.0.0-etapa.1`, `v2.0.0-etapa.2`, `v2.0.0-etapa.3`.
- **Bíblia de 09/12 aplicada (10/12/2026):** mudanças em `docs/origem/handoff-biblia-0912.md`, registradas em `docs/DECISOES.md` e no ADR-005 (`docs/adr/`). Escopo agora em camadas v2.0, v2.1 e v2.2 (`docs/ROADMAP.md`). O pacote da bíblia chegou montado sobre uma cópia antiga do repositório (etapa 1) e desfazia o progresso e o firmware; ele está guardado como chegou na branch local `biblia-0912-pacote` (commit `c17f32c`), e na `etapa-7-movimento` entraram só as mudanças da bíblia, juntadas com o progresso.
- **Antes:** 0.7.1 (= `2.0.0-etapa.7.1`), em teste: as 4 poses que faltavam na etapa 6 (tonto, dançando, comendo, faminto), feitas na Nebulosa 0.15.0 e exportadas. 0.7.0 (etapa 7, **parte 1: MPU6050**), **parte 1 aprovada pelo Raphael na placa em 09/12/2026**: inclinar, chacoalhar e a física conferidos com a mão; eixos calibrados. A etapa 7 só fecha com VCNL4040, DRV2605L e LED, que ainda não chegaram (ver "Etapa 7" abaixo). 0.6.0 (etapa 6, parte 1: sorteio na placa) em teste. A etapa 6 ainda não fecha: faltam as decisões do Raphael (ver "Etapa 6" abaixo). 0.5.0 e 0.4.0 em teste (falta o Raphael testar palma, música, toque e BOOT). 0.3.0, 0.2.0 e 0.1.0 aprovadas. Faltam ele juntar as branches na `main` e criar as tags `v0.1.0`, `v0.2.0` e `v0.3.0`.
- **Git:** publicado em 15/12/2026, com aprovação do Raphael, em `github.com/lama-av/astral-boy-v2-firmware` (público): a `main`, com tudo até a 2.0.0-etapa.12 (novo envio em 16/12/2026, também aprovado por ele), e as tags `v2.0.0-etapa.1`, `v2.0.0-etapa.2` e `v2.0.0-etapa.3` (etapas aprovadas). A `main` inclui etapas ainda em teste; cada uma ganha a tag quando o Raphael aprovar. As branches de etapa continuam só no PC. Novo push só com aprovação dele.
- **Repositório da Nebulosa:** exportadores na branch local `toy/exportador` (editor 0.15.0, commit `ffe7440`; 0.14.0 era `0f927a9`; 0.13.0 era `34d8b5b`), sem push. `node tools/verificar.mjs` passou.
- **Respostas do coder da Nebulosa (10/12/2026)** ao `docs/handout-para-coder-nebulosa.md`: (1) trazer `firmware/nebulosa/` para o `core/` da Nebulosa: sim, e **o Raphael autorizou em 10/12/2026, nos dois repositórios** (o firmware continua com a cópia dele até a Nebulosa ter uma tag com o `core/`; aí troca, rodando o teste dourado antes); (2) teste dourado: por enquanto fica com o editor, que guarda o arquivo dos 1.003 bichinhos e o `tools/verificar.mjs` passa a comparar com ele (o C++ lê o mesmo arquivo depois). Se o firmware exportar o `dourado_sorteio.txt` de novo, a cópia da Nebulosa precisa ser a mesma; (3) pacote em binário: ainda não, decide com o planejador do web app quando o site precisar; (4) `toy/exportador` na `main`: **publicada a pedido do Raphael em 10/12/2026** (commit `bd25ec1` na `main` da Nebulosa, enviado ao GitHub; o editor no GitHub Pages passa a ser a 0.15.0). Tags `v0.13.0`, `v0.14.0` e `v0.15.0` criadas e enviadas a pedido do Raphael em 10/12/2026; o firmware usa a Nebulosa `v0.15.0`.

### Jornada (2.0.0-etapa.11)

- **Código:** `firmware/jornada/` (signos, metas e contador por programa, C++ puro), `Pintor::astrolabio` em `telas/telas.cpp`, `main/caminhada.cpp` (junta os passos e guarda). No código a tela é `Tela::Astrolabio`; no monitor serial, `jornada`.
- **Um número só:** tudo sai do total de passos (NVS `jornada`/`passos`, gravado a cada estrela, a cada 5 min ou ao desligar). Mudar a curva ou o número de estrelas muda o lugar de quem já andou: congelar antes do lançamento.
- **Sensor:** `placa::ler_passos`. Na Waveshare, o contador do QMI8658 (`ligar_passos` em `placas/ws146c`). Os limites vieram do exemplo público do sensor, ajustados para 125 leituras por segundo: **afinar com caminhada real**, comparando os dois números do comando `passos`. No sono profundo os passos não contam.
- **Escolhas do firmware, a confirmar com a UX:** a curva, o desenho simplificado das constelações, as cores por elemento, deslizar para baixo para afastar; os signos que faltam ficam bloqueados (Raphael, 16/12/2026).
- **Roleta (11.1):** `Navegador::girar`, `largar` e `girar_ate`; o dedo é `Gestos::Modo::Roda`. O embalo está em `largar`: afinar com o dedo.

### Cristais (2.0.0-etapa.12)

- **Nome:** "ovo" da jornada agora é **cristal de essência astral**. No código, `Tela::Cristais`; para o dono, tela Nebulosa. O contrato C7 continua com o tipo 1 chamado `ovo`: é só o nome interno, o número não muda.
- **Código:** `jornada/cristais` (regras), `telas/cristal` (desenho, clarão e aro), `Pintor::cristais`, `despertar` em `main.cpp`. NVS `jornada`/`cristais`, em texto.
- **Quem nasce:** `contratos::dna_ovo` (C1, ainda PROPOSTA) com um segredo sorteado uma vez por aparelho e o número do cristal. Uma queda de energia no meio do despertar não duplica nem perde. Apagar a NVS sorteia outro segredo.
- **A confirmar com a UX:** quais estrelas dão cristal, os passos de cada um, a vantagem dos raros e a duração do despertar. Congelar antes do lançamento.

### Brincadeira (2.0.0-etapa.10.2)

- **Código:** `encontros/brincadeira.{h,cpp}` (a combinação entre os dois e a coreografia, C++ puro), `telas/bolha` (cola o rosto do amigo), `preparar_amigo` e `atuar` em `main.cpp`. O motor não mudou.
- **Quem conduz:** o aparelho de menor id. Ele escolhe a brincadeira e marca o tempo; o outro segue. Recado provisório de 12 bytes (`AB+`), sem assinatura, como o cartão.
- **Sinal medido (dBm):** lado a lado na mesa, -26 a -32; mais perto ou com a mão, chegou a -15; afastados, abaixo de -50. Começa acima de -38 e dá tchau abaixo de -50 (`PERTO` e `LONGE`). Rever no case.
- **Limite:** o rádio não diz de que lado está o outro. Quem conduz vê o amigo à direita, e o outro, à esquerda. Nada sente o encosto de verdade.
- **Escolhas do firmware, a confirmar com a UX:** 15 s, descanso de 5 min, a ordem e os movimentos, e o amigo em cores (a carta dele continua cinza).

### Encontros (2.0.0-etapa.10.1)

- **Código:** `firmware/encontros/` (a regra, C++ puro), `main/radio.cpp` (ESP-NOW, canal 1), `constelacao::encontrar` e `cuidar_dos_encontros`/`contar_novidade` em `main.cpp`. O dia em que cada rosto foi visto fica em NVS `encontros`/`vistos`, os últimos 64.
- **Formato provisório, até chegar o C5:** 12 bytes: `AB*`, versão 1, tipo, linha, pacote, arquétipo e DNA. A origem sai do MAC do rádio. **Sem assinatura:** qualquer aparelho pode fingir um cartão. Não lançar assim.
- **Escolhas do firmware, a confirmar com a UX:** cartão a cada 2 s; um reencontro por dia; laço com 5 e 20; 50 vagas reservadas para os seus bichinhos (os encontros param em 550, e o que fazer com a coleção cheia continua em aberto).
- **Dormindo (10.3):** `encontros/ronda.h`. Um "oi" a cada 10 s (bit alto do tipo = pede resposta, e `radio.cpp` responde direto da tarefa do Wi-Fi) e uma escuta de 13 s a cada 600 s. A escuta é o que mais gasta: medir na bateria e ajustar `Ronda::cada`.
- **Memória:** o rádio e a cena são reservados primeiro; as faixas do desenho usam o maior tamanho que ainda deixe 48 KB. Mudou o `sdkconfig.defaults`: quem já tem um `sdkconfig` gerado precisa apagá-lo para valer.
- **Testar com duas placas:** ligue as duas, mande `radio` nas duas e espere "Encontro: ...".

### Telas: Ajustes, Dados e card (2.0.0-etapa.9.13)

- **Código:** `telas::Sobre` leva à tela Eu o que não é do bichinho; `telas::ajuste_em` diz qual ajuste foi tocado; `mudar_ajuste` e `aplicar_ajustes` em `main.cpp`. NVS `ajustes`: `silencioso`, `volume` (1 a 5), `toque` (0 a 2).
- **Escolhas do firmware, a confirmar com a UX:** os 5 volumes, os 3 tempos do toque, mexer no volume tirar do silencioso e o desenho dos controles.
- **Falta nas telas:** QR e apelido do dono (esperam o contrato C4), pais (esperam o cruzamento), vibração (espera o shield), encontros, Wi-Fi e créditos.

### Festa dos marcos (2.0.0-etapa.9.12)

- **Código:** `telas/festa.{h,cpp}` desenha por cima do quadro pronto (o motor não mudou); `Evento::Marco`; `ver_marco` em `main.cpp`. As festas feitas ficam em NVS `festas`/`feitas`, os últimos 32 bichinhos.
- **Escolhas do firmware, a confirmar com a UX:** o visual das estrelas, os 6 s e o brilho na borda só nos 100 dias. O terceiro olho dos lendários (`docs/ux/toy.md`) não foi feito: depende do motor.

### Energia no rosto e marcos (2.0.0-etapa.9.11)

- **Código:** `bateria::Conta::carregando` e `com_fome` (`main/bateria_conta.h`), `Comportamento::fome` e `Evento::Plugou`, `Pintor::eu` (`marcos_dias`). Só usa poses que já existiam; o motor não mudou.
- **Escolhas do firmware, a confirmar com a UX:** fome entre 20% e 25%; comer 12 s só ao ligar na energia, e não o tempo todo no cabo; com fome ele não faz as animações ociosas.
- **Limite:** carregador de parede com a bateria cheia quase não mexe na tensão, e pode não ser percebido.
- **Testar sem bateria:** `bateria 15` (fome) e `bateria -1` (come e volta ao normal).

### Sono leve e idade em tempo real (2.0.0-etapa.9.10)

- **O toque não acorda do sono profundo** (dedo do Raphael, 15/12/2026): o SPD2010 para quando a imagem desliga (0x28). Com a tela ligada, preta e sem luz, ele continua avisando no GPIO 4.
- **Cochilo fora do computador:** `placa::cochilar`, sono leve (`esp_light_sleep_start`), 1 min depois de a tela apagar. O touch avisa sem dedo umas 2 vezes por segundo: o chip lê e volta a dormir. Dormiu 95% do tempo no teste; **consumo não medido**.
- **USB no sono leve:** precisa sair do cabo por inteiro (`soltar_usb`) e recomeçar do zero ao acordar (`luz`). Sem isso, o Windows não percebe e a placa só volta tirando o cabo.
- **Microfone e movimento** esperam durante o sono (`uso_mic`, `uso_mov`), para ninguém usar o I2C ou o som no meio.
- **5%:** sono profundo com a tela desligada de vez. Acorda no PWR; a cada `CONFERE_S` (120 s) lê a tensão sem acender nada, e um salto quer dizer carregador (`bateria::voltou`).
- **Idade:** `main/hora_conta.h` (testada no PC), `hora.cpp`. Último horário conhecido em NVS `hora`/`ultima`, a cada 15 min (o handoff propunha 1 h; a faixa dele permite), ao desligar pelo PWR e antes do sono profundo. O contador `vida` da 9.6 saiu.
- **Limite:** se o relógio da placa parar, a idade pode recuar até 15 min, o tempo desde a última gravação.
- **Escolhas do firmware, a confirmar:** acertar a hora à mão pode voltar no tempo (para corrigir uma hora errada); o Diário ainda mostra dias de calendário.
- **Comandos:** `idade`, `hora atrasar`, `leve <s>`, `leve`.

### Bateria e sono profundo (2.0.0-etapa.9.9)

> O sono descrito aqui mudou na 9.10.

- **Decisão da equipe (15/12/2026):** o toy terá bateria. O shield segue em aberto.
- **Código:** `main/bateria_conta.h` (curva e regra dos 5%, testadas no PC), `placa::bateria_volts` (GPIO 8, divisor por 3, do exemplo da Waveshare), `DORME_S` em `main.cpp`.
- **Limites:** o firmware reconhece um computador no USB, não um carregador de parede. Não achamos um pino que avise do carregador; a 9.10 usa a tensão.
- **Comandos sem o VS Code:** `firmware/ferramentas/comandos.bat`.
- **Constelação:** `entrar_na_constelacao()` guarda, ativa e faz o rostinho ao nascer.
- **Falta:** testar com bateria e dedo; medir consumo e a curva da nossa bateria; fome com bateria baixa e "comendo" ao carregar (`docs/ux/toy.md`).

### Cochilo e hardware em aberto (2.0.0-etapa.9.7)

- **Decisão do Raphael (15/12/2026):** dormir em vez de desligar, porque o case não tem botão. A bateria foi confirmada depois (9.9); o shield pode sair. Perguntas para a equipe em `docs/retorno-hardware-1512.md`.
- **Código:** `cochila_s` e `MEXEU_G` em `main.cpp`. O segurar do PWR continua cortando a energia na placa sem case.
- **Toque e tela são o mesmo chip (SPD2010), medido na placa:** apagar a tela gera um aviso do touch que fica preso em 0 no GPIO 4 até alguém ler; preso, ele impediria de acordar. `placa::dormir` lê até sossegar, e mantém os resistores do pino ligados no sono (sem eles, acordou sozinho). A tela só desliga a imagem (0x28); com 0x10 ainda não sabemos se o toque continua vivo.
- **Shield (9.8):** `placa::shield()` e `perifericos`. Só detecta; os drivers de luz, vibração e LED esperam a peça.
- **Mapa de endereços I2C, para a Eletrônica:** 0x20 expansor, 0x51 relógio, 0x53 toque, 0x6B movimento. Nenhum bate com 0x60 ou 0x5A.

### Levantar e ociosas (2.0.0-etapa.9.5)

- **Levantar:** `Gesto::Levantou` em `movimento/`, constantes `ABAIXADO_*`, `OLHANDO_*` e `LEVANTAR_TEMPO`. O monitor mostra `levantou em X s` a cada vez, para calibrar. Limites: braço pendurado com o toy já de pé não é percebido (o peso não muda de lado); levantar devagar, sem parar no caminho, também mostra a hora.
- **Ociosas:** `Comportamento::ociosa`. Bocejo usa a pose `sono` até existir a `bocejo`; cantarolar usa `feliz` com o balanço da dança. Nada do motor mudou.

### Reações do corpo (2.0.0-etapa.9.4)

- **Fonte:** `docs/origem/handoff-ux-1512-corpo.md`, só o que não mexe no motor. Vale sobre a "Etapa 7" abaixo no sacudir, no virar e no silencioso.
- **Detecção:** `movimento/`, com as constantes `SACUDIR_*`, `VIRADO_*` e `BRUCO_*`. Para apagar na mesa, o aparelho precisa estar imóvel (`BRUCO_QUIETO`), para não apagar na mão de quem o olha deitado.
- **Imagem de pé:** em `main.cpp`, `de_ponta` inverte a ordem dos pixels do quadro pronto, o toque e as forças da física. A animação (`meia_volta`) gira uma foto da tela com `telas::girar`; o motor não muda. Virado, o rosto cai de 30 para 25 quadros por segundo.
- **Tela apagada:** só desliga a luz (`placa::luz`) e para de desenhar. O chip continua ligado; a economia de bateria não foi medida.
- **Silencioso:** NVS `ajustes`/`silencioso`. Vale para todos os bichinhos.
- **Falta:** pose `confuso` e piscar desencontrado (motor parado).

### Mapa da Constelação (2.0.0-etapa.9.3)

- **Motor Nebulosa parado** por decisão do Raphael (15/12/2026): foco na placa. Suspende a parte do motor do `docs/origem/handoff-ux-1512-corpo.md`. Relatório para o planejador, com as perguntas em aberto: `docs/relatorio-firmware-1512.md`.
- **Código:** `telas/mapa.{h,cpp}` (espiral e direções), `Navegador::mover/camera`, `Pintor::constelacao` e `card`. `Gestos::Modo::Mapa` separa a borda lateral (troca de tela) do resto (câmera). Os rostinhos são feitos em 136 px e encolhidos ao colar, nos dois núcleos.
- **Comandos (valem sobre os das seções seguintes):** `tela ...`, `swipe ...`, `camera <0 a 5>` (0 = direita, anti-horário), `card`, `usar`, `hora`, `vidro`.
- **Cantos:** `placa::VIDRO_REDONDO` diz se o firmware pinta os cantos de preto (só na dev240).
- **Fantasma, reaberto:** o Raphael ainda o vê, mais no relógio. Descartado: os comandos de início da tela são iguais aos do exemplo oficial da Waveshare (402 de 402). Suspeita: retenção no vidro. O Raphael diz que aparece em tons escuros e parece queimado. Em 15/12/2026 ele contou que a marca trocou para o rosto atual e continua depois de desligar e ligar. Conferido com `fundo`: na tela do relógio o firmware manda só a hora e a data, então a marca está no vidro e é temporária. Prevenção na 9.6: a imagem passeia (`placa::deslocar`). Se não bastar: apagar a tela sem uso (decisão do Raphael) e comparar com outra unidade.
- **Hora:** sobrevive a reinício, mas não a corte de energia: o PCF85063 volta parado em 01/01/2000 (lido na placa em 15/12/2026). A placa tem um conector para uma bateria recarregável só do relógio. Enquanto isso: `firmware/ferramentas/acertar-hora.bat`.
- **Sentido:** na Constelação a câmera vai para o lado contrário ao do dedo (o mapa segue o dedo). Difere do handoff de UX, por decisão do Raphael.

### Relógio (2.0.0-etapa.9.2)

- **Código:** `main/hora.{h,cpp}` (hora, fuso, dias), `placa::ler_hora/acertar_hora` (PCF85063 na Waveshare, sempre em UTC; a dev240 não tem), `Pintor::relogio`. A tela Relógio fica fora do carrossel.
- **Data no registro C7:** é gravada quando o bichinho entra na coleção, não quando nasce pelo BOOT. Os guardados antes ficam com data 0 e sem idade.
- **Falta:** testar com o dedo e sem energia; levantar o aparelho para ver a hora (`handoff-ux-1512-corpo.md`); acertar sozinha no ninho.

### Swipe e toque (2.0.0-etapa.9.1)

- **Vale sobre a seção seguinte:** a troca por pontinho e os comandos `borda`, `mais`, `menos` e `voltar` saíram. Comandos agora: `tela ...`, `swipe esquerda|direita|cima|baixo`, `card <1 a 7>`, `usar`.
- **Onde está:** `firmware/telas/navegador.{h,cpp}` (gestos, navegação e o deslizar, em C++ puro, testados no PC); `dedo()` e `desenhar_lugar()` em `main.cpp`. `placa::toque(x, y)` agora diz a posição; a dev240 diz sempre o meio.
- **Como desliza:** a tela atual e a próxima viram duas fotos na PSRAM e o swipe só desliza as fotos. O rosto fica congelado durante o swipe.
- **Testado com o dedo pelo Raphael:** aprovado. A faixa de borda (55 px de 412) ainda precisa ser conferida dentro do case.
- **Combinado:** o Raphael vai trazer um pacote de fontes; a qualidade visual fica para depois.

### Telas (2.0.0-etapa.9)

- **Código:** `firmware/telas/` (C++ puro): `papel` (formas e letra), `telas` (Navegador = qual tela, zoom e 8 s; Pintor = Constelação, card e Eu). O motor Nebulosa não mudou. `main.cpp` só liga as telas e os comandos.
- **Comandos:** `tela rosto|constelacao|eu`, `borda direita|esquerda`, `mais`, `menos`, `card <1 a 7>`, `usar`, `voltar`, `tela fica` (não volta sozinha), `tela teste` (mostra os 300 de mentira do `colecao teste`).
- **Desempenho na Waveshare:** Constelação e Eu só redesenham quando algo muda. A troca roda a uns 20 quadros por segundo; cada rostinho leva até 40 ms, um por quadro. Memória das telas na PSRAM; RAM interna livre ao ligar: 13 KB.
- **Testado (15/12/2026):** PC (navegação, nada sai do vidro, imagem em `testes/pc/saida/telas.png`); na placa, todas as telas, a volta em 8 s e a troca de rosto nos dois sentidos, pelo monitor. **Falta o Raphael olhar a tela.** A dev240 compila, não foi gravada.
- **Falta:** gestos no vidro (a interface `placa.h` ainda não dá a posição do dedo; feito na 9.1), relógio e idade (feitos na 9.2), pais, QR e registro do dono, ajustes funcionando, rolar a lista pela borda.
- **Propostas a aprovar:** 7 por página; letra de riscos no lugar da Fredoka; "Usar rosto" guarda antes o bichinho da tela.

### Constelação na flash (2.0.0-etapa.8.4)

- **O que faz:** guarda até 300 registros C7 (`MAX_REGISTROS`, proposta: o limite está em aberto). Lógica em `firmware/colecao/` (C++ puro); gravação em `main/constelacao.cpp`, num NVS só dela (partição `colecao`, 128 KB, `partitions.csv`). Cada registro é um texto (hexadecimal), **não um blob**: o blob perde registros (ver "Registro perdido"). O ativo é guardado à parte, para a troca ser uma gravação só.
- **Se a memória vier estranha,** o toy avisa no monitor e segue sem a coleção; ele nunca apaga sozinho. Registro que este firmware não entende fica como está.
- **Comandos:** `colecao`, `colecao lista`, `colecao guardar` (o bichinho da tela), `colecao ativar <n>` (ainda não muda o rosto). Teste, em gaveta separada: `colecao teste`, `conferir`, `tortura`, `limpar`.
- **Limites de hoje:** os bichinhos do BOOT não entram sozinhos; a data fica 0, porque o toy ainda não sabe a hora; o nativo ainda não é criado.
- **Testado (15/12/2026):** no PC, 80 quedas simuladas. Na Waveshare, 300 registros gravados em 0,5 s e carga da coleção vazia em 34 ms; com a 8.4, 166 reinícios no meio da gravação sem perder nem misturar registro. As duas placas compilam; a dev240 não foi gravada.
- **Registro perdido (corrigido na 8.4):** com blobs (8.3), 4 de 80 reinícios no meio da gravação, regravando 3 vagas sem pausa, sumiram com um registro bom. Causa: o blob são duas gravações (dados e índice); se cai entre elas e a versão anterior está na mesma página, o NVS do ESP-IDF v6.1 apaga a versão boa ao ligar (`Page::mLoadEntryTable`, "check that last item is not duplicate"). Regra: **não guardar em blob nada que não possa sumir.** O firmware ainda lê registros em blob da 8.3.
- **USB que cai (não é trava do toy):** em 2 ocasiões (reinício 28 e, na 8.4, reinício 166), sempre reiniciando pelo USB no meio da gravação, o monitor parou em "Disabling RNG early entropy source..." e a COM11 parou de responder; a primeira só voltou tirando o cabo. Na segunda vez o Raphael viu o bichinho vivo na tela: só o USB cai. Causa no USB em aberto; só atrapalha os testes. Sem gravação, 60 de 60 reinícios voltaram.
- **Corte de energia de verdade (15/12/2026):** cabo puxado pelo Raphael 3 vezes no meio da `tortura 3`; nas 3 voltaram os 300 registros inteiros, sem misturar nem voltar no tempo, e a coleção real intacta.
- **RAM interna livre:** 62 KB com tudo ligado na Waveshare, rádio incluído (2.0.0-etapa.10; antes, 11 a 16 KB).

### Contratos C1 e C7 (2.0.0-etapa.8.2)

- **Origem:** `docs/origem/handoff-contratos-1012.md`, item 1 da ordem de trabalho. Formatos e vetores em `contracts/`; código em `firmware/contratos/` (C++ puro).
- **C1:** DNA do nativo e id do aparelho. A semente do ovo (proposta, v2.1) está programada e testada, mas nada a usa. Comando novo `nativo`: mostra o MAC e o código da placa em PETG e em resina, sem trocar o bichinho.
- **C7:** grava e lê o registro de 32 bytes; recusa formato, tipo ou linha desconhecidos e reservados diferentes de 0. **Ainda não grava nada na flash:** isso é o próximo item.
- **Testado (15/12/2026):** os 11 vetores batem em Python (`contracts/conferir.py`) e em C++ (`teste_contratos`); todos os testes do PC passaram. Na Waveshare, o `nativo` deu o mesmo código que a conta no PC. 4 minutos ligada, com 5 nascimentos, sem erro de envio nem reinício, média de 26 quadros por segundo. A dev240 compilou, mas não foi gravada.
- **Falta para o C1:** a `tentativa` no eFuse e a lista `reservados[]` no pacote (propostas do handoff; a tentativa vale 0 por enquanto).
- **Para o planejador:** o handoff diz que o início do FNV é o mesmo do `sortear_codigo()`, mas lá o número tinha um dígito a menos. Vale o do contrato; o `sortear_codigo()` (só teste) agora usa a conta do contrato.
- **Próximo:** depois das telas (etapa 9), a fila do ninho sem Wi-Fi (item 4). As mudanças de docs do `docs/origem/handoff-ux-1012.md` foram aplicadas na etapa 9.

### Etapa 8 (2.0.0-etapa.8): port para a Waveshare 1.46C

- **Branch:** `etapa-8-waveshare`. Commits `0aebd5d` (tela), `5140f36` (toque, som, movimento), `7a327d8` (eixos), `a6d6890` (física da pupila).
- **Placas em pastas:** cada placa mora em `firmware/placas/<placa>/placa/` (componente `placa`). A dev240 é a padrão.
- **Compilar e gravar a Waveshare** (porta COM11):  
  `idf.py -B build-ws146c "-DPLACA=ws146c" "-DSDKCONFIG=sdkconfig.ws146c" -p COM11 build flash`  
  A dev240 segue com `idf.py -p COM8 build flash`.
- **Hardware conferido (pinos do wiki da 1.46B, a página da 1.46C não existe):** tela SPD2010 em QSPI a 40 MHz, TE no GPIO 18 (64 pulsos por segundo); trava da bateria (SYS_EN) no GPIO 7 e botão PWR no GPIO 6 (apertado = 0); reset da tela e do toque pelo expansor TCA9554 (0x20); toque SPD2010 (0x53); movimento QMI8658 (0x6B), eixos `{2, 1, -3}`; microfone no canal DIREITO, `DESLOCAMENTO_MIC = 11`; alto-falante pelo PCM5101.
- **Firmware de fábrica guardado:** `E:\CODE\AI PROJECTS\backups\ws146c-fabrica-a0f262e390e8.bin` (16 MB, fora do repositório).
- **Física da pupila:** com quadros lentos, a mola da pupila ficava instável e ela sumia. Agora a física anda em passos de até 1/60 s (`main/main.cpp`); vale nas duas placas. O motor não foi mexido.
- **Testado pelo Raphael na placa (11/12/2026):** bichinho centralizado com as cores certas; BOOT faz bichinho novo; toque, sacudir e inclinar funcionam; pupila estável depois da correção. A tela ficou esbranquiçada com sombra uma vez e voltou ao reiniciar.
- **Velocidade (8.1):** os dois núcleos dividem as faixas (`desenhar_faixas` em `main/main.cpp`) e o desenhista (`nebulosa/desenho.cpp`, com autorização do Raphael em 11/12/2026) ficou mais rápido; a saída dos testes no PC é idêntica à de antes. Cache de dados com linhas de 64 bytes (`sdkconfig.defaults`; um `sdkconfig` que já existe não pega isso sozinho).
- **Envio para a tela (8.1):** o DMA não lê mais da PSRAM ("DMA TX underflow": listras, barra azul, trava e reinício). A tarefa `tela` copia o quadro para dois buffers internos de 10 linhas e começa cada quadro no pulso TE. Antes de sortear e de gravar na flash, o toy espera o envio acabar.
- **Bateria (8.1):** o firmware segura o GPIO 7 ao ligar; segurar o PWR 3 s desliga (na USB só a tela apaga).
- **Testado (8.1):** pelo Raphael: pupila, ligar e desligar na bateria. Pelo monitor: 4 minutos com 5 bichinhos novos, sem erro nem reinício (antes do TE, do PWR e da bateria; repetido na 8.2 com tudo junto, também sem erro).
- **Fantasma, resolvido (Raphael, 15/12/2026):** a causa não foi confirmada, então, se voltar, comece por aqui. O Raphael via um fantasma do próprio bichinho, com qualquer bichinho, e reiniciar não tira. Nas primeiras versões da etapa 8 ele só viu algo parecido uma vez, e reiniciar resolveu. Já tentado **sem resolver**: tela preta antes da luz, tela dormindo antes de desligar (`4250a5a`) e envio no pulso TE (`a242f6e`; o título desse commit diz "sem rasgo nem fantasma", mas o teste dele mostrou que o fantasma continua). Hipóteses não testadas: retenção de imagem no LCD, configuração inicial da tela (o driver é genérico, o da 1.46C pode ser outro), tensão baixa na bateria. Se voltar: gravar `a6d6890` (14 quadros por segundo) e comparar, só na USB e depois na bateria.
- **Falta:** microfone um pouco sensível (confunde barulho com voz e música); o toque dá um erro inofensivo na primeira leitura; medir o ruído do toque perto da borda do case (portão do ROADMAP); conferir mesmo DNA e mesma pose nas duas telas lado a lado; regravar a dev240 depois da mudança de pastas (só compilada).

### Feature de teste (2.0.0-etapa.7.5): o BOOT só faz bichinho novo

- **O que faz (7.5):** o BOOT só serve para isto. Segurar 0,6 s, a qualquer hora (`SEGURAR_NASCER` = `Comportamento::SEGURAR`, o tempo do carinho), faz nascer um bichinho sorteado com o mesmo arquétipo e edição, que olha para você ("chamado") e toca o jingle. Depois de nascer, espera soltar. O comportamento não conhece mais o BOOT (`entradas(toque, agora)`); apertar rápido não faz nada. Na 7.3/7.4 era segurar 5 s. (Na 7.2 era uma janela de 3 s ao ligar; o Raphael testou e funcionou, nasceu o `AB-3CA7-D1D0-Q`, mas pediu o gesto de segurar.)
- **Memória:** o bichinho atual (código, arquétipo e edição) fica guardado na área `nvs` do chip (gaveta `teste`). Ao ligar, volta o último; na primeira vez, o padrão `AB-3F9C-21E7-P`. Toda troca pelo `nascer` também fica guardada. `nascer padrao` volta ao padrão.
- **Sorteio:** o código sai de um hash (FNV-1a de 64 bits) do MAC do chip mais 64 bits aleatórios do hardware, como a Bíblia manda para os ovos (o MAC em toda semente). O `nascer novo` usa o mesmo sorteio.
- **Para tirar:** `TESTE_NASCER_NO_BOOT = false` em `main/main.cpp`. No lançamento sai, porque o bichinho de cada toy é o nativo (`hash(MAC + edição)`).
- **Testado (10/12/2026):** compilado com o ESP-IDF v6.1 e gravado na dev240 (`2.0.0-etapa.7.3`). Pelo monitor: o bichinho guardado volta ao ligar, `nascer novo` e `nascer padrao` funcionam, 30 a 31 quadros por segundo. A placa ficou com o bichinho do Raphael (`AB-3CA7-D1D0-Q`).
- **Testado pelo Raphael:** segurar 5 s na 7.3 fez nascer o `AB-32CD-D785-A`. **7.5:** teste no PC passou (chamado e tonto sem o BOOT); compilada e gravada, liga com o bichinho dele (`AB-3B29-ADF5-M`); `chamar` e `tonto` pelo monitor funcionam. **Não testado:** segurar o BOOT 0,6 s com a mão. Os testes no PC não cobrem o `main.cpp`, por isso não foram rodados de novo.

### Etapa 7 (0.7.0), parte 1 aprovada: movimento (MPU6050)

- **O que faz:** `firmware/movimento/` (C++ puro) transforma o acelerômetro em olhar e gestos. Tranco = os olhos ficam para trás por ~0,5 s. Inclinar = os olhos vão para o lado de baixo e **ficam** enquanto estiver inclinado (em pé, o normal é sempre em pé; deitado, ele se acostuma com a posição em ~15 s). Sacudir (7 picos acima de 2 g em 1,5 s) = tonto. Queda livre (80 ms quase sem peso) = assustado. Batidinha curta e isolada = cutucada. De cabeça para baixo por 2 s = emburrado (pose bravo, olhos de lado) e liga/desliga o **silencioso** (reage sem som). Caminhar e correr não viram gesto.
- **Na placa:** `placa::iniciar_movimento()` e `placa::ler_movimento()` (I2C, SDA 14, SCL 21, endereço 0x68 ou 0x69, ±8 g, ±500 graus/s, 100 leituras por segundo). A tarefa `main/sensores.cpp` roda no núcleo 1. Se o sensor não responde, o resto funciona igual.
- **Física do editor:** `nebulosa/fisica.*` traduz o `stepPhysics` do editor (corpos soltos presos pela moldura, pupilas rolando, bochechas deslizando na borda). Forças do acelerômetro: gravidade = peso; tranco = (leitura - peso) × `GANHO_TRANCO` (9, em `main.cpp`). Soltas, as peças têm menos arrasto que no editor (`Fisica::ARRASTO_SOLTO` 0,35 contra 0,8; pupila 0,6; bochecha 0,35), para o chacoalhar ficar mais nítido. Solta só **chacoalhando de verdade**: vai e volta forte, ou seja, 3 viradas de sentido acima de 0,55 g num eixo, cada uma até 0,35 s depois da outra, em 1 s (`Movimento::chacoalhando`). Continua solta 0,6 s depois de parar, e fica solta sempre com o comando `gravidade`. Inclinar, mesmo rápido, e um empurrão só não soltam. Preso, a inclinação faz o rosto "pesar" para o lado de baixo (`INCLINA_FISICA` = 3: 1 g de inclinação = ~30 de 412). `chacoalhar` sacode de mentira, igual ao botão do editor. Sem física ativa, o desenho é idêntico ao de antes (testes de pixel passam). Na placa: 29 a 31 quadros por segundo com a física.
- **Tela sem rasgo:** antes, cada faixa ia para a tela enquanto a próxima era desenhada, e por ~25 ms a tela mostrava meio quadro novo e meio velho. Chacoalhando, isso aparecia como rasgo. Agora o quadro inteiro é desenhado num de dois quadros na PSRAM (115 KB cada, `psram_dma_direct`) e vai de uma vez, enquanto o próximo é desenhado no outro. O SPI subiu de 40 para 80 MHz (o quadro vai em ~12 ms). Continuam 29 a 31 quadros por segundo. Sem o pino TE da tela não dá para sincronizar 100%. Se a imagem sair com defeito a 80 MHz, voltar `VELOCIDADE_SPI_HZ` para 40 MHz.
- **Eixos:** `placa::EIXOS_MOVIMENTO` = `{2, -1, 3}`, medido em 09/12/2026: em pé o sensor lê x = -0,96 g, deitado com a tela para cima lê z = +0,94 g. Se o sensor mudar de posição na montagem, medir de novo. O comando `calibrar` descobre como o sensor está montado (em pé, depois deitado com a tela para cima) e mostra a linha para gravar em `placa.h`.
- **Comandos:** `movimento` (números do sensor a cada 0,5 s), `calibrar`, `cair`, `virar`, `sacudir`.
- **Testado:** teste no PC `teste_movimento.cpp` passou (parado, inclinar, caminhar 30 s, correr 30 s, sacudir, batidinha, queda, virar, calibrar, comportamento). Compilado com o ESP-IDF v6.1 e gravado na dev240: `cair` e `virar` dão a reação certa e o silencioso funciona; 29 a 31 quadros por segundo.
- **Sensor trocado (09/12/2026):** o módulo antigo tinha curto entre VCC e GND e foi trocado. O novo responde (0x68, código 0x70) e lê 1 g. As leituras ruins que sobram chegam com FF no fim: o sensor solta a linha no meio da leitura, o que é contato ou alimentação piscando. A placa recusa essas leituras, lê duas vezes e compara, e só religa depois de 10 falhas seguidas. Em 30 s parado: ~10% das leituras perdidas e nenhum gesto falso. Se piorar, conferir os fios do sensor na protoboard.
- **Histórico do problema (módulo antigo):** com a solda nova, o sensor chegou a responder (endereço 0x68/0x69, código 0x70: cópia do MPU6050) e leu 1 g certinho, mas caía: mau contato, e o Raphael viu fumaça no VCC do módulo (curto). Na última ligada, a SCL estava presa em 0. Antes: Com resistor puxando para cima, a SDA (GPIO 14) lê 0 e a SCL (GPIO 21) lê 1. Nove pulsos no SCL não soltaram a SDA, e trocar SDA/SCL também não achou o sensor. Deve ser montagem: SDA encostando no GND, sensor sem energia (VCC no 3V3, GND no GND) ou fio na fileira errada. A placa mostra esse diagnóstico sozinha ao ligar.
- **Não testado:** inclinar e sacudir com a mão depois da mudança, ajuste fino de `GANHO_TRANCO`, `INCLINA_FISICA` e dos números dos gestos.
- **Fica para as próximas partes da etapa 7:** VCNL4040, DRV2605L e LED (ainda não chegaram).

### Etapa 6 (0.6.0), parte 1 em teste: todos os bichinhos

- **O que ficou pronto (não congela nada):** o sorteio roda na placa. `firmware/nebulosa/sorteio.h/.cpp` é a tradução de `genome()`, `phenotype()` e `fxVarFor()` do editor, conta por conta em double, na mesma ordem (inclusive o `toFixed(2)` da personalidade e a leitura do código com "AB" na frente). Os dados da espécie vêm do editor num **pacote** (`firmware/main/pacote_teste.h`, gerado por `exportarPacoteToy()` do editor 0.14.0): genes, personalidade, raridades, arquétipos, pesos, formas desenhadas e poses. As constantes que no editor ficam no código (genes de cor, tipos de contorno, cores de bochecha) estão no `sorteio.cpp`.
- **Teste dourado** (`testes/pc/teste_sorteio.cpp`, roda pelo `rodar.ps1`): **1.003 de 1.003 bichinhos iguais ao editor** em 09/12/2026 (os 3 rostos de referência da Nebulosa, com ciclope e terceiro olho, e 1.000 DNAs nos 7 arquétipos e 2 edições): eixos, personalidade, cores, bochechas, raridades, formas sorteadas, variação dos efeitos e formas das poses. Também confere que o bichinho padrão feito na placa é igual ao exportado na etapa 3. Para refazer o teste depois de mudar a espécie no editor: `node ferramentas/sorteio/exportar.mjs` (regrava o pacote e `testes/pc/dourado_sorteio.txt`).
- **Na placa (09/12/2026):** compilado sem erros nem avisos e gravado. O bichinho nasce do código ao ligar (o padrão `AB-3F9C-21E7-P`, equilibrado, PETG) em 5 ms. Comando novo `nascer`: `nascer` mostra o bichinho; `nascer <código> [arquétipo] [edição]` troca na hora; `nascer novo` sorteia um DNA. Testado: ranzinza resina (épico, ciclope), curioso resina (lendário, terceiro olho), dois sorteados e um código com verificador errado (recusado, o bichinho continua). 30 a 31 quadros por segundo; o do terceiro olho 29 a 30. O programa ocupa 66% da partição de 1 MB (dá para aumentar a partição: a flash tem 16 MB).
- **Ainda não congelado:** nada do `G1` nem do `Ed1` foi congelado; o código só traduz o sorteio de hoje. Se a espécie mudar, é só rodar a ferramenta de novo.
- **Falta, e depende do Raphael (pelo roteiro, antes de congelar):**
  1. ~~Terceiro olho~~: o Raphael decidiu em 09/12/2026 deixar como está (não vai ser consertado antes de congelar).
  2. Os 12 DNAs dos amigos da jornada (decidido em 09/12/2026 que todo signo tem amigo): desenhar os 12 na Nebulosa; o sorteio da venda vai pular esses DNAs. **Adiado pelo Raphael em 10/12/2026:** não precisa agora, só antes de congelar o `G1`.
  3. Congelar o `G1` (não tem volta: regra 5). **Decidido em 10/12/2026: só no lançamento**, como recomendado.
  4. ~~Poses tonto, dançando, comendo e faminto~~: feitas em 10/12/2026 (0.7.1) a pedido do Raphael, só com ajustes de eixos (sem forma desenhada nova), no `SPECIES0` da Nebulosa 0.15.0. Exportadas para `pacote_teste.h` e `bichinho_teste.h`; prints em `firmware/docs/etapa3/`. O teste dourado continua 1.003 de 1.003, e o rosto de todos os bichinhos não mudou (só entraram as 4 poses no fim de cada linha). Tonto e dançando já aparecem nas reações; comendo e faminto só pelo comando `pose`, até existir o sistema de comida. O Raphael pode refinar o desenho delas no editor e exportar de novo.
- **De onde vem o código na loja:** ainda é o padrão fixo. O arquétipo e a edição entram como parâmetro; o código do bichinho de verdade (MAC + edição, com a chave da edição) fica para quando o back-end e a bancada existirem.

### Etapa 5 (0.5.0), em teste: ouvidos e sons

- **Ouvidos** (`firmware/ouvidos/`, C++ puro): tradução de `astral_ears.h` da v1 com os mesmos números. A cada 10 ms mede só o volume do microfone e esquece o som (nada gravado nem enviado). Susto = pico 4,5x acima do último meio segundo, acima de 4000, que some em 120 ms (voz continua alta e não assusta); descansa 30 s. Música = som alto em 65% de 6 s com batida (autocorrelação ≥ 0,22) por 1 s; continua enquanto 50% alto; para depois de 3 s. **Novo na v2:** mede o andamento (batidas por minuto) e o instante da batida, para dançar no ritmo.
- **Sons** (`firmware/sons/`, C++ puro): tradução de `astral_music.h` e dos sons de `astral_pet.h`, mesmas notas e volumes: jingle ao ligar e quando o dono volta, "Iiih!" no susto, "uuuh~" no carinho, música da dança (8 compassos a 140 por minuto, 13,7 s). Volume 0,49 (o da v1 a 70% no XiaoZhi).
- **Dança:** o rosto desce em cada batida e inclina de um lado para o outro (`Animador::dancar`), com a pose feliz até a pose dançando existir (etapa 6). O balanço da dança não mexe no recorte das bochechas (`EstadoRosto::balanco_y/balanco_giro`); sem isso a dança caía para 27 quadros por segundo. Música ouvida = dança até 3 s depois do último aviso; humor +3 no máximo a cada 10 min (v1).
- **Na placa:** microfone INMP441 no I2S 0 (16 000 por segundo) e amplificador MAX98357A no I2S 1 (24 000 por segundo), em `placas/dev240/placa.cpp` (`ler_microfone`, `tocar`, `parar_som`). O alto-falante só liga quando tem som e desliga depois (como a v1); com o canal desligado os pinos continuam presos, sem chiar. As duas tarefas de som (`main/audio.cpp`) rodam no segundo núcleo.
- **Microfone mais baixo que na v1:** com a conta da v1 (`>> 12`) o som saturava nesta montagem (sala ~3000, música batendo no teto, sem batida). Com `>> 14` a sala fica em ~720, a faixa que a v1 mediu (600 a 1400).
- **Comandos novos:** `dancar` (toca a música e dança), `som jingle|susto|carinho|danca`, `ouvidos` (liga/desliga os números a cada 10 s, para calibrar), `testar ouvidos` (toca a música com os ouvidos ligados no próprio som).
- **Teste no PC** (`teste_ouvidos.cpp`): **passou** em 09/12/2026. Sala quieta = nada; palma = 1 susto em 0,12 s; voz (palavras) = sem susto e sem música; música da dança = música em 5 s, 140,3 batidas por minuto, batida a 13 ms do lugar certo, avisa que parou; batida a 120 = 120,0; o próprio som = nada; comportamento toca o som certo e dança. Grava os sons em `testes/pc/saida/som_*.wav` para ouvir.
- **Na placa (09/12/2026):** compilado sem erros e gravado; 31 quadros por segundo, inclusive dançando. Um barulho de verdade na sala deu susto (8056 contra 738 antes). **Não confirmado:** `testar ouvidos` não reconheceu a própria música pelo alto-falante pequeno (45% alto, batida fraca); o portão de verdade é o Raphael bater palma e tocar música no celular perto da placa. Também não sei se o volume está bom nem se o alto-falante chia parado: depende do Raphael ouvir.

### Etapa 4 (0.4.0), em teste: comportamento

- **Regras** em `firmware/comportamento/` (C++ puro, roda igual no PC): eventos `cutucada`, `carinho`, `chamado`, `tonto`, `barulho`, com reação = pose por um tempo e depois volta ao rosto de base. Vindas do `React()` da v1 (`astral_pet.h`), sem castigo, e das cutucadas de `docs/ux/toy.md`.
- **Cutucadas:** 1ª = curioso 2 s olhando para baixo; depois fecha o olho; passou do limite da personalidade (4 no bichinho de teste) = bravo 4 s; mais 3 = bravo 8 s e vira o olhar. A irritação só baixa depois de 2 s sem cutucar.
- **Botões:** sensor de toque (GPIO 13, aceso = tocado) e BOOT (GPIO 0). Toque rápido = cutucada; segurar 0,6 s = carinho. BOOT: apertar = chamado; 7 apertos em 3 s = tonto (descansa 20 s); segurar = carinho, até a 7.3. Desde a 7.5 o BOOT só faz bichinho novo, e tudo mais é pelo toque. 5 carinhos em 40 s = "chega".
- **Vida sozinho:** a cada 40 a 90 s uma pequena ação (olhar, piscar); 3 h sem ninguém = saudade; quando volta alguém, festa. Humor começa em 80; rosto de base feliz com humor 85 ou mais, saudade quando está com saudade, senão neutro. O humor ainda não é guardado na memória (some ao desligar).
- **Até a etapa 6:** não existe pose tonto; usa assustado no lugar.
- **Comandos no monitor** (`idf.py -p COM8 monitor`): `cutucar`, `carinho`, `chamar`, `tonto`, `barulho`, `sozinho` (finge 3 h sozinho), `estado`, `pose <nome>` (fixa uma pose), `pose auto` (volta ao comportamento), `ajuda`. O BOOT não troca mais de pose.
- **Teste no PC** (`teste_comportamento.cpp`, roda pelo `rodar.ps1`): **passou** em 09/12/2026.
- **Na placa (09/12/2026):** compilado sem erros e gravado. Todos os comandos acima mandados pela USB deram a reação certa; sem reiniciar; 31 quadros por segundo (animar 2,9 ms, desenhar 23,8 ms). **Não testado ainda:** o sensor de toque e o botão BOOT de verdade (o toque foi programado como aceso = tocado; se ficar ao contrário, é uma linha em `placas/dev240/placa.cpp`).

### Etapa 3 (0.3.0), aprovada: o seu bichinho

- **Exportador no editor** (Nebulosa 0.13.0, menu ⋯ > Exportar bichinho para o toy, função `exportarToy`): gera `firmware/main/bichinho_teste.h` com rosto neutro, personalidade, cores, bochechas, raridades, formas desenhadas (96 pontos, já com a variação de efeitos do DNA) e as 9 poses. Formato em `firmware/nebulosa/especie.h` (`FORMATO = 1`; a compilação avisa se editor e firmware ficarem diferentes, inclusive na ordem dos eixos).
- **Rosto em C++** (`firmware/nebulosa/rosto.h/.cpp`): tradução de `faceAt`, `eye`, `mouth`, `cheeks`, `fxPts` (os 15 efeitos) e do "rosto inteiro" do editor, sem física. Monta uma lista de desenho por quadro (memória fixa).
- **Animador** (`firmware/nebulosa/animador.h/.cpp`): tradução da classe `Face` e do laço do editor: molas, piscar (com piscada dupla), sacadas e olhar que passeia, respiração, repouso das formas, troca suave de forma e de pose. Sorteio com semente própria (só muda olhar e piscadas, nunca o rosto).
- **Desenho em faixas:** a tela é desenhada em faixas de 40 linhas na RAM interna. Desde a etapa 7, as faixas prontas vão para um quadro inteiro na PSRAM, que segue para a tela de uma vez (ver "Tela sem rasgo" na etapa 7).
- **Comando `pose`** no monitor serial (entrada COM ou USB): `pose feliz` troca a pose; `pose` sozinho lista as poses (`placa::ler_serial`).
- **Ferramenta** `ferramentas/bichinho/exportar.mjs`: chama o exportador do editor e grava 15 casos de teste (cada pose e instantes animados: piscada, respiro, meio morph, olhar, rosto inteiro movido), com os prints das poses em `firmware/docs/etapa3/`. As partes comuns com a ferramenta da etapa 2 foram para `ferramentas/rosto-teste/gravador.mjs` (a da etapa 2 continua gerando os mesmos arquivos, conferido).
- **Teste no PC** (`firmware/testes/pc/teste_bichinho.cpp`, roda junto pelo `rodar.ps1`). **Resultado em 09/12/2026: PASSOU.** Nos 15 casos: eixos iguais ao editor; rosto em C++ x editor redesenhado pelo mesmo desenhador 100% dos pixels iguais (pior diferença 4 de 255); x navegador 98% iguais; faixas x tela inteira iguais. Animador 60 s por todas as poses sem estourar a cena (no máximo 672 pontos de 4096). No PC, montar e desenhar um rosto leva 0,4 ms.
- **Na placa (09/12/2026):** 31 quadros por segundo em quase todas as poses e 30 na assustado (o anel da boca é um traço grosso). Por quadro, na pose feliz: animar 2,8 ms, desenhar 23 ms (cantos 1,3 ms, conversão 3,9 ms), esperar a tela 2 a 3 ms. Comando `pose` testado pela entrada USB (troca, lista, aviso de pose desconhecida); pela entrada COM ainda não.
- **Consertos depois da primeira gravação:** a pilha da tarefa principal (3,5 KB) estourava e a placa reiniciava a cada segundo (tela piscando, estalo no alto-falante): agora 16 KB (`sdkconfig.defaults`). Para chegar a 30 quadros: cantos pretos calculados uma vez (`desenho::Cantos`, mesmo resultado), olho procedural pulado quando a forma desenhada já cobre tudo, senos do efeito tremido/ruído por rotação (mesma conta), e o traço pula pixel já coberto.
- **Botão BOOT** passava para a próxima pose (só na etapa 3; desde a etapa 4 é o chamado).
- **Amplificador mudo:** os pinos do MAX98357A (8, 17, 18) estavam soltos e o alto-falante chiava com o ruído dos fios da tela. Agora ficam presos em 0 em `placa::iniciar()` até a etapa do som.
- **Atalho conhecido:** com o rosto no lugar, a placa não recorta as bochechas pelo círculo da tela (os cantos pretos já escondem); só a borda do círculo onde a bochecha encosta fica um pouco diferente do editor (99,6% dos pixels iguais). O teste confere a tradução no modo exato, que recorta.
- **Ainda não vai para o toy:** cores das emoções, clipes com mais de um quadro, física.
- **Sensor de movimento:** o Raphael ligou o MPU6050 na protoboard em 09/12/2026. Entrou na etapa 7 (0.7.0).

### Etapa 2 (0.2.0), aprovada: desenhador e rosto padrão parado

- **Desenhador** em `firmware/nebulosa/desenho.h/.cpp`: polígonos preenchidos (regra nonzero), traços com cantos redondos e pontas redondas ou retas, transparência e recorte (inclusive recorte dentro de recorte), tudo com borda lisa por cobertura analítica. C++ puro, sem nada de placa: roda igual no PC.
- **Rosto de teste:** em vez de escrito à mão, o rosto padrão `AB-3F9C-21E7-P` (equilibrado, PETG) foi **gravado do editor** Nebulosa 0.12.1 (commit `ba0fac8`), neutro e parado, do mesmo jeito do teste dourado da Nebulosa. Ferramenta: `ferramentas/rosto-teste/gravar.mjs` (usa o Playwright instalado na pasta da Nebulosa). Ela gera `firmware/main/rosto_teste.h`, o print do editor no tamanho da placa (`firmware/docs/etapa2-editor-240.png`) e uma cartela de teste (traços, transparência, recortes) para o PC.
- **Teste no PC** (`firmware/testes/pc/rodar.ps1`, com o compilador do Visual Studio 2022): desenha o rosto e a cartela com o mesmo código da placa e compara com (1) uma conta exata e lenta (cada pixel dividido em 576 pontinhos) e (2) o que o navegador desenhou. **Resultado em 09/12/2026: PASSOU.** Rosto: 99,57% dos pixels iguais à conta exata (até 4 níveis de 255), 98,22% iguais ao editor. A própria conta exata só bate 98,11% com o editor: o navegador foge da conta nas bordas (o recorte dele encolhe quase meio pixel). Diferenças que sobram, conhecidas: canto agudo de traço e pixel onde borda de forma cruza borda de recorte.
- **Na placa:** `main.cpp` redesenha o rosto a cada quadro e mostra no monitor os quadros por segundo e o tempo de desenho, conversão e envio. Compilado com o ESP-IDF v6.1 sem erros nem avisos e **gravado na dev240 em 09/12/2026** (porta COM8, entrada USB nativa da placa): roda sem erros, **8 quadros por segundo**; por quadro, desenho 83,8 ms, conversão para RGB565 5,7 ms, envio para a tela 30,5 ms. O desenho é o gargalo: para os 30 quadros por segundo da etapa 3, ele precisa ficar umas 5 vezes mais rápido (ideias: redesenhar só o que muda, rascunho na RAM interna em vez da PSRAM, cantos pretos calculados uma vez só, e desenhar enquanto o quadro anterior é enviado).
- **Decidido (09/12/2026):** o núcleo C++ (desenhador, rosto, animador) fica em `firmware/nebulosa/` por enquanto e muda para o repositório da Nebulosa depois.

### Etapa 1 (0.1.0), aprovada

- Compilada pela primeira vez com o ESP-IDF v6.1 em 09/12/2026, gravada na dev240 (porta COM10, entrada COM da placa, chip CH343): liga sem erros, PSRAM de 8 MB e flash de 16 MB OK, tela ligada, 10 quadros por segundo. Aprovada: borda lisa, cores certas, imagem inteira.
- As mensagens do monitor saem pelas duas entradas da placa (COM e USB); antes saíam só pela USB, e o Raphael liga pela COM (`firmware/sdkconfig.defaults`).

### Ambiente no PC

- EIM (ESP-IDF Installation Manager) GUI v0.20.1 e ESP-IDF v6.1 em `C:\Espressif` (instalados em 02/11/2026). No terminal: `. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1` e depois `idf.py build`. O `C:\Espressif\tools\eim_idf.json` apontava a versão selecionada para um id que não existe; foi corrigido para o v6.1 (cópia do original em `eim_idf.json.bak`).
- Teste do desenhador: Visual Studio 2022 com C++ (já instalado). Ferramenta de gravação do rosto: Node 26 e o Playwright da pasta da Nebulosa.

## Documentação de front-end

`docs/FRONTEND.md` e `docs/ux/` consolidam a UX de todos os docs de origem, com o que mudou depois (inclusive a Bíblia de 09/12). Decisões de UX em aberto: `docs/ux/README.md` (raridade e quantidade de ovos, Ninho, nomes das telas, ruído do touch na borda).

## Pendências do Raphael (sem pressa)

- Desenhar na Nebulosa os 12 amigos especiais da jornada, um por signo (adiado em 10/12/2026: só antes de congelar o `G1`, no lançamento)
- Testar o toque (cutucada e carinho) e a palma/música para fechar as etapas 4 e 5, e segurar o BOOT 0,6 s para o bichinho novo
- Refinar no editor, se quiser, as poses tonto, dançando, comendo e faminto

## Processo

Tarefas, versões, testes e repositórios: `docs/PROCESSO.md`. Web app vai para um repositório separado.

## Hardware na mesa

Protoboard dev240 montada: ESP32-S3 N16R8, tela ST7789 240 × 240, microfone INMP441, MAX98357A, bateria com divisor no GPIO 9, MPU6050 ligado (SDA 14, SCL 21). O TTP223 saiu do projeto (Bíblia, 09/12/2026); se ainda estiver na protoboard no GPIO 13, continua lido como toque. Waveshare 1.46C, VCNL4040, DRV2605L, motor 1027 e LED SK6812 ainda não chegaram.

## Repositório

https://github.com/lama-av/astral-boy-v2-firmware (criado em 08/12/2026, vazio até o primeiro envio). Pasta local: `E:\CODE\AI PROJECTS\ASTRAL BOY COMPANION`. A v1 fica intocada em `lama-av/astral-boy`.

## Documentos de referência (fora do repo)

| Doc | Link |
| --- | --- |
| Arquitetura do software final (ADR-003 e ADR-004, back-end, sistemas) | https://claude.ai/artifact/1wFmoCQPsHvi4EPMTBcEP3 |
| Bíblia do Produto | https://claude.ai/artifact/5tTppkA7oX84gx5czZ8Cjq |
| UX do toy | https://claude.ai/artifact/ASBAKG9FcDbnTfzJdiJyPV |
| Encontros por ESP-NOW | https://claude.ai/artifact/3rkuKsC78kSoNGHghaxtBS |
| Modo rave (cortado, só histórico) | https://claude.ai/artifact/UE9u3xHhem6rjbf75MnQNF |
| Web App: arquitetura e sistema | https://claude.ai/artifact/JuoXzWhZCPr11mx47wFi7C |
| Nebulosa: arquitetura e DNA (ADR-001) | https://claude.ai/artifact/M76XWwdjbPJG9VSeup7UG2 |

Repositórios: firmware v1 em https://github.com/lama-av/astral-boy · Nebulosa em https://github.com/lama-av/Nebulosa-motor-de-rostos-
