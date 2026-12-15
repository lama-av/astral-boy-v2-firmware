# C7: registro do bichinho

32 bytes por rosto da Constelação: os seus e os conhecidos. Números little-endian. Formato 1.

| Byte | Tam. | Campo | Valores |
| --- | --- | --- | --- |
| 0 | 1 | `formato` | 1 |
| 1 | 1 | `tipo` | 0 nativo, 1 ovo, 2 filho, 3 amigo da jornada |
| 2 | 1 | `flags` | bit0 é meu; bit1 rosto ativo; bit2 já subiu ao servidor; bit3 veio por troca; bits 4–7 reservados (0) |
| 3 | 1 | `linha` | 0 PETG, 1 resina |
| 4 | 1 | `pacote` | 1 = `Ed1` |
| 5 | 1 | `arquetipo` | índice na lista do pacote |
| 6 | 1 | `extra` | ovo: 0 comum, 1 raro, 2 lendário (proposta); outros: 0 |
| 7 | 1 | `evento` | 0 = nenhum |
| 8 | 4 | `dna` | |
| 12 | 4 | `data` | segundos Unix UTC: nascimento ou primeiro encontro |
| 16 | 4 | `pai_a` | 0 = sem pai |
| 20 | 4 | `pai_b` | 0 = sem pai |
| 24 | 4 | `origem` | id do aparelho (C1); 0 = desconhecido |
| 28 | 2 | `contador` | conhecido: reencontros; ovo: número do ovo; outros: 0 |
| 30 | 2 | reservado | 0 |

**Ao ler:** recuse o registro se o `formato` não for 1, se `tipo` ou `linha` estiverem fora da tabela ou se algum campo reservado não for 0. Flash apagada (tudo `FF`) também é recusada. `pacote` e `arquetipo` não são conferidos aqui, porque dependem do pacote carregado.

O registro não tem soma de verificação: quem grava na flash é que precisa garantir que um registro pela metade não seja lido como bom.

Vetores: [`vetores/c7.txt`](vetores/c7.txt).
