# Handoff de 15/12/2026 para o firmware: idade conta só o tempo ligado

- **De:** planejador do firmware, repassando decisão da Eletrônica. **Para:** agente de código do VS Code.
- **Data:** 15/12/2026. **Versão base:** `2.0.0-etapa.8.4`.
- **Fonte:** decisão do Raphael de 15/12, registrada em `Eletronica/decisoes.md` na pasta do projeto.
- **Afeta o firmware?** Sim: um relógio de vida novo (C++ puro, testável no PC), gravação na NVS e o caminho de bateria baixa. Não mexe no motor nem nos contratos C1/C7.

Legenda: `DECIDIDO` = implementar · `PROPOSTA` = constante com nome, fácil de trocar · `EM ABERTO` = não implementar ainda.

## 1. Relógio de vida — DECIDIDO

- A idade do bichinho e o marco de 100 dias contam **só o tempo em que o toy está ligado ou em repouso** (sono profundo). Desligado ou sem bateria, ele dorme e não envelhece.
- Não depende do relógio de calendário (RTC), de bateria de backup nem de Wi-Fi.
- O firmware soma esse tempo num contador próprio, o "tempo de vida" (`uint32`, em segundos; dá para 136 anos).
- **Gravação na NVS:** uma vez por hora (PROPOSTA: `GRAVA_VIDA_S = 3600`, faixa 900 a 3600 s). Grave também antes de entrar em sono profundo, ao desligar pelo PWR e ao chegar nos 5% de bateria. Assim, um corte seco de energia perde no máximo 1 hora.
- **Desgaste da flash:** 24 gravações por dia numa chave só da NVS é pouco, porque a NVS espalha as gravações. Não precisa de cuidado extra.

## 2. Contar o tempo em repouso — DECIDIDO (confirmado com a Eletrônica em 15/12)

No sono profundo, o processador para. Ao acordar, some o tempo dormido, medido assim:

1. **Referência principal: o PCF85063 da Waveshare.** Ele fica no trilho 3V3, que continua ligado no sono profundo enquanto a LiPo estiver acima do corte. Conta com cristal de 32,768 kHz, que erra só poucos ppm. Leia a hora dele ao dormir e ao acordar, e use a diferença.
2. **A hora do PCF não precisa ser a data real.** Qualquer época serve, porque só a diferença importa. Por isso, continua sem Wi-Fi.
3. **Confira o flag OS (oscillator stop) do PCF85063** antes de confiar na leitura. Ele vem ligado depois de uma perda de energia, como bateria cortada sem backup. Se estiver ligado:
   - use o timer do RTC do ESP32-S3, se o ESP também dormiu;
   - senão, recomece do que está salvo na NVS;
   - em qualquer caso, zere o flag e acerte uma época nova no PCF.
4. **Reserva: o timer do RTC do próprio ESP32-S3.** Ele usa um oscilador RC interno, que pode errar alguns por cento com a temperatura.

Na dev240 não tem PCF85063, então só a reserva vale lá.

## 3. Bateria em 5% — DECIDIDO

- Ao chegar nos **5%** (PROPOSTA, faixa 3 a 8%), grave o tempo de vida e entre em sono profundo, em vez de desligar.
- Acorda ao ligar o carregador ou ao apertar o PWR.
- O consumo da Waveshare dormindo ainda vai ser medido (pendência da Eletrônica). Se ele esvaziar a bateria até o corte, o bichinho para de envelhecer nesse ponto, o que está de acordo com a regra.

## 4. Idade de cada bichinho — EM ABERTO (proposta pronta)

O C7 guarda a data de calendário (`data`), mas não o tempo de vida em que o bichinho nasceu, e os bytes reservados (2) não bastam para isso.

**Proposta, sem mudar o C7:** uma tabela à parte na NVS da coleção, "nascimento em tempo de vida" (`uint32` por registro, ligado ao mesmo índice). Assim:
- a idade de um bichinho é `tempo de vida atual - nascimento`;
- o nativo nasce no tempo de vida 0;
- ovos e filhos nascem no tempo de vida do momento em que chocam ou nascem.

Os marcos do Diário (7, 30 e 100 dias) usam essa idade.

## Portões

| Conferir | Como |
|---|---|
| Conta só o tempo ligado | Comando `vida` mostra o tempo de vida. Ligar 10 min, desligar 10 min, ligar: mostra ~10 min, não ~20 |
| Repouso conta | Forçar sono profundo por 5 min (comando de teste): ao acordar, o tempo de vida subiu 5 min (±2 s na Waveshare, com o PCF; ±10% na dev240) |
| Não perde mais de 1 h | Desligar no seco depois de 2 h ligado: ao religar, mostra pelo menos 1 h |
| 5% | Simular bateria em 5% (comando de teste): grava e dorme; ligar o carregador acorda e a contagem continua |
