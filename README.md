# Astral Boy v2

Companheiro colecionável de bolso: um rosto vivo numa tela redonda que sente toque, presença, luz, som e movimento, e encontra outros Astral Boys pelo rádio. Não fala, não grava voz e só se conecta à internet no ninho, para receber atualizações.

Este repositório junta tudo que é do produto: firmware, site, API e ferramentas de bancada. Repositório: https://github.com/lama-av/astral-boy-v2-firmware · v1 (documentação): https://github.com/lama-av/astral-boy

O motor de rostos (Nebulosa) vive num repositório próprio: [lama-av/Nebulosa-motor-de-rostos-](https://github.com/lama-av/Nebulosa-motor-de-rostos-).

## Estado

| Parte | Estado |
| --- | --- |
| `firmware/` | `2.0.0-etapa.12`, em teste na Waveshare 1.46C e na dev240: rosto, Constelação, encontros pelo rádio, jornada de passos e cristais (ver `HANDOFF.md` e `docs/relatorio-firmware-1612.md`) |
| Web app e Worker | Repositório separado, a criar |
| `tools/` | Planejado (script de bancada) |
| `contracts/` | C1 (código do nativo) e C7 (registro de 32 bytes) prontos, com vetores; C2 a C6 planejados |

## Começar

- **Gravar o firmware:** `firmware/README.md`
- **Entender o sistema:** `docs/ARQUITETURA.md` (back-end e firmware) e `docs/FRONTEND.md` (interfaces)
- **UX e UI:** `docs/ux/`
- **Por que cada coisa é assim:** `docs/DECISOES.md` e `docs/adr/`
- **O que vem depois:** `docs/ROADMAP.md`
- **Onde paramos:** `HANDOFF.md`
- **Como o trabalho anda (tarefas, versões, testes):** `docs/PROCESSO.md`
- **Regras para agentes de código:** `CLAUDE.md`

## Pastas (planejadas)

```
contracts/   formatos C1–C7, documentação e vetores de teste
firmware/    projeto ESP-IDF (placas, serviços, app)
tools/       script de bancada, gerador de chaves, farol de evento
docs/        arquitetura, decisões, roadmap, imagens
```

O site, o Worker e o banco ficam num repositório separado (a criar), que usa os contratos daqui por versão marcada.

## Licença

MIT. Código copiado da v1 que veio do XiaoZhi mantém o aviso de copyright original (Shenzhen Xinzhi Future Technology, MIT).

Autor: Raphael Magalhães (LAMA).
