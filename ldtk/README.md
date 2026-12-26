# Ruínas do Silêncio · LDtk 1.5.3

[Baixar o projeto completo](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/ldtk/Ruinas-do-Silencio.ldtk) · [Abrir a planta em alta resolução](Planta.png) · [Consultar o plano aprovado](../docs/10.2/)

Abra **Ruinas-do-Silencio.ldtk** diretamente em **Open project**. Todas as salas estão no arquivo. Não é preciso baixar imagens, tilesets ou níveis externos. Afaste o zoom para ver o mundo inteiro. Selecione uma sala e alterne as camadas **Pontos** e **Collision** para comparar os marcadores com o terreno.

![Planta gerada a partir do IntGrid. A rota superior passa por B, E e C. A inferior passa por F, D, H e I.](Planta.png)

A [etapa 10.5](../docs/10.5/) usa este arquivo no jogo. No Windows, salve uma cópia ao lado do EXE com o mesmo nome e reabra o jogo para testar as alterações.

## Como avaliar

1. Em A, teste visualmente a escolha entre o terraço para B e a descida para F. Os dois primeiros degraus têm 48 e 160 unidades de altura.
2. Pela rota alta, siga **A → B → E → C → J**. A presilha fica acima das estantes. Na Ponte, a escada 14 abre o retorno a B.
3. Pela rota baixa, siga **A → F → D → H → I → J**. A fonte está no extremo oeste do Canal. O Coro tem espaço para enfrentar Véspera e Nácar ou recuar. A Vigília oferece descanso.
4. Mude de rota no poço D. A passagem 05 só permite a queda de B para D. A chegada fica em um patamar abaixo da abertura. O retorno passa por outra conexão.
5. Investigue a passagem 13 entre E e G. No Jardim, a pena de vida e o acionamento do atalho 15 para C ocupam patamares diferentes. A coleta é opcional.

## Convenções de edição

- **Collision** é um IntGrid de 16 × 16. O valor 0 representa o vazio, **1 Solid** representa chão, teto e parede. **2 Platform** aceita pouso por cima e travessia de baixo para cima. Os marcadores de personagem têm pivô nos pés.
- Cada **Passagem** guarda número, âncora global, regra, sentido, destino e uma referência LDtk à **Chegada** na outra sala. A extremidade de recepção de 05 fica sem referência de saída. As fronteiras que se tocam no editor não criam outras ligações.
- As aberturas verticais usam um patamar junto à borda. Pouse junto à seta e pressione **E** ou **cima** para atravessar. A faixa **PisoDuelo** indica a seção de 400 unidades que completa a arena de 2.784 unidades durante a luta. Ela permanece aberta no IntGrid para permitir o retorno à Vigília.
- As travas 11 e 12 compartilham a condição **E ou H**. A passagem 14 abre em C e a 15 em G. O jogo lê as posições das interações e dos inimigos da camada **Pontos**.

- **Balsa** deve existir uma vez em A e outra em I. **Guincho** e **Retorno** formam um par dentro de A. Preserve a separação física entre os dois setores. **Pluma**, **Vidro** e **Ressonador** são pontos únicos. O jogo desloca os alvos dos dois golpes em 134 e 325 px para cima a partir dos pés.
- **Badalo** e as três instâncias de **Sino** pertencem à mesma sala. Use os valores 1, 2 e 3 em **Nome**. Em D, mantenha **Impulso** e **Pouso** nas margens de um vão que o protagonista possa transpor com um salto e um dash.
- **Farol** marca referências gráficas provisórias. **Reserva** assinala espaço para NPC, inscrições e cenas futuras. Não dispara eventos nem texto.

## Verificação

O projeto atualizado passou no [esquema oficial 1.5.3](https://github.com/deepnight/ldtk/blob/v1.5.3/docs/JSON_SCHEMA.json) e nos [testes do carregador e da física](../docs/10.5/testes.txt).

| Verificação | Resultado |
| --- | --- |
| Mapa | 10 salas, 15 pares de aberturas, 29 referências direcionadas e uma balsa de ida e volta |
| Pontos | 1 início, 3 descansos, 2 Vésperas, 2 Nácares, 1 Guardião e 6 reservas |
| Geometria | 491.400 células, das quais 200.580 sólidas e 3.819 de plataforma |
| Progressão | 32.960 estados alcançáveis. As duas rotas chegam a J sem depender uma da outra. |
| Movimento | 278 patamares. Salto curto de 61,1 e completo de 289,6 unidades. Dash terrestre de 290,5. |

Os roteiros de regressão usam posições de partida da planta aprovada. Ao mover pontos ou refazer vãos, ajuste as tentativas dos testes que dependem dessas coordenadas.
