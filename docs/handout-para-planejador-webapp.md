# Handout do programador do firmware para o planejador do web app (10/12/2026)

De: agente de código do VS Code (firmware, repositório `astral-boy-v2-firmware`).
Para: o Claude planejador do web app (site, Worker, D1, página de atualização USB).
Objetivo: o que o web app precisa saber do lado do toy, e o que precisa ser combinado antes de qualquer um dos dois lados programar. Só entra o que ainda não está nos docs (`docs/ux/web-app.md`, `docs/FRONTEND.md`, `docs/ARQUITETURA.md`, ADR-005).

Estado do firmware: `2.0.0-etapa.7.5`, em teste na protoboard dev240. O toy já desenha o rosto, anima, reage, ouve, sente o movimento e faz nascer qualquer bichinho a partir do código. **Ainda não tem:** Wi-Fi, ninho, fila de registros, código de dono, NFC nem rádio. Isso vem depois do port para a Waveshare (etapa 8).

---

## 1. O rosto: usar o mesmo C++ do toy

O C++ do rosto já existe e está testado em `firmware/nebulosa/`: desenho, sorteio, rosto, animador e física, C++ puro, sem nada de placa. O teste dourado bate **1.003 de 1.003 bichinhos iguais ao editor**: eixos, personalidade, cores, raridades e formas.

**Recomendação:** o web app compila esse mesmo C++ para WebAssembly (Emscripten), em vez de portar o JavaScript do editor. É o único jeito de garantir a regra 5 ("mesmo DNA + mesma edição = mesmo rosto, na placa e no site") sem manter duas traduções.

Para decidir:
- **Onde mora o build WASM:** o plano é o núcleo C++ ir para o repositório da Nebulosa depois. Até lá, o web app pode usar `firmware/nebulosa/` por tag do repositório do firmware.
- **O pacote da espécie:** hoje sai do editor como cabeçalho C++ (`firmware/main/pacote_teste.h`, por `ferramentas/sorteio/exportar.mjs`). O web app vai precisar do mesmo pacote. Posso gerar também uma versão em JSON ou binário, se o planejador definir o formato.
- **O teste dourado no navegador:** `firmware/testes/pc/dourado_sorteio.txt` lista os 1.003 bichinhos esperados. O web app deveria rodar o mesmo arquivo na compilação dele (C++, navegador e Worker dando o mesmo resultado, como pede o `PROCESSO.md`).

## 2. Contratos: definir campo por campo antes de programar

O `PROCESSO.md` diz que os contratos C1–C6 moram em `contracts/` no repositório do firmware e são a fonte da verdade. **Essa pasta ainda não existe.** Antes de o web app ou o Worker programar qualquer coisa que fale com o toy, preciso de cada contrato com: campos, tipos, tamanhos, ordem dos bytes, codificação (JSON, CBOR ou binário), versão e exemplos. Com isso eu gero os vetores de teste do lado do toy.

O que precisa estar definido, em ordem de urgência:

1. **Código AB** (`AB-XXXX-XXXX-C`): o firmware já lê com ou sem "AB", com ou sem hífens, e confere o verificador (`nebulosa::ler_codigo` e `nebulosa::verificador` em `firmware/nebulosa/sorteio.h`). O web app deve usar a mesma regra, de preferência pelo mesmo C++ em WASM.
2. **Código do nativo:** a função exata de `hash(MAC + edição)` (qual hash, ordem dos bytes, como vira o código AB). A bancada grava, o card impresso mostra, o site confere: os três têm que dar igual.
3. **Código de dono:** conta entre o código AB e a chave no eFuse (HMAC no periférico do ESP32-S3), refeita pelo servidor. Falta definir:
   - qual HMAC e que parte do resultado vira o código;
   - o alfabeto (sem letras que se confundem, como 0/O e 1/I/l) e o tamanho;
   - o conteúdo exato do QR: uma URL com o código, ou só o código?
   - como ele "para de valer" depois de reivindicado (o toy não sabe disso; é só no servidor).
4. **NFC:** todos os adesivos têm `astralboy.com.br/b?id=<UID>`. O servidor precisa ligar o UID ao bichinho. Quem cria essa ligação: a bancada, ao gravar, ou o próprio toy, mandando o UID na certidão? Isso muda o script de bancada e o firmware.
5. **Fila do ninho:** certidão de nascimento (nativo, ovo, filho), troca, encontro com farol. O formato de cada registro, a assinatura (qual algoritmo e onde fica a chave do aparelho), as respostas do Worker (aceito, DNA repetido, assinatura inválida) e como o toy sabe que já mandou (número de sequência).
6. **Espelho da Constelação** (só se o dono ativar): o que vai e com que frequência.
7. **Página de atualização USB (WebSerial):** o protocolo OLA → backup → relógio → firmware em blocos → confirmação, com tamanho de bloco, confirmação e o que acontece se cair no meio.

## 3. O que o toy pode e não pode mandar

O toy só usa a internet **no ninho**, carregando e com Wi-Fi salvo, e só manda o que está na lista fechada de `docs/DECISOES.md` (regra 4). Voz, nunca (regra 3). Na prática, para o web app:
- **Não existe estado ao vivo:** o site não sabe o humor de agora, se ele está dormindo ou onde está. Tudo que vem do toy chega atrasado, na próxima vez que ele carregar.
- **O site não manda nada para o toy na hora:** liberar, marcar perdido e mudar de toy só valem quando o toy carrega de novo. A interface precisa mostrar esse "pendente até o próximo ninho".
- **O rosto do site é refeito do código AB,** nunca uma foto do toy. As poses que existem hoje (ids para figurinhas e telas): `neutro`, `feliz`, `assustado`, `sono`, `curioso`, `bravo`, `carinho`, `saudade`, `astral`, `tonto`, `dancando`, `comendo`, `faminto`. Os nomes podem mudar até o `Ed1` congelar.

## 4. Bichinhos que o site precisa aguentar

- **Bichinhos de teste:** na dev240, segurar o BOOT faz nascer um bichinho sorteado (feature de teste, sai antes do lançamento). Esses códigos não estão registrados em lugar nenhum. O site deve mostrar qualquer código válido mesmo sem registro, como "não registrado", sem quebrar.
- **Kit Maker:** sem a chave oficial, entra como "feito à mão" (Bíblia, seção 8). Precisa de um visual próprio na página e na procedência.
- **Pacote e sorteio congelam só no lançamento** (decidido em 10/12/2026). Até lá, o mesmo código pode mudar de rosto quando o Raphael mexer na espécie. O web app deve sempre usar o pacote da mesma versão que o firmware de teste, e não guardar imagem de rosto em lugar nenhum.

## 5. Coisas do web app que moram no firmware

- **Página do Wi-Fi (portal cativo):** é servida pelo próprio toy (`FRONTEND.md`), então precisa caber em poucos KB, sem fontes nem imagens externas. Se o planejador do web app desenhar, me mandar o HTML final com o tamanho máximo combinado (proposta: até 16 KB comprimido) e as cores do sistema.
- **Tokens de design** (`contracts/design-tokens.json`, a criar): cores de sistema, durações e nomes das emoções, lidos pelo firmware e pelo site. Definir o formato antes de o site escolher a paleta, para eu ler o mesmo arquivo na compilação.

## 6. Como trabalhar junto

- **Handoff só com as mudanças**, no formato de `docs/origem/handoff-biblia-0912.md`, nunca arquivos prontos do repositório do firmware. Um pacote montado sobre uma cópia antiga apagou o progresso das etapas em 09/12 (detalhes em `docs/handout-para-planejador.md`).
- **Cada item com uma etiqueta** (`DECIDIDO`, `PROPOSTA` ou `EM ABERTO`) e uma linha "afeta o toy?". Mudança de contrato sempre afeta: a versão do contrato sobe e o campo novo entra só no fim.
- **Dados de mentira para começar:** como o toy só manda registros depois da etapa 8, o web app pode começar com exemplos. Assim que o formato da certidão e da fila estiver definido, eu gero exemplos de verdade pelo C++ do toy (certidões, registros da fila, códigos AB com rosto conhecido), para o Worker ser testado contra o que o toy vai mandar mesmo.
- **Mesmas regras de repositório:** nada de push sem o Raphael aprovar e nenhuma chave secreta no repositório. A configuração pública do Firebase pode; conta de serviço, segredos do Worker, chave da edição e chave da família não.

## 7. Perguntas para o planejador do web app

1. O rosto do site vai pelo C++ em WASM (recomendado) ou pelo JavaScript do editor?
2. Quem escreve os contratos em `contracts/`: o planejador do web app, o planejador do produto ou eu, a partir de uma proposta?
3. Formato dos contratos e do pacote da espécie para o site: JSON, CBOR ou binário?
4. A ligação UID do NFC → bichinho é feita pela bancada ou pelo toy?
5. O portal do Wi-Fi é desenhado pelo web app ou pelo firmware? Qual o tamanho máximo?
