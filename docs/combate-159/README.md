# Travessia 01.59 · Combate

Abra **Pista de movimento** no menu principal e selecione combate com **F2** ou **L1**. **J** ou **Quadrado** atacam. **H** ou **Círculo** esquivam. **E** ou **Cima** disparam a ameaça de treino. **F4** ou **R3** alternam as habilidades de um novo jogo e as do treino. **Tab** ou **R2** mostram colisões.

A Presilha libera os cortes direcionais, o combo terrestre e o carregado. O Passo da Corrente libera a esquiva, o segundo corte aéreo e a oportunidade de contra-atacar. No carregado, mantenha o ataque pressionado por cerca de meio segundo e solte. Para revidar, ataque depois de evitar contato no início da esquiva. A pista roda com dados próprios e pode ser reiniciada com **R** ou **L3**.

## Poses e animação

A prancha serviu de referência para separar, em cada sequência, preparação, contato e recuperação. A versão usa as sete peças ilustradas originais do protagonista. As novas poses articulam tronco, braço, joelhos e camadas do manto. O pivô do antebraço é compartilhado pelo desenho da espada e pelo cálculo de contato. A máscara permanece rígida.

| Trecho da prancha | Elementos usados nas poses |
| --- | --- |
| Combo terrestre | Primeiro corte com passo curto. Segundo corte retorna de baixo para cima e inverte o tronco. Terceiro baixa o quadril, avança e fecha o arco com o manto atrasado. |
| Ascendente e descendente | Subida abre o ombro e eleva a ponta. Descida alterna recolhimento, abertura para baixo e recuperação próxima do chão. |
| Carregado | Apoio baixo, ombro recuado, passada larga na liberação e retomada da guarda. |
| Esquiva e contra-ataque | Guarda baixa, atraso do tecido e retomada do apoio. A resposta gira o tronco e sobe com o corte. |
| Combo aéreo | Recolhe os joelhos no ataque inicial. A segunda pose troca o lado de apoio visual e cruza a espada de volta. |

Os arcos, a poeira e as sobreposições mescladas da prancha foram referências para efeitos separados. A edição quadro a quadro está nos pontos de pose da animação nativa. Sequências pintadas inteiras com braços sobrepostos em perspectiva, como no ápice do ascendente, exigiriam novos desenhos para substituir a ilustração articulada atual. Krita e Aseprite estavam indisponíveis no ambiente.

## Janelas e extensão

O buffer dura 17 passos a 120 Hz. Em um ataque, outro golpe só inicia a partir da janela de encadeamento. Dash e esquiva só cancelam a partir da recuperação autorizada. O movimento normal continua disponível durante os cortes. A esquiva só oferece contra-ataque quando uma ameaça realmente atravessa o protagonista nos passos 3–6. A invulnerabilidade da esquiva continua até o passo 13.

| Golpe | Contato inclusivo | Cancelamento defensivo | Encadeamento |
| --- | ---: | ---: | ---: |
| Básico terrestre | 5–17 | 20 | 26 |
| Segundo terrestre | 6–17 | 21 | 24 |
| Finalizador terrestre | 9–21 | 27 | 35 |
| Ascendente | 5–17 | 20 | 28 |
| Descendente aéreo | 5–17 | 22 | 29 |
| Aéreo inicial / retorno | 5–17 / 6–17 | 19 / 21 | 24 / 26 |
| Carregado | 10–26 | 32 | 39 |
| Contra-ataque | 5–18 | 22 | 29 |

As tabelas de tempo e pose em [attack.h](../../attack.h) permitem adicionar variantes sem duplicar colisão ou física. O carregado aumenta o alcance e o peso da apresentação. Cada inimigo continua registrando um acerto por execução.

## Evidências

- [Vídeo da pista](pista.mp4) com três cortes terrestres, ataques direcionais, combo aéreo, carregado, esquiva, contra-ataque e golpe em corrida. Captura nativa em 60 quadros por segundo, sem áudio.
- [Pista no executável Windows](pista-windows.jpg) e [habilidades de um novo jogo](progressao-windows.jpg). Executado no Wine, com teclado, navegação pelo menu e retorno à tela inicial.
- Passaram os testes de janelas, combos nas duas direções, acerto único, buffer no hitstop, progressão, física avançada, animação, as rotas principais das Ruínas e os replays do Guardião.
- Os replays completos antigos de Véspera e Nácar falham nas mesmas asserções na 01.58 e na 01.59. Os testes direcionados de acerto, reação, antecipação e recuperação executados antes dessas asserções passaram.
- Renderização por software da pista em Linux, incluindo redução para a captura. Em 511 quadros, mediana de 2,57 ms, percentil 95 de 5,28 ms e máximo de 40,84 ms. A medição exclui apresentação, captura no Wine, áudio e hardware PS4.
- O PKG passou nas 28 verificações do OpenOrbis. A execução em PS4 físico e um DualShock 4 conectado ficam pendentes.
