# Front-end

Tudo que uma pessoa vê ou toca. São quatro interfaces, e todas falam a mesma língua visual: o rosto do bichinho primeiro, poucas palavras, as cores do DNA dele.

| Interface | Onde roda | Quem usa | Feita com |
| --- | --- | --- | --- |
| **Tela do toy** | ESP32-S3, tela redonda (412 px na Waveshare; 240 px na dev240) | Dono, todo dia | Firmware: Nebulosa + kit de UI próprio |
| **Web app** | Celular, no navegador (PWA) | Dono, curioso, comprador | Vite + TypeScript, Nebulosa em WebAssembly, Worker |
| **Página de Wi-Fi do toy** | Servida pelo próprio toy na rede dele | Dono, uma vez | HTML mínimo dentro do firmware |
| **Página de atualização USB** | Chrome/Edge no computador | Dono (reserva) e Kit Maker | Parte do web app, WebSerial |

O editor da Nebulosa é um quinto front-end, mas vive no repositório dele (ver `docs/UX-EDITOR.pdf` lá).

UX detalhada: `docs/ux/` (`toy.md`, `web-app.md`, `README.md` com as fontes e o que está em aberto).

## 1. Tela do toy

### Camadas (de baixo para cima)

| Camada | O que desenha | Quando |
| --- | --- | --- |
| Fundo | Cor de fundo do DNA, recorte redondo | Sempre |
| Rosto | Nebulosa: olhos, boca, traços raros, rubor | Sempre que não houver tela cheia |
| Efeitos de rosto | Lágrima, estrelinhas, zzz, coraçõezinhos | Por cima do rosto, durante uma reação |
| Sobreposições | Relógio (borda de cima ou virar), anel do ovo na borda, ícone de convite | Poucos segundos |
| Telas | Constelação, Astrolábio, tela Nebulosa, Eu, trocar rosto, card, nascimento, conectar Wi-Fi | Abertas pelo dono |
| Tela cheia | Brincadeira, encontro, cruzar ou trocar, chocou, transmissão (atualização) | Substitui o rosto inteiro |

Um **compositor** desenha as camadas ativas a cada quadro no quadro da PSRAM e manda só o que mudou para a tela. Uma camada nunca desenha direto na tela.

### Kit de UI próprio (sem LVGL)

A tela é redonda e quase sem texto, então os componentes são poucos e feitos para o círculo:

| Componente | Uso |
| --- | --- |
| Grade de rostinhos | Constelação e trocar rosto; tocar abre o card |
| Lista na borda | Ajustes no Eu |
| Anel de progresso | Ovo chocando (na tela Nebulosa e fininho na borda do rosto); barriga enchendo no carregador |
| Ícone | Menu, convites do filhote, estados do sistema |
| Texto curto | No máximo 3 palavras por vez, centralizado |
| Números grandes | Relógio (fonte `font_astral_digits_72` da v1, reaproveitada) |
| QR | Nascimento, código de dono, espelho |
| Controle de valor | Arco na borda para volume, sensibilidade |

Fonte: uma família arredondada em dois tamanhos, convertida em bitmap na compilação (a v1 já tinha a Fredoka convertida). Só português no lançamento.

### Entrada: gestos

O reconhecedor de gestos vive em `servicos/` e transforma toque, IMU e proximidade nos eventos que o comportamento entende.

| Gesto | Sensor | Vira |
| --- | --- | --- |
| Toque rápido | Touch | Cutucada (escala até irritado) |
| Deslizes no rosto | Touch | Carinho |
| Segurar e arrastar devagar | Touch | Olhos seguem o dedo |
| Dedo parado | Touch | Ronronar (nunca outro sentido) |
| Deslizar começando na borda | Touch | Cima: relógio; laterais: troca de tela; baixo: troca de rosto |
| Pegar, chacoalhar, virar, encostar | IMU | Despertar, tonto, relógio, brincadeira |
| Mão chegando, escuro, luz forte | VCNL4040 | Despertar, dormir, apertar os olhos |
| Passos | IMU | Jornada e ovo (v2.1) |
| Palma, música, silêncio | Microfone | Susto, dança, sono |

Na dev240, o módulo de toque (TTP223, só na protoboard) faz o papel do touch, o BOOT só faz nascer um bichinho novo (teste) e o monitor serial simula o resto.

### Saída: quatro canais, cada um com uma função

| Canal | Função | Nunca usar para |
| --- | --- | --- |
| Rosto | Emoção, a fonte principal | Texto, números, ícones de sistema |
| LED | Energia e humor de fundo | Notificação ou alerta |
| Vibração | Resposta ao toque ou ao movimento | Avisos aleatórios |
| Som | Momentos raros | Ruído constante |

### Navegação

Deslizes que começam na borda: cima mostra o relógio; laterais trocam entre Rosto, Constelação, Astrolábio, Nebulosa e Eu, dando a volta (na v2.0 só Rosto, Constelação e Eu), com a tela encolhendo até um pontinho; baixo troca de rosto. O meio da tela é sempre carinho. Sem menu radial nem menu de cima. Detalhes em `ux/toy.md`.

Tudo começa e termina no rosto. Estados automáticos (dormir, dança, marco, medalha) interrompem só o rosto, nunca uma tela aberta pelo dono. 8 s sem toque volta ao rosto. O mapa de estados está na aba Sistemas em detalhe do doc de arquitetura.

### Telas

| Tela | Entra | Sai |
| --- | --- | --- |
| Ovo | Antes da primeira carga | Plugar no carregador |
| Nascimento | Primeira carga | Fim da animação; mostra código de dono e QR |
| Rosto | Padrão | — |
| Dormindo | Escuro e sozinho | Luz, presença, toque |
| Comendo | Plugou | Tirou |
| Transmissão | Atualizando no ninho | Fim da atualização |
| Brincadeira | Encostou ou chegou muito perto de outro | Fim da cena ou afastou |
| Relógio | Borda de cima ou virar o aparelho | 3 s |
| Constelação | Lateral | 8 s sem toque |
| Astrolábio, Nebulosa (v2.1) | Lateral | 8 s sem toque |
| Eu | Lateral | 8 s sem toque |
| Trocar rosto | Borda de baixo | Escolheu ou 8 s |
| Chocou (v2.1) | Ovo completou | Fim da animação |
| Conectar ao Wi-Fi | Eu → Conectar | Celular enviou a senha, ou 5 min |

### Pastas no firmware

```
firmware/app/ui/        compositor, telas, kit de UI
firmware/app/estados/   máquina de estados do bichinho
firmware/servicos/gestos/
firmware/servicos/portal/   página de Wi-Fi servida pelo toy
firmware/dados/fontes/  fontes em bitmap
```

## 2. Web app

### Páginas

| Página | Endereço | Quem vê |
| --- | --- | --- |
| Ainda não nasceu | `/b?id=<adesivo>` sem bichinho | Qualquer um |
| Página do bichinho | `/b?id=<adesivo>` ou `/a/<codigo>` | Qualquer um |
| Registrar (lê o QR) | `/q#<bytes>` e `/registrar` | Quem está com o toy |
| Card holográfico | `/a/<codigo>/card` | Qualquer um |
| Figurinhas | `/a/<codigo>/figurinhas` | Qualquer um |
| Constelação (espelho) | `/a/<codigo>/constelacao` | Público se o dono ativou |
| Entrar (Google ou link no e-mail) | `/entrar` | Qualquer um |
| Meus bichinhos (nome, liberar, perdido) | `/meus` | Dono logado |
| Procedência | na página do bichinho | Qualquer um |
| Censo | `/censo` | Qualquer um |
| Evento | `/e/<evento>` | Dono |
| Atualizar pela USB | `/atualizar` | Dono, no computador |
| Privacidade | `/privacidade` | Qualquer um |

### Arquitetura

- **Sem framework:** Vite + TypeScript, um módulo por página, roteador simples pelo endereço.
- **Rosto:** a mesma Nebulosa do toy, compilada em WebAssembly; o rosto da página é o rosto do toy.
- **Estado:** só o que a página precisa. Login pelo Firebase Authentication (Google ou link no e-mail; sem Apple); o Worker só confere o token.
- **Offline:** service worker guarda o site e a última ficha vista.
- **Tema:** fundo quase preto azulado; a cor de destaque é a cor favorita do bichinho (do DNA), ajustada para contraste 4,5:1.
- **Fontes:** uma arredondada para títulos e nomes, uma sem serifa neutra para texto, uma monoespaçada para códigos.

## 3. Página de Wi-Fi do toy

O toy abre uma rede `AstralBoy-XXXX` por até 5 minutos e serve uma página única: lista de redes, senha, Salvar. Precisa caber em poucos KB dentro do firmware, funcionar no iPhone e no Android (abre sozinha como portal cativo) e usar as mesmas cores do web app.

## 4. Página de atualização USB

Dentro do web app, só no computador (WebSerial). Segue o protocolo da aba Sistemas em detalhe: OLA → backup → relógio → firmware em blocos → confirmação. Mostra o rosto do bichinho conectado e uma barra de progresso.

## Design compartilhado

Um arquivo de tokens (`contracts/design-tokens.json`, a criar) guarda cores de sistema, tamanhos de texto, durações de animação e os nomes das emoções. O firmware e o web app leem o mesmo arquivo, então um ajuste vale nos dois.
