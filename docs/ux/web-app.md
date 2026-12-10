# UX do web app

Um trabalho só: fazer o bichinho existir também no celular, sem atrito e sem tirar o protagonismo do toy. **Encostou o celular, ele aparece; leu o código que ele mostrou, ele é seu.** Fonte original e o que mudou: `README.md`. Arquitetura: `../FRONTEND.md` e a aba Back-end em detalhe.

## Para quem

| Público | Contexto | O que precisa sentir |
| --- | --- | --- |
| Dono novo | Em casa, logo depois de abrir o ovo | "Ele é meu e só meu" |
| Curioso | Feira ou casa de amigo, 10 s de atenção | "Que coisa única, quero um" |
| Colecionador | Comprando de segunda mão, juntando selos | "É original e tem história" |

## Princípios

1. **O bichinho é a interface.** O rosto vivo ocupa o topo de toda tela; botões embaixo, no alcance do polegar.
2. **Ver é livre, ter é um gesto.** Nada pede login para ver; registrar pede só o código da tela (ou o QR).
3. **Uma ação principal por tela.**
4. **A história do toy continua na tela:** ovo, nascer, estrelas, Constelação.
5. **A tela se veste do bichinho:** a cor de destaque é a cor favorita dele.
6. **Nunca beco sem saída:** erro diz o que fazer; sem internet, mostra a última versão salva.

## Momentos da verdade

| Momento | Como desenhar |
| --- | --- |
| Primeiro toque no adesivo | Abre em até 2 s; o rosto surge de uma silhueta; sem pop-ups |
| Registro | Entra com Google ou link no e-mail e lê o QR da tela do toy (código de dono), sem digitar; comemoração com rosto feliz e estrelas |
| Dar o nome | Logo depois da comemoração: o primeiro gesto de posse |
| Revenda | Liberar em Meus bichinhos, logado; o comprador reivindica com o código da tela |
| Perdeu o toy | Marca "perdido"; ovos e filhos podem ir para um toy novo da mesma conta |
| Primeiro selo | Animação de carimbo e figurinha especial |

## Fluxo

Toda entrada leva à página do bichinho ou ao ovo. Da página saem card, figurinhas, Constelação e Meus bichinhos. O registro é um desvio curto (Registrar → Comemoração → nome) que volta à página, agora como dono. Profundidade máxima: dois toques.

## Telas

| Tela | Decisão de UX |
| --- | --- |
| Ainda no ovo | Explica o próximo passo numa frase; ovo animado |
| Página do bichinho | Um curioso entende tudo sem rolar: quem é, raridade, se tem dono, selos. "Sou seu dono" some quando já tem dono |
| Registrar | Normalmente chega pronto pelo QR; campo de código como plano B, agrupado em blocos de 4 |
| Comemoração | Rosto feliz, estrelas com a física da Nebulosa, campo do nome |
| Card holográfico | Formato de carta TCG no tamanho de Stories; brilho pelo giroscópio (iPhone pede permissão uma vez) |
| Figurinhas | Grade de expressões geradas na hora; baixar uma ou todas |
| Constelação | Amigos, selos e medalhas vindos do toy pelo Wi-Fi (se o dono ativou) |
| Meus bichinhos | Lista; trocar nome; Liberar com confirmação clara; marcar perdido |
| Procedência | Origem, criado por, pais, dono atual por apelido (se quiser), número de donos; nomes antigos nunca |
| Evento | Carimbo animado; o selo aparece na página e na borda do card |
| Atualizar (computador) | Rosto do bichinho conectado, botão Atualizar, barra de progresso |

## Visual

- Flat e escuro como a tela do toy; destaque = cor favorita do DNA, ajustada para contraste 4,5:1.
- Tipografia: arredondada para títulos e nomes (ex.: Nunito ou Baloo), sem serifa neutra para texto (ex.: Inter), monoespaçada para códigos.
- Grade de 8 px, margens de 20 px, cantos de 16 px, botões em pílula, alvos de toque de 48 px.
- Movimento: o rosto respira e pisca sempre; transições de 200 a 300 ms; "reduzir movimento" do celular deixa só o rosto parado e fades.

## Tom de voz

Quem fala é o bichinho, em primeira pessoa, curto e carinhoso; a voz do sistema só aparece em coisas sérias (privacidade, erro de conta), direta e neutra.

| Momento | Texto |
| --- | --- |
| Ainda no ovo | "Ainda estou no ovo... Me ligue no carregador para eu nascer." |
| Página, sem dono | "Oi! Eu sou o Astral Boy AB-3F9C. Ainda não tenho dono." |
| Botão de registro | "Sou seu dono" |
| Comemoração | "Agora eu sou seu! Que nome você me dá?" |
| Código errado | "Hmm, não é esse. Confira na minha tela. Restam 3 tentativas." |
| Já tem dono | "Eu já tenho dono. Se você me comprou, peça para ele me liberar." |
| Sem internet | "Estou sem sinal. Esta é a última vez que te vi." |
| Selo ganho | "Você me levou na ArtToyCon 2027! Ganhei um selo." |

Regras: sempre "você"; códigos com hífen a cada 4 caracteres; nunca só cor para dizer erro ou sucesso; botões com até 3 palavras.

## Métricas

| Métrica | Meta inicial |
| --- | --- |
| Bichinhos registrados ÷ vendidos, em 7 dias | 70% |
| Tempo do primeiro toque ao "Agora eu sou seu" | Menos de 60 s |
| Erros de código por registro | Menos de 0,3 |
| Donos que voltam em 30 dias | 30% |

Contagem anônima no Worker (totais por dia), sem cookies de terceiros nem ferramentas de análise externas.

## Testes antes do lançamento

1. **Corredor com 5 pessoas:** ovo fechado e um celular, sem explicar nada.
2. **Curioso na feira:** 10 visitantes encostam o celular; depois, "o que era aquilo?".
3. **Revenda:** duas pessoas simulam venda e compra só com o site.
4. **Acessibilidade:** VoiceOver, contraste, letra ampliada.
