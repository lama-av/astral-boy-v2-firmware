# ADR-005: Conta e procedência

**Status:** Aceito
**Data:** 09/12/2026
**Decide:** Raphael
**Revisa:** ADR-002 (que dizia "sem login por e-mail no lançamento" e "o servidor não guarda histórico de donos")

## Contexto

Sem conta, perder o celular ou revender o toy deixava o bichinho preso a um cookie, e o "Liberar pelo toy" deixava quem roubasse o aparelho soltar o bichinho. A coleção nova (ovos, filhos, troca) também precisa de uma história confiável de cada bichinho.

## Decisão

- O toy funciona sem conta. A conta só serve para ser dono no site.
- Login pelo Firebase Authentication (Google ou link no e-mail; grátis até 50 mil usuários ativos por mês). Apple fica fora (custa US$ 99 por ano). O Worker só confere o token do Firebase.
- Reivindicar: logado, digitar ou ler pelo QR o código de dono da tela. O código prova que a pessoa está com o toy; a conta prova quem ela é depois.
- Liberar só no site, logado. O toy não tem botão Liberar.
- Toy perdido: marcar no site; ovos e filhos podem mudar para um toy novo da mesma conta; o nativo fica preso ao toy dele.
- Histórico no D1, um registro por acontecimento, nunca apagado; o dono atual sai dele.
- Procedência pública: origem, criado por, pais, dono atual por apelido (opcional), número de donos; nomes antigos nunca aparecem.

## Tabelas D1

bichinhos, aparelhos (chave pública, ativo ou perdido), contas (Google ou e-mail, apelido), histórico, eventos e selos.

## Consequências

- Fica mais fácil: celular perdido, revenda, roubo do toy, censo, fraude e trocas pela metade.
- Fica mais difícil: passa a existir dado pessoal (e-mail), então a página de privacidade precisa dizer o que é guardado.
- O firmware não muda quanto ao histórico: guarda só origem e pais.
