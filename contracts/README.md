# Contratos

Formatos que o firmware, o site e a bancada precisam entender do mesmo jeito. Os vetores em `vetores/` são a referência: cada programa lê os mesmos arquivos e tem que dar o mesmo resultado.

| Contrato | O que é | Estado |
| --- | --- | --- |
| [C1](C1-codigo.md) | Código AB, DNA do nativo, id do aparelho e semente do ovo | Nativo e id: decididos. Ovo: proposta (v2.1) |
| [C7](C7-registro.md) | Registro do bichinho, 32 bytes | Decidido, formato 1 |

C2 a C6 ainda não estão aqui. Origem: `docs/origem/handoff-contratos-1012.md`.

**Conferir no PC:** `python contracts/conferir.py` (Python, independente do firmware) e `firmware/testes/pc/rodar.ps1` (C++, o mesmo código da placa).

**Código do nativo de uma placa:** `python contracts/conferir.py nativo 24:0A:C4:12:34:56` e compare com o comando `nativo` no monitor serial.

Mudou um contrato? Mude o documento, os vetores e os dois programas juntos. O C1 do nativo congela com o `G1`, antes da primeira bancada de produção.
