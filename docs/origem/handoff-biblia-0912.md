# Handoff: mudanças na Bíblia do Astral Boy (08 e 09/12/2026)

Fonte: Bíblia do Produto (https://claude.ai/artifact/5tTppkA7oX84gx5czZ8Cjq). Quando a aba Produto e uma aba de área discordarem, vale a aba de área. O porquê de cada decisão está na aba **Conselho de Design** (rodadas 2, 2.1 e 2.2).

---

## 1. Navegação e telas

**Gestos (valem em todas as telas):**

| Gesto | O que faz |
| --- | --- |
| Deslizar no meio da tela | Carinho |
| Segurar e arrastar no meio | Os olhos seguem o dedo |
| Dedo parado | Carinho (ronrona). Nunca tem outro sentido |
| Cutucar várias vezes | Escala: olha, fecha os olhos, fica irritado |
| Deslizar da borda de cima para baixo | Mostra o **relógio** por cima do rosto, que some em 3 s. Virar o aparelho também mostra a hora |
| Deslizar de uma lateral | Troca de tela: a atual encolhe até virar um pontinho e a escolhida cresce |
| Deslizar da borda de baixo para cima | Troca de rosto entre os seus bichinhos coloridos |
| Ficar 8 s sem tocar | Volta sozinho ao rosto |

- **Telas laterais, em ordem:** Rosto, Constelação, Jornada, Ninho e Eu. Na v2.0 (lançamento), só Rosto, Constelação e Eu.
- **Não existem mais:** o menu radial, o "menu de cima" e a tela Rave.
- **Estados automáticos** (dormir, dança, marco, medalha) interrompem só o rosto, nunca uma tela que o dono abriu.
- **Regra do vocabulário dos canais:** a tela do Rosto só mostra emoção (nada de texto, números ou ícones). O relógio e as telas laterais são instrumentos: podem ter números, texto curto e ícones, só aparecem quando a pessoa pede e voltam sozinhos ao rosto.
- **Regra de navegação:** qualquer coisa em no máximo dois gestos a partir do rosto.
- **Teste pendente:** medir na 1.46C se o touch tem ruído perto da borda do case antes de fechar os gestos de borda. Um deslize de borda não pode disparar sozinho.
- **Wireframe geral (aba UX do toy), 13 telas:** Relógio, Rosto, Constelação, Jornada, Ninho, Eu, Trocar rosto, Card do bichinho, Roda dos signos, Card do ovo, Encontro, Cruzar ou trocar, Chocou.

## 2. Coleção e Constelação

- **A Constelação é a coleção:** um grid interativo de rostinhos redondos.
  - **Coloridos:** os seus bichinhos (o nativo, ovos chocados e filhos).
  - **Cinza:** rostos que você encontrou e amigos especiais da jornada.
- **Tocar num rosto abre o card dele:** nome, arquétipo, raridade, quando se conheceram e quantas vezes se reencontraram; se o bichinho for seu, também a origem e os pais.
  - Bichinho seu: dá para **sair** ou **trocar** o rosto ativo por ele.
  - Rosto cinza: só **sair**.
- Um rosto ocupa cerca de 32 bytes, então cabem milhares.
- **Encontrar não é dar:** no encontro, os toys trocam um *cartão estelar* só com os números do DNA do rosto ativo. O rosto do outro entra como carta apagada, redesenhado pela Nebulosa; dá para ver, nunca para usar como rosto.

**Tipos de bichinho:**

| Tipo | Como nasce | Semente do DNA | Pode ir para outra pessoa? |
| --- | --- | --- | --- |
| Nativo | No primeiro ligar | `hash(MAC + edição)`, conhecido na montagem e impresso no card | Não: é a identidade do aparelho, do card e do adesivo NFC |
| Ovo | Fases da jornada de passos | `hash64(MAC + edição + nº do ovo + 64 bits aleatórios do hardware)` | Sim, por troca |
| Filho | Cruzamento num encontro por toque, com os dois donos aceitando | Cada gene vem de um dos pais, escolhido por `hash64(DNA A + DNA B + MAC + aleatório)`, com chance pequena de mutação | Sim, por troca |

- **Filhos:** cada aparelho gera o seu, então são **2 filhos por par** de pais, irmãos parecidos mas diferentes. Cada filho guarda os dois pais. Cada par de pais gera só esses dois.
- **Unicidade:** o MAC entra em toda semente, então dois aparelhos nunca geram o mesmo DNA. O número aleatório evita repetir depois de um reset. A unicidade não depende do servidor; ele só registra e confere.
- **Raridade:** existe uma tabela só (seção "Raridade por edição"). Ovos e filhos seguem a mesma lógica. Proposta: o tipo do ovo (comum, raro ou lendário) aumenta a chance de traços raros.

## 3. Jornada e ovos

- **Tela Jornada, no estilo do mapa do Super Mario World:**
  - Os 12 signos são mundos, cada um desenhado como a sua constelação (estrelas ligadas por linhas). Cada estrela é uma fase, e um marcador anda pela trilha conforme a pessoa caminha.
  - A tela abre no signo atual. Tocar fora afasta para a roda dos 12 signos; tocar num signo entra nele.
  - A trilha já andada fica colorida.
- **Metas:** a fase 1.1 pede **10 passos** e dá o primeiro ovo, que **choca com 30 passos**. Metas e passos para chocar sobem devagar, até cerca de 10 mil passos no 12º signo. A curva exata vai sair de um simulador.
- **Estrela final de cada signo:** tem um desafio com prazo que **dá bônus e nunca falha**. Cumprir no prazo traz o amigo especial com brilho; se o prazo passar, nada se perde e o amigo chega igual quando a pessoa completa a estrela. O amigo especial entra como carta cinza e nunca vira rosto. O 12º signo dá um efeito único no rosto.
- **Ovos:** dá para guardar vários, mas só um choca por vez, e o dono escolhe qual na tela Ninho. Os passos contam para o ovo e para a jornada ao mesmo tempo, sem um descontar do outro.
- **Tela Ninho:** o ovo que está chocando fica no centro, com um anel de progresso. Os guardados ficam embaixo (arranjo B) ou atrás, em pilha; isso está em aberto. Tocar num guardado troca qual choca.
- **Na tela do rosto:** um anel fininho na borda acompanha o ovo, sem desenho de ovo. Em aberto: se ele fica sempre visível ou só enquanto a pessoa anda.
- **Ao chocar:** o bichinho novo entra colorido na Constelação.
- **Depois do 12º signo (proposta):** uma volta nova pela roda com metas fixas, um ovo por fase e a chance de raro um pouco maior a cada volta, mais ovos de evento em feiras.
- **Regras da coleção (Conselho, 09/12):**
  - Nada chama a pessoa: nenhum som, luz ou vibração avisa de meta, ovo ou prazo; o progresso só aparece quando ela olha.
  - Nada se perde por ficar parado: ovos, fases e laços não regridem.

## 4. Cruzamento e troca de bichinho

- **Cruzamento:** num encontro por toque, os dois donos aceitam, e cada aparelho gera um filho a partir dos dois rostos ativos.
- **Troca é uma transferência, não uma cópia.** Só acontece com os dois aparelhos encostados e os dois donos confirmando na tela. São 3 passos:
  1. **Oferta:** quem envia marca o bichinho como "em transferência" (ele fica bloqueado) e manda a oferta com um número de troca.
  2. **Aceite:** quem recebe guarda o bichinho e devolve um recibo com o mesmo número.
  3. **Efeito:** quem envia só apaga o bichinho depois de receber o recibo.
- **Se a energia cair no meio:** o bichinho fica pendente até os dois aparelhos se reencontrarem ou até o ninho conferir no servidor. Se o número de troca chegou ao servidor, apaga; se não chegou, volta para quem enviou.
- **Assinatura:** oferta e recibo vão assinados com uma chave criada dentro de cada aparelho, que nunca fica no código aberto. Sem a assinatura certa, nenhum aparelho mexe nos bichinhos.
- **O nativo nunca é trocado.**
- A troca entre pessoas entra só na v2.2, depois de testar a queda de energia no meio da transferência.

## 5. Dono, conta e procedência (mudou em 09/12)

- **O toy funciona sem conta.** A conta só serve para ser dono no site e não perder o bichinho.
- **Login:** com Google ou com um link no e-mail, pelo **Firebase Authentication**, grátis até 50 mil usuários ativos por mês. O login com Apple fica fora porque exige a conta paga de desenvolvedor da Apple (US$ 99 por ano). O Worker da Cloudflare só confere o token do Firebase.
- **Reivindicar:** a pessoa entra com a conta e digita o **código de dono** que aparece na tela do toy (com o QR code, nem precisa digitar). O bichinho fica ligado à conta.
  - O código de dono prova que a pessoa está com o toy na mão; a conta prova quem ela é depois.
- **Liberar fica só no site, com login.** O toy **não** tem botão Liberar, para quem roubar o aparelho não conseguir soltar o bichinho. Depois de liberado, o código da tela volta a valer para o próximo dono.

| Situação | O que acontece |
| --- | --- |
| Perdeu ou roubaram o celular | Entra com a mesma conta em outro celular; nada se perde |
| Perdeu ou roubaram o toy | Marca "perdido" no site. Ninguém reivindica nem troca os bichinhos daquele toy. Ovos e filhos podem ir para um toy novo da mesma conta, pelo ninho, e o toy antigo é desativado. O nativo fica preso ao toy dele e volta se o toy aparecer |
| Revenda | Liberar no site, logado; o próximo dono reivindica com o código da tela |

- **Procedência pública (página viva):**
  - origem: toy, edição, data e evento, se nasceu numa feira;
  - **criado por:** quem era dono do aparelho quando o bichinho nasceu (no nativo, quem reivindicou primeiro);
  - pais;
  - dono atual, por apelido, só se a pessoa quiser;
  - quantos donos já teve, só como número. Nomes de donos antigos nunca aparecem.
- **No toy:** guarda só a origem e os pais. Não muda nada no firmware quanto ao histórico.

## 6. Banco de dados (D1)

| Tabela | Campos |
| --- | --- |
| bichinhos | DNA, tipo (nativo, ovo, filho), pais, origem, criado_por, dono_atual, aparelho_atual, edição, nº da peça, status |
| aparelhos | chave pública, situação (ativo ou perdido) |
| contas | identificador do Google ou e-mail, apelido |
| histórico | um registro por acontecimento, **nunca apagado**: nasceu, reivindicado, trocado, liberado, perdido, mudou de toy |
| eventos e selos | eventos oficiais e os selos ganhos |

- **O dono atual sai do histórico,** que é a fonte da verdade. Com ele dá para conferir fraude e DNA repetido, resolver trocas pela metade, recuperar bichinhos de um toy perdido e fazer o censo.
- O visual nunca é guardado: o rosto é refeito na hora a partir do código AB.

## 7. Registro pelo ninho (fila)

- Todo bichinho nasce no toy e já funciona sem servidor. Ao nascer, o firmware grava o bichinho com a origem e a assinatura do aparelho e põe o registro numa **fila** na memória.
- **Quando o toy carrega no ninho,** ele liga o Wi-Fi, se atualiza e manda a fila por HTTPS para o Worker.
- **A fila leva:** certidões de nascimento (nativo, ovos e filhos), trocas e encontros com faróis de evento.

| Resposta do servidor | O que o toy faz |
| --- | --- |
| Aceito | Marca o registro como feito |
| DNA já existe | Não deveria acontecer, porque o MAC entra em toda semente. O servidor recusa e trata como sinal de cópia ou de firmware alterado |
| Assinatura inválida | Descarta o registro e mostra um aviso discreto |

- Sem Wi-Fi por muito tempo, a fila só cresce; nada se perde. Quem não tem Wi-Fi pode mandar pela página de atualização por USB, no computador.
- **O Wi-Fi só liga no ninho, carregando.** No dia a dia, o toy não usa internet.

## 8. NFC

- **Só NTAG213, em todas as linhas.** O NTAG424 saiu: a prova de originalidade já vem do chip.
- Todos os adesivos recebem o mesmo link, `astralboy.com.br/b?id=`, com o espelho de UID ligado: cada etiqueta põe o próprio número de série no fim do link. Vêm do fornecedor já programados, em lote. Testar a versão anti-metal dentro do case.
- Copiar o adesivo só copia o link.
- **Código de dono:** sai de uma conta entre o código AB e a chave secreta queimada no eFuse do ESP32-S3; o servidor tem a mesma chave e refaz a conta para conferir.
  - A chave **nunca** vai para o repositório.
  - Depois de reivindicado, o código para de valer, até o dono liberar.
  - O site bloqueia depois de algumas tentativas erradas.
  - Peças do Kit Maker não têm a chave oficial e entram como "feito à mão".

## 9. Selos de evento

- **Sem etiqueta NFC no estande.** O estande tem um Astral Boy "farol" emitindo por rádio e assinando com uma **chave do evento**, para um farol falso não gerar selo.
- **No toy:** todo bichinho que passa perto do farol ganha a estrela do evento na Constelação e faz uma pose especial naquele dia. O encontro fica gravado e assinado pelo aparelho.
- **No site:** quando o toy carrega no ninho, o registro sobe com a fila, e o selo aparece na página viva e na borda do card. Não precisa de celular no evento.

## 10. Rave: cortado da v2

- Motivos: o rosto sumia (virava gimmick num produto que é "ele sente e reage"), e era o recurso mais caro do projeto (desempenho, bateria, aviso de fotossensibilidade).
- **A música fica com o estado Dançando:** o rosto curte de olhos fechados, balança no ritmo e o LED acompanha a batida.
- A aba virou "Modo rave (fora da v2)", só como histórico. Pode virar um projeto próprio de sintetizador de vídeo.
- Saíram junto as 4 decisões em aberto do rave: aviso de fotossensibilidade, resolução, oscilador com o DNA de um amigo e rave na campanha.

## 11. Escopo por camadas

| Camada | O que entra | Telas laterais |
| --- | --- | --- |
| v2.0 · lançamento | Rosto e sentidos, estados, arco de vida e marcos, encontros por rádio e brincadeira por toque (cartas cinza na Constelação), relógio, Eu, NFC com página viva, conta e código de dono | Rosto, Constelação e Eu |
| v2.1 · jornada | Contador de passos, jornada dos 12 signos, ovos, tela Ninho e troca de rosto pela coleção | Mais Jornada e Ninho |
| v2.2 · entre pessoas | Cruzamento e troca de bichinhos, selos de evento, espelho da Constelação e figurinhas | As mesmas |

As camadas seguintes chegam como atualização pelo Wi-Fi do ninho, sem trocar de aparelho.

## 12. Hardware e case

- **Bateria:** LiPo 3,7 V de **1000 mAh (40 × 30 × 8 mm)**, conector MX1.25. A Rev. J do case ainda usa a 802535. A próxima revisão troca de bateria mexendo **só na espessura**, mantendo a silhueta R30 e deixando a antena livre.
- **Case (Rev. J):** gota com ponta para cima e argola, tela concêntrica com a cabeça. Medidas: 60,0 × 80,5 mm (Rev. I), espessura máxima de 26,8 mm. Fechamento com parafusos M2. A seção Corpo da Produto agora resume a aba Case.
- **TTP223:** fora por enquanto. O carinho fica na tela inteira.

## 13. O que saiu do projeto

Estrela viajante, app nativo, menu radial, menu de cima, modo rave, NTAG424 e TTP223.

## 14. Preços (alinhados com a aba Preço e marketing)

Kit Maker R$ 449 · Edição PETG R$ 649 · Edição Resina (Colecionador) R$ 790 · Drop especial ou collab R$ 990 a R$ 1.290.

## 15. Decisões que continuam em aberto

- Raridade dos ovos (proposta: comum, raro e lendário, pedindo 1×, 3× e 6× os passos).
- Quantos ovos dá para guardar (proposta: até 9) e o limite de bichinhos por aparelho (medir na placa).
- Se a jornada recomeça depois do 12º signo (proposta: sim, com metas fixas).
- Desenho do Ninho (arranjo B ou pilha) e se o anel no rosto fica sempre visível.
- Nomes das telas Jornada e Ninho.
- Se as telas laterais dão a volta nas pontas, e o conteúdo da tela Eu.
- Ruído do touch perto da borda da 1.46C.
- Placa própria integrada para a versão de venda.
- Nome comercial e lore final.

---

## Para o repositório e o agente do VS Code

1. **Revisar o ADR-002:** ele ainda diz "sem login por e-mail no lançamento" e "o servidor não guarda histórico de donos". As seções 5 e 6 desfazem as duas coisas. Sugestão: um ADR novo para conta e procedência, citando o ADR-002 como revisado.
2. **NFC:** registrar a decisão de usar só NTAG213 e tirar o Worker de checagem do NTAG424 do plano.
3. **Firmware:**
   - gestos e telas da seção 1 (sem menu radial, sem rave);
   - a fila de registros da seção 7, incluindo encontros com faróis;
   - toy sem botão Liberar;
   - o toy guarda só a origem e os pais de cada bichinho.
4. **Servidor:**
   - tabelas D1 da seção 6;
   - conferência do token do Firebase no Worker;
   - Worker que recebe a fila;
   - estados ativo e perdido dos aparelhos;
   - mudança de ovos e filhos para um toy novo da mesma conta.
5. **Regras do repositório:** sem push sem autorização do Raphael, nenhuma chave secreta no repositório, e não mexer no motor, no SPECIES0 nem em `docs/` sem autorização dele.
