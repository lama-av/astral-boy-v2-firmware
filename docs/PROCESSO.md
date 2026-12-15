# Processo: tarefas, versões e testes

Como o trabalho anda neste repositório. Vale para o Raphael, para colaboradores e para agentes de código.

## Tarefas e passagem de contexto

| Onde | Para quê |
| --- | --- |
| `docs/ROADMAP.md` | As etapas e o portão de cada uma (a lista de tarefas oficial) |
| `HANDOFF.md` | Onde paramos, o que está esperando o Raphael, o próximo passo |
| `docs/DECISOES.md` | Toda decisão, com data; nada é apagado, só substituído |
| `CHANGELOG.md` | O que mudou em cada versão |
| GitHub Issues | Bugs achados nos testes e ideias soltas (opcional) |

**Ciclo de uma etapa:**

1. O agente (ou quem programa) trabalha numa branch `etapa-N-nome`, nunca direto na `main`.
2. Entrega: código + o que foi testado de verdade + `HANDOFF.md` e `CHANGELOG.md` atualizados.
3. O Raphael grava na placa e confere o portão da etapa.
4. Aprovado: ele junta a branch na `main` e cria a tag da versão. Reprovado: volta para o passo 1 com o que deu errado.

## Versões

| O quê | Formato | Exemplo | Regra |
| --- | --- | --- | --- |
| Firmware | `2.0.0-etapa.N` até o lançamento (correção: `2.0.0-etapa.N.1`); lançamento = `2.0.0`; jornada = `2.1.0`; entre pessoas = `2.2.0`. Fica em `PROJECT_VER` (`firmware/CMakeLists.txt`) e aparece no monitor ao ligar. As versões antigas `0.N.x` valem como `2.0.0-etapa.N.x` (ex.: `0.7.1` = `2.0.0-etapa.7.1`) | `2.0.0-etapa.1` = etapa 1 | Uma tag no GitHub por versão aprovada. O 2 vem da v2 (a v1 foi o XiaoZhi) |
| Sorteio | `G1` | — | Congela no lançamento; nunca muda depois |
| Pacote da espécie | `Ed1` | — | Congela no lançamento da edição |
| Contratos (C1–C6) | `v1`, `v2` | — | Campo novo só no fim, com a versão subindo |
| Nebulosa usada | Tag do repositório dela | `v1.0.0` | Trocar é uma linha; roda o teste dourado antes |
| Web app | Repositório próprio, mesma regra de tags | — | Usa a mesma versão dos contratos que o firmware |

## Testes

| Nível | O que confere | Quando | Estado |
| --- | --- | --- | --- |
| No PC (host) | Desenho e lógica rodando fora da placa, comparados com imagens de referência | Cada mudança | Etapa 1: quadro conferido à mão (`firmware/docs/etapa1-previa.png`). Etapa 2: automático, `firmware/testes/pc/rodar.ps1` (desenhador contra conta exata e contra o editor) |
| Compilação automática | O firmware compila para a dev240 (e depois para a ws146c) num servidor do GitHub, com a imagem oficial do ESP-IDF | Cada envio | A criar na etapa 2 (GitHub Actions, grátis em repositório público) |
| Vetores dos contratos | Mesmo código AB = mesmo rosto, mesmo carimbo, no C++, no navegador e no Worker | Cada mudança em `contracts/` | C1 e C7: `contracts/conferir.py` e `teste_contratos` (no `rodar.ps1`), desde a 2.0.0-etapa.8.2. Navegador e Worker: a criar |
| Teste dourado da Nebulosa | 1.000 DNAs 100% iguais entre o editor e a placa | Antes de trocar a versão da Nebulosa ou de lançar | Etapa 6 |
| Na placa | O portão da etapa, conferido pelo Raphael | Fim de cada etapa | Etapa 1 aprovada em 09/12/2026 |
| Medições | Bateria, quadros por segundo, alcance do rádio, temperatura no ninho | Etapas 7 e 8 e antes do lançamento | Planejado |

## Repositórios

| Repositório | Conteúdo |
| --- | --- |
| `lama-av/astral-boy-v2-firmware` | Firmware, contratos (fonte da verdade), ferramentas de bancada, toda a documentação do produto |
| Repositório do web app (a criar) | Site, Worker e banco; usa os contratos por versão marcada |
| `lama-av/Nebulosa-motor-de-rostos-` | Motor de rostos e editor |
| `lama-av/astral-boy` | v1 (XiaoZhi), só documentação; não mexer |
