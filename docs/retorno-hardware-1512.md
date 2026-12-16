# Retorno do firmware para a equipe: bateria, shield e dormir (15/12/2026, revisto em 16/12/2026)

- **De:** agente de código do firmware. **Para:** Eletrônica, case, UX e planejador.
- **Situação:** o Raphael escolheu **dormir em vez de desligar**, porque o case não tem botão. **Atualização: a equipe decidiu que o toy terá bateria.** O shield ainda está em decisão. **O relógio terá uma bateria só dele** (LIR1240 no conector J2). A comparação abaixo fica como registro.

## Resumo

1. **Dormir sem botão é possível com ou sem bateria.** A primeira parte já roda na placa: depois de 5 min sem toque, movimento ou música, a tela fica preta e apaga. Só o toque acorda (decisão do Raphael).
2. **Sem bateria, tirar da tomada desliga o toy na hora.** Com a bateria do relógio, a hora e a idade continuam; sem ela, ele perde a hora e retoma o último horário guardado (até 15 min atrás). Dormir não evita isso.
3. **O shield não é necessário para dormir.** O toque vem da própria Waveshare.
4. **O toque não acorda o toy do sono profundo.** Testado com o dedo: só o PWR acordou. O toque e a tela são o mesmo chip, e ele para quando a imagem desliga. Por isso o cochilo agora é um **sono leve** (versão 9.10), com a tela ligada, preta e sem luz. Falta medir quanto gasta.

## O que muda em cada caminho

| | Com bateria | Sem bateria |
| --- | --- | --- |
| Tirar do USB | Continua vivo | Desliga na hora |
| Hora | Mantida enquanto houver carga | Perdida a cada corte, a não ser com a bateria só do relógio ou acertando pelo Wi-Fi |
| Idade do bichinho | Conta o tempo real, com a bateria do relógio | Igual, com a bateria do relógio |
| Dormir | Necessário para a carga durar | Dispensável: basta apagar a tela |
| Sono nos 5% | Feito, falta testar com a bateria | Sai do projeto |
| Levantar para ver a hora, encontros, chaveiro | Funcionam na rua | Só com o cabo ou um power bank |

Sem bateria, o toy vira um bichinho de mesa. Vale a UX rever os gestos pensados para a mão e para a rua.

## O que sabemos da placa

| Ponto | Como sabemos |
| --- | --- |
| Dormindo, o relógio e o tempo de vida continuam certos: 298 s dormidos, 298 s contados | Testado na placa, pelo USB |
| Sem energia, o relógio perde a hora | Visto várias vezes na placa |
| A placa tem conector para uma bateria só do relógio | Documentação da Waveshare |
| O toque para quando a imagem da tela desliga e, por isso, não acorda o chip do sono profundo | Testado com o dedo e medido no GPIO 4 |
| No sono leve, com a tela ligada e preta, o toque continua vivo e o chip dorme cerca de 95% do tempo | Medido na placa, pelo USB |
| Endereços I2C em uso: 0x20, 0x51, 0x53 (toque) e 0x6B. Nenhum bate com os do shield | Lido na placa |
| O sensor de movimento passa pelo expansor (EXIO4 e EXIO5), então não acorda o chip diretamente | Documentação da Waveshare, e conclusão nossa |
| Consumo dormindo | **Ninguém mediu.** Não achamos número publicado para esta placa |

**Consequência:** para acordar com o toque, a tela precisa ficar ligada, mesmo preta. Se o consumo for alto demais, a saída é outra peça que acorde o chip num pino direto, como um botão ou um sensor de toque separado. Com a tela apagada, levantar o toy para ver a hora não funciona: é preciso tocar antes.

## Cuidados com um case sem botão

- **Travou, como reinicia?** Com bateria e sem botão, não há como cortar a energia. O case precisa de um furo para clipe no botão PWR ou RESET, ou de outro jeito de desligar a bateria.
- **Guardado ou no transporte:** com bateria, ele continua gastando enquanto dorme. É preciso um modo de envio que desligue de verdade.
- **Gravar o firmware:** se o chip não responder pelo USB, é preciso alcançar o botão BOOT.

## Tela: marca temporária

A Waveshare guarda uma marca fraca da imagem que ficou muito tempo parada, mais visível em tons escuros. Conferimos que ela não vem do desenho. A marca troca com o bichinho, então é temporária. O cochilo deixa a tela preta e ajuda a evitar, mas ainda não sabemos se basta. Vale a Eletrônica comparar com outra unidade antes de comprar em lote.

## O que precisamos de cada um

| Quem | Pergunta |
| --- | --- |
| Eletrônica | Há um pino que diga ao chip que o carregador foi ligado? Hoje o firmware desconfia pela tensão da bateria, a cada 2 min, só no sono dos 5% |
| Eletrônica | A bateria tem corte próprio quando esvazia? O firmware dorme nos 5%, mas o sono ainda gasta |
| Eletrônica | Medir o consumo com a tela acesa, no sono leve (comando `leve <segundos>`) e no sono profundo (`dormir <segundos>`) |
| Case | Furo de reset e acesso ao BOOT, se não houver botão |
| UX | 5 min até o cochilo está bom? É o mesmo para o toy na tomada e na bateria? |
| UX | O "modo chaveiro" previa acordar com um chacoalhão forte. Com a decisão de acordar só no toque, ele sai? |
| UX | Na bolsa, o balanço adia o cochilo e um toque sem querer acende a tela. O que fazer sem o sensor de luz? |

## Recomendação do firmware

A prioridade é medir o consumo no sono leve: ele decide quantos dias o toy aguenta parado e se dá para acordar pela própria tela ou se é preciso outra peça. O furo de reset no case passa a ser importante, porque sem botão não há outro jeito de destravar o toy.
