# Handoff de contratos: código do nativo (C1) e registro do bichinho (C7)

- **De:** planejador (Claude, conversa Back end / Firmware). **Para:** agente de código do firmware.
- **Data:** 10/12/2026. **Versão base:** `2.0.0-etapa.7.5` (linha "Versão" do `HANDOFF.md` em 10/12).
- **Aprovação:** as 5 propostas de 10/12 foram aprovadas pelo Raphael em 10/12/2026 (cartão de decisão). Este documento detalha as propostas 2 (registro de 32 bytes) e 3 (código do nativo).
- **Afeta o firmware?** Sim. É trabalho novo (C++ puro, testado no PC), sem mudar o que já existe. Não mexe no motor nem no `SPECIES0`.
- **Onde guardar:** os contratos ficam em `contracts/` (como manda o `PROCESSO.md`), com os vetores em arquivos de texto que o C++, o site e a bancada leem.

Etiquetas: `DECIDIDO` = programar. `PROPOSTA` = programar como constante com nome, fácil de trocar. `EM ABERTO` = não programar ainda.

---

## 1. Ordem do trabalho enquanto o hardware não chega — DECIDIDO

1. Contratos com vetores (este documento: C1 nativo + C7 registro).
2. Memória da coleção (Constelação) na flash, usando o C7.
3. Telas Rosto / Constelação / Eu simuladas pelo monitor serial.
4. Fila do ninho, ainda sem Wi-Fi.

C3 (carimbo do dono), C4 (QR), C5 (pacote de Encontros) e C6 (backup USB) vêm num próximo handoff.

## 2. C1: código AB — DECIDIDO (sem mudança)

Continua exatamente como está em `nebulosa/sorteio.cpp`: DNA de 32 bits → 8 dígitos hex maiúsculos → `AB-XXXX-XXXX-C`. O verificador `C` é `B32[soma(dígito_i × (i+1)) mod 32]`, com `B32 = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"`. Conferido: `3F9C21E7` → `P`, `32CDD785` → `A`, `3CA7D1D0` → `Q`.

## 3. C1: DNA do nativo — DECIDIDO

**Função** (a mesma na placa, no site em JavaScript com BigInt e na bancada em Python):

1. Monte os bytes, nesta ordem:
   - `"AB1N"` em ASCII (4 bytes; separa o nativo das outras sementes);
   - o MAC de fábrica, 6 bytes, na ordem que `esp_efuse_mac_get_default()` devolve (`mac[0]` primeiro);
   - `linha` (1 byte): 0 = PETG, 1 = resina (o mesmo índice de `Edicao` no `sorteio.h`);
   - `pacote` (1 byte): 1 = `Ed1`;
   - `tentativa` (1 byte): normalmente 0.
2. `h = FNV-1a 64` sobre esses bytes (início `0xCBF29CE484222325`, primo `0x100000001B3`; o mesmo de `sortear_codigo()` no `main.cpp`).
3. `h = fmix64(h)`, o finalizador do MurmurHash3:
   `h ^= h>>33; h *= 0xFF51AFD7ED558CCD; h ^= h>>33; h *= 0xC4CEB9FE1A85EC53; h ^= h>>33`.
   Por que: placas do mesmo lote têm MACs em sequência, e o FNV sozinho deixaria os DNAs parecidos. O `fmix64` espalha a mudança por todos os bits.
4. `DNA = (h XOR (h >> 32))` com os 32 bits de baixo.

**Tentativa e reserva (proposta 4, aprovada):** se o DNA cair na lista reservada do pacote `Ed1` (os 12 amigos) ou repetir um nativo já montado, a bancada sobe a `tentativa` (1, 2…) e recalcula. A bancada guarda a lista dos nativos montados num arquivo no PC do Raphael, sem servidor.

- **Onde mora a tentativa (PROPOSTA):** num bloco de eFuse de usuário, queimado pela bancada, para nunca se perder num apagamento da flash. Na dev240 vale 0.
- **Lista reservada (PROPOSTA):** campo novo no pacote `Ed1`, `reservados[]`, vazio até o Raphael desenhar os 12 amigos.

**Vetores:**

| MAC | linha | pacote | tentativa | bytes de entrada (hex) | h depois do fmix64 | DNA | Código |
|---|---|---|---|---|---|---|---|
| 00:00:00:00:00:00 | 0 | 1 | 0 | `4142314E000000000000000100` | `C893CC7D140BB9A3` | `DC9875DE` | `AB-DC98-75DE-C` |
| 24:0A:C4:12:34:56 | 0 | 1 | 0 | `4142314E240AC4123456000100` | `11CF13829715E515` | `86DAF697` | `AB-86DA-F697-9` |
| 24:0A:C4:12:34:56 | 1 | 1 | 0 | `4142314E240AC4123456010100` | `19E3D0A3999BA694` | `80787637` | `AB-8078-7637-H` |
| 24:0A:C4:12:34:56 | 0 | 1 | 1 | `4142314E240AC4123456000101` | `9AF0D84FA14DE1B0` | `3BBD39FF` | `AB-3BBD-39FF-M` |
| F4:12:FA:AB:CD:EF | 1 | 1 | 0 | `4142314EF412FAABCDEF010100` | `D680937A4EF789D5` | `98771AAF` | `AB-9877-1AAF-9` |

**Portão na placa:** o comando novo `nativo` mostra o MAC da placa e o código do nativo dela. O Raphael confere que o mesmo MAC, rodando a conta no PC (teste de vetores), dá o mesmo código. A feature de teste do BOOT continua como está; o nativo só substitui o bichinho de teste no lançamento.

## 4. Id curto do aparelho (para o campo "origem") — DECIDIDO

`origem = DNA da mesma conta`, com entrada `"AB1A"` + MAC (10 bytes, sem linha, pacote nem tentativa).
Vetor: MAC `24:0A:C4:12:34:56` → `E2C67356`.

## 5. C1: semente do ovo — PROPOSTA (camada v2.1)

Bytes: `"AB1O"` + MAC (6) + `pacote` (1) + número do ovo (`uint16` little-endian) + 64 bits aleatórios do hardware (`uint64` little-endian). Depois o mesmo FNV-1a 64 → `fmix64` → dobra para 32 bits. Se cair na lista reservada, sorteia outros 64 bits.

| MAC | pacote | nº do ovo | aleatório | DNA | Código |
|---|---|---|---|---|---|
| 24:0A:C4:12:34:56 | 1 | 1 | `0000000000000000` | `D8753481` | `AB-D875-3481-D` |
| 24:0A:C4:12:34:56 | 1 | 2 | `0123456789ABCDEF` | `B7C22342` | `AB-B7C2-2342-D` |

Filhos (cruzamento, camada v2.2): **EM ABERTO**.

## 6. C7: registro do bichinho, 32 bytes — DECIDIDO

É um registro por rosto na Constelação: os seus (coloridos) e os conhecidos (cinza). Todos os números são little-endian. Contrato novo, `v1`. Campo novo só nos bytes reservados, com `formato` subindo.

| Byte | Tam. | Campo | Valores |
|---|---|---|---|
| 0 | 1 | `formato` | 1 |
| 1 | 1 | `tipo` (como nasceu) | 0 nativo, 1 ovo, 2 filho, 3 amigo da jornada |
| 2 | 1 | `flags` | bit0 é meu (pode virar rosto); bit1 é o rosto ativo; bit2 já subiu ao servidor; bit3 veio por troca; bits 4–7 reservados (0) |
| 3 | 1 | `linha` | 0 PETG, 1 resina |
| 4 | 1 | `pacote` | 1 = `Ed1` |
| 5 | 1 | `arquetipo` | índice na lista de arquétipos do pacote (a ordem congela com o `Ed1`) |
| 6 | 1 | `extra` | ovo: 0 comum, 1 raro, 2 lendário (PROPOSTA); outros tipos: 0 |
| 7 | 1 | `evento` | 0 = nenhum; senão, id do evento onde nasceu ou foi encontrado |
| 8 | 4 | `dna` | `uint32` |
| 12 | 4 | `data` | segundos Unix UTC (`uint32`): quando nasceu ou, se conhecido, o primeiro encontro |
| 16 | 4 | `pai_a` | DNA do pai A (0 = sem pai) |
| 20 | 4 | `pai_b` | DNA do pai B (0 = sem pai) |
| 24 | 4 | `origem` | id curto do aparelho onde nasceu (seção 4); 0 se desconhecido |
| 28 | 2 | `contador` | conhecido: número de reencontros; ovo: número do ovo; outros: 0 |
| 30 | 2 | reservado | 0 |

Não entra no registro o que se recalcula: rosto, raridade, personalidade e cores saem do `dna` + `linha` + `arquetipo` + `pacote`. O nome fica no site.

**Vetores** (bytes em hex, na ordem 0 → 31):

1. **Nativo, meu, ativo.** MAC `24:0A:C4:12:34:56`, PETG, `Ed1`, arquétipo 3, nascido em 10/12/2026 10:53:20 UTC (`1796900000`):
   `01 00 03 00 01 03 00 00 97 F6 DA 86 A0 84 1A 6B 00 00 00 00 00 00 00 00 56 73 C6 E2 00 00 00 00`
2. **Ovo nº 2, raro, meu, não ativo.** Mesmo aparelho, arquétipo 2, chocado em 11/12/2026 14:40:00 UTC (`1797000000`):
   `01 01 01 00 01 02 01 00 42 23 C2 B7 40 0B 1C 6B 00 00 00 00 00 00 00 00 56 73 C6 E2 02 00 00 00`
3. **Conhecido** (o nativo de outra pessoa, `AB-3F9C-21E7-P`, resina, arquétipo 5), encontrado em 11/12/2026 00:46:40 UTC (`1796950000`), origem `11223344`, 3 reencontros:
   `01 00 00 01 01 05 00 00 E7 21 9C 3F F0 47 1B 6B 00 00 00 00 00 00 00 00 44 33 22 11 03 00 00 00`

**Portão:** o teste no PC grava e lê os 3 vetores byte a byte. Na placa, gravar 300 registros na flash, desligar no meio de uma gravação e religar: a Constelação volta inteira, sem registro pela metade.

## 7. Congelar o G1 — DECIDIDO

Congela antes da primeira bancada de produção, com os 12 amigos desenhados e a lista reservada preenchida. É o mesmo marco do C1 do nativo, que também não muda depois.

## 8. EM ABERTO: DNA repetido entre ovos e filhos

Com 32 bits, repetir é raro numa tiragem (cerca de 0,01% em 1.000 nativos), mas ovos e filhos somam muito mais. Com uns 50 mil bichinhos no total, a chance de existir pelo menos um par repetido passa de 25%. Hoje a Bíblia trata "DNA repetido" no servidor como sinal de cópia, o que recusaria um bichinho legítimo.

**Recomendação para o Raphael decidir:** só o nativo precisa ter DNA único, e isso a bancada garante pela tentativa. Para ovos e filhos, o servidor identifica o bichinho por `dna` + `origem` + `contador`. Um DNA repetido vindo de outro aparelho, com assinatura válida, vira um "gêmeo" raro, e não uma cópia. Cópia continua sendo o mesmo registro vindo de dois aparelhos diferentes.

**Afeta o firmware agora?** Não, só a fila do ninho e o servidor.

## 9. EM ABERTO: nativo do Kit Maker

O código `MK-…` do Kit Maker usa outra semente? Fica para o handoff do C3/C4.
