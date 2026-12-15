# C1: código AB e sementes

## Código AB

DNA de 32 bits, em 8 dígitos hexadecimais maiúsculos: `AB-XXXX-XXXX-C`. O verificador é `C = B32[soma(dígito_i × (i+1)) mod 32]`, com `i` de 0 a 7 e `B32 = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"`.

## A conta de todas as sementes

1. `h` = FNV-1a de 64 bits sobre os bytes de entrada (início `0xCBF29CE484222325`, primo `0x100000001B3`).
2. `h = fmix64(h)`: `h ^= h>>33; h *= 0xFF51AFD7ED558CCD; h ^= h>>33; h *= 0xC4CEB9FE1A85EC53; h ^= h>>33`.
3. `DNA` = os 32 bits de baixo de `h XOR (h >> 32)`.

Tudo em 64 bits sem sinal (no JavaScript, `BigInt` com `& 0xFFFFFFFFFFFFFFFFn` depois de cada multiplicação).

## Entradas

O MAC é o de fábrica, na ordem de `esp_efuse_mac_get_default()`. Números de mais de um byte são little-endian.

| Semente | Bytes | Estado |
| --- | --- | --- |
| Nativo | `"AB1N"` + MAC (6) + linha (1) + pacote (1) + tentativa (1) | Decidido |
| Id do aparelho (`origem`) | `"AB1A"` + MAC (6) | Decidido |
| Ovo | `"AB1O"` + MAC (6) + pacote (1) + nº do ovo (2) + aleatório (8) | Proposta, v2.1 |
| Filho | | Em aberto, v2.2 |

- `linha`: 0 PETG, 1 resina. `pacote`: 1 = `Ed1`.
- `tentativa`: 0, a não ser que o DNA caia na lista reservada ou repita um nativo já montado. Aí a bancada sobe para 1, 2… Onde ela fica guardada (proposta: eFuse) e a lista reservada ainda não existem no firmware, que usa 0.

Vetores: [`vetores/c1.txt`](vetores/c1.txt).
