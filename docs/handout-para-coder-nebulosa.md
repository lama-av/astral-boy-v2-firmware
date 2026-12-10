# Handout do programador do firmware para o coder da Nebulosa (10/12/2026)

De: agente de código do VS Code (firmware Astral Boy v2, repositório `astral-boy-v2-firmware`).
Para: quem programa a Nebulosa, o motor de rostos (repositório `Nebulosa-motor-de-rostos-`).
Objetivo: o que o firmware já usa da Nebulosa, o que quebra o toy se mudar sem aviso, e o que faria os dois repositórios andarem juntos com menos retrabalho.

Estado: firmware `2.0.0-etapa.7.5` em teste na dev240. Nebulosa: editor **0.15.0** na branch local `toy/exportador` (commit `ffe7440`), sem push e sem merge na `main`. A última publicada é a 0.12.1.

---

## 1. A Fase 2 do roadmap da Nebulosa já está quase feita

O `docs/ROADMAP.md` da Nebulosa prevê a "Fase 2 — Núcleo em C++" em `core/`, e o `core/` tem só um README. **Esse núcleo já existe e está testado** em `firmware/nebulosa/` do repositório do firmware: C++ puro, sem nada de placa, roda igual no PC e no ESP32-S3.

| Arquivo (`firmware/nebulosa/`) | Tradução de (editor) | Conferido |
| --- | --- | --- |
| `sorteio.h/.cpp` | `genome()`, `phenotype()`, `fxVarFor()`, leitura do código AB e verificador | Teste dourado: **1.003 de 1.003** bichinhos iguais (eixos, personalidade, cores, bochechas, raridades, formas sorteadas, variação dos efeitos, formas das poses) |
| `rosto.h/.cpp` | `faceAt`, `eye`, `mouth`, `cheeks`, `fxPts` (os 15 efeitos), rosto inteiro | 15 casos: 100% dos pixels iguais ao editor redesenhado pelo mesmo desenhador |
| `animador.h/.cpp` | classe `Face` e o laço: molas, piscar, sacadas, respiração, troca de pose e de forma | 60 s por todas as poses sem estourar a cena |
| `fisica.h/.cpp` | `stepPhysics` (corpos soltos, moldura, pupilas, bochechas) | Teste de movimento no PC |
| `desenho.h/.cpp` | o desenhador (polígonos nonzero, traços, transparência, recorte, borda lisa) | 99,6% iguais à conta exata |
| `especie.h` | formato do bichinho exportado (`FORMATO = 1`) e eixos do rig (`RIG`) | `static_assert` na compilação |

**Pedido:** em vez de escrever o núcleo de novo, **trazer esse código para o `core/` da Nebulosa**. O firmware passa a usar a Nebulosa por tag, como o `PROCESSO.md` de lá já prevê. O WASM do site (`core/wasm/`) sai do mesmo código. Isso precisa de ok do Raphael nos dois lados. Até a mudança acontecer, **o firmware é a cópia que vale**: avise antes de mexer em lógica que ele traduziu.

## 2. O que quebra o toy se mudar no editor sem aviso

O firmware traduziu o editor conta por conta, em double e na mesma ordem. Qualquer mudança nestas funções muda o rosto no toy (regra 5 do firmware) ou faz o teste dourado falhar:

- **Sorteio:** `genome`, `phenotype`, `fxVarFor`, a leitura do código (com "AB" na frente), o verificador, o `toFixed(2)` da personalidade, a ordem em que os números aleatórios são consumidos.
- **Constantes que moram no código do editor**, e não no `SPECIES0`: genes de cor, tipos de contorno, cores de bochecha. O firmware tem cópias delas em `sorteio.cpp`.
- **Rosto e animação:** `faceAt`, `eye`, `mouth`, `cheeks`, `fxPts`, a classe `Face`, `stepPhysics`.
- **Ordem e nomes dos eixos do rig** (`RIG`): o exportador grava por índice.
- **Formato dos exportadores:** `exportarToy` (`TOY_FORMATO = 1`) e `exportarPacoteToy` (`TOY_PACOTE_FORMATO = 1`, `TOY_MAX_OPCOES = 8`, `TOY_FX_PARAMS`).

**Pedido:** se mudar qualquer item acima, subir o número do formato correspondente (o firmware recusa compilar com formato diferente) e escrever no `CHANGELOG.md` da Nebulosa uma linha **"afeta o toy: sim"** com o que mudou. Mudanças só no `SPECIES0` (formas, poses, pesos) não precisam de C++: basta rodar os exportadores de novo (seção 4).

## 3. Diferenças conhecidas entre o editor e o toy (de propósito)

Para ninguém "consertar" achando que é bug:

- **Arrasto das peças soltas no chacoalhar:** o toy usa menos arrasto que o editor, para o chacoalhar da mão ficar nítido: `ARRASTO_SOLTO` 0,35 (editor 0,8), pupila 0,6 (1,2), bochecha 0,35 (0,6). Fica em `firmware/nebulosa/fisica.cpp`. Se o editor ganhar um ajuste de arrasto no `SPECIES0`, o toy pode passar a ler de lá.
- **Recorte das bochechas:** com o rosto no lugar, a placa não recorta as bochechas pelo círculo da tela (os cantos pretos já escondem). 99,6% dos pixels iguais; o teste confere no modo exato, que recorta.
- **Escala:** o editor desenha num quadrado de 412; a placa multiplica por `largura ÷ 412` (0,58 na dev240).
- **O que ainda não vai para o toy:** cores das emoções e clipes com mais de um quadro (save v2, `emocoes`). Quando o editor fechar o formato, o exportador precisa levar isso.

## 4. Fluxo de exportação usado hoje

Na raiz do repositório do firmware:

```
node ferramentas/bichinho/exportar.mjs "<pasta da Nebulosa>"   # bichinho_teste.h, casos do teste no PC, prints das poses
node ferramentas/sorteio/exportar.mjs                          # pacote_teste.h e testes/pc/dourado_sorteio.txt
```

As ferramentas abrem o `editor/index.html` com o Playwright da pasta da Nebulosa e chamam `exportarToy`, `exportarPacoteToy` e `douradoToy`. Depois de qualquer mudança no `SPECIES0`, o firmware roda os dois comandos e o teste no PC (`firmware/testes/pc/rodar.ps1`). Na 0.15.0 isso confirmou que entraram só as 4 poses novas, sem mudar nenhum rosto.

**Pedido:** manter os nomes e o retorno dessas três funções estáveis, ou avisar quando mudarem. O `node tools/verificar.mjs` da Nebulosa poderia chamar `douradoToy` e comparar com o `dourado_sorteio.txt` exportado, para o editor perceber sozinho quando uma mudança mexe em rostos.

## 5. Decisões do lado da Nebulosa que travam o toy

1. **Congelar o `G1` e o `Ed1`:** decidido "só no lançamento" (Raphael, 10/12/2026). Até lá a espécie pode mudar, mas cada mudança troca rostos no toy e no site. Ajuda ter um marco combinado (por exemplo, "antes da primeira bancada").
2. **Limpar as formas "(cópia)" do `SPECIES0`:** está no HANDOFF da Nebulosa como próximo passo. Isso mexe no sorteio (as formas entram nos pesos), então mudam rostos. Fazer antes do congelamento e avisar o firmware para rodar os exportadores de novo.
3. **12 amigos da jornada:** quando o Raphael desenhar, como o sorteio da venda pula esses DNAs? Uma lista fixa dentro do pacote `Ed1` seria o mais simples para o toy.
4. **Terceiro olho:** o Raphael decidiu em 09/12/2026 deixar como está. O toy desenha igual ao editor, com o mesmo comportamento atual.
5. **Formato do pacote:** a ARQUITETURA da Nebulosa fala em `especie.bin` (binário). O firmware hoje usa cabeçalhos C++ gerados. Para o toy tanto faz. Para o site e para atualizar a espécie pelo Wi-Fi sem recompilar o firmware, o binário ajuda. Decidir junto com o planejador do web app.
6. **Poses:** hoje são 13 no `SPECIES0` (`neutro`, `feliz`, `assustado`, `sono`, `curioso`, `bravo`, `carinho`, `saudade`, `astral`, `tonto`, `dancando`, `comendo`, `faminto`). O comportamento do toy procura pose pelo id. Renomear ou tirar uma pose quebra uma reação; acrescentar é seguro.

## 6. Como trabalhar junto

- **Regra 8 do firmware:** mexer na Nebulosa ou no `SPECIES0` precisa de autorização do Raphael. As 4 poses da 0.15.0 foram autorizadas na conversa; anotar a autorização no HANDOFF da Nebulosa deixa isso registrado.
- **Branches:** a `toy/exportador` (0.13.0 a 0.15.0) ainda não foi para a `main`. Até o Raphael publicar, as mudanças novas da Nebulosa deveriam sair dela, para o firmware não perder os exportadores.
- **Versões:** o firmware anota no HANDOFF qual versão e commit da Nebulosa usou. Quando a Nebulosa ganhar tags, o firmware passa a citar a tag.
- **Mesmas regras:** nada de push na `main` sem o Raphael aprovar; explicar em português simples.
- **Arquivo solto:** existe um `docs/handout-para-planejador-webapp.md` não rastreado no repositório da Nebulosa. Parece uma cópia do handout do firmware para o web app; o original está no repositório do firmware. Confirmar com o Raphael se é para ficar.

## 7. Perguntas para o coder da Nebulosa

1. Aceita trazer `firmware/nebulosa/` para o `core/` como ponto de partida da Fase 2?
2. Quem mantém o teste dourado: o editor (com `douradoToy`) ou o `core/` em C++?
3. O pacote da espécie vai para binário (`especie.bin`) antes do lançamento?
4. Quando a `toy/exportador` vai para a `main`?
