# UX e UI do Astral Boy

Versões consolidadas e atualizadas dos documentos de UX. Quando um doc de origem e este repositório discordarem, **vale o repositório** (ele inclui decisões tomadas depois).

| Arquivo | Cobre |
| --- | --- |
| `toy.md` | Tela do toy: princípios, sentidos, estados emocionais, ciclo de vida, telas, Encontros, bichinhos, jornada |
| `web-app.md` | Web app: estratégia, fluxo, telas, tom de voz, métricas |
| `../FRONTEND.md` | Arquitetura de todas as interfaces |

## Documentos de origem

| Doc | Última versão | Link |
| --- | --- | --- |
| UX do toy: interações, ciclos e telas | 05/12/2026 | https://claude.ai/artifact/ASBAKG9FcDbnTfzJdiJyPV |
| Modo rave: o Artificial Life no toy | 05/12/2026 | https://claude.ai/artifact/UE9u3xHhem6rjbf75MnQNF |
| Encontros por ESP-NOW (seção "O que a pessoa vê") | 05/12/2026 | https://claude.ai/artifact/3rkuKsC78kSoNGHghaxtBS |
| Web App: UX, fluxo e wireframes | 29/11/2026 | https://claude.ai/artifact/UXkQ82UqmCDAuh1nbuHCyR |
| Bíblia do Produto (estados emocionais, canais) | 29/11/2026 | https://claude.ai/artifact/5tTppkA7oX84gx5czZ8Cjq |
| Nebulosa: UX do editor | — | https://claude.ai/artifact/EoNqvDFfxbnak5XznTNrDJ |

Para guardar uma cópia literal de um doc aqui, use o menu Exportar do doc (Markdown) e salve em `docs/ux/origem/`.

## O que mudou depois dos docs de origem

| Tema | Nos docs de origem | Vale agora |
| --- | --- | --- |
| Atualização | Só pela USB, "app nativo e Wi-Fi fora" | Wi-Fi sozinho no ninho; USB de reserva (08/12) |
| Espelho da Constelação | QR na tela do toy | Pelo Wi-Fi no ninho, se o dono ativar; QR fica como alternativa (08/12) |
| Login no web app | E-mail opcional | Sem e-mail; o celular que registrou é o dono (06/12) |
| Nome do bichinho | Dado no toy | Dado e trocado no site (06/12) |
| Celular perdido | Sem saída | Liberar pelo toy, no ninho (08/12) |
| Pomodoro, timer, horóscopo, calendário lunar, lua | Ainda aparecem em wireframes antigos | Cortados (05/12) |
| Navegação | Menu em roda ou céu em cima / Eu embaixo | Deslizes a partir das bordas (08/12): ver `toy.md` |
| Estrela viajante | Proposta de corte | Cortada (08/12) |
| Navegação, Constelação, jornada, conta, Liberar, rave, TTP223, NFC | — | Ver `../origem/handoff-biblia-0912.md` e `../DECISOES.md` (09/12) |
| Minijogos | Aparecem na lista de medalhas e em telas antigas | Viraram brincadeiras espontâneas (05/12) |

## Decisões de UX em aberto

| Tema | Pergunta | Proposta |
| --- | --- | --- |
| Medalhas ligadas a recursos cortados (Foco/pomodoro, Lunar) | Trocar por quê? | Rever a lista quando chegar na etapa de medalhas |
| Viagem pelo espaço (passos) | Virou a Jornada do zodíaco (09/12, ver `toy.md`); entra no lançamento ou por atualização? | Por atualização, depois do lançamento |
| Raridade dos ovos | Comum, raro e lendário? | Proposta: 1×, 3× e 6× os passos |
| Ovos guardados e limite por aparelho | Quantos? | Proposta: até 9 ovos; limite de bichinhos medido na placa |
| Jornada depois do 12º | Recomeça? | Proposta: sim, com metas fixas |
| Ninho e anel no rosto | Arranjo B ou pilha? Anel sempre visível? | Em aberto |
| Nomes das telas Jornada e Ninho | — | Em aberto |
| Telas laterais | Dão a volta nas pontas? Conteúdo do Eu? | Em aberto |
| Touch perto da borda | Ruído na 1.46C? | Medir na etapa 8 |
