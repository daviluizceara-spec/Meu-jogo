# Inventário das salas

O [LDtk 1.5.3](../../ldtk/Ruinas-do-Silencio.ldtk) usa unidades de mundo e células de 16 × 16. O jogo projeta a 2/3 em um quadro interno de 1920 × 1080. Um campo de câmera mede **2880 × 1620 u**. A caixa do protagonista mede **94 × 272 u**, cerca de **63 × 181 px** projetados. A arte do protagonista usa mais um fator **0,85** por sala de campanha, aplicado separadamente da física. A coluna de campos exprime largura/2880 e altura/1620, sem contar tela extra, movimento possível ou área ocluída. J usa câmera especial durante o duelo. As dez salas já excedem uma altura de câmera nominal, em alguns casos apenas em 300 u.

| Sala | Família estrutural / cor | Dimensões em u | Campos L × A | Sólido | Faixas isoladas / total | Componentes sólidos |
|---|---|---:|---:|---:|---:|---:|
| A Nascente | Calcário / Mineral | 3840 × 2880 | 1,33 × 1,78 | 44,9% | 6/9 | 2 |
| B Átrio | Ruínas / Ecos | 3360 × 2880 | 1,17 × 1,78 | 41,7% | 12/12 | 7 |
| C Ponte | Xisto / Ecos | 5760 × 1920 | 2,00 × 1,19 | 38,8% | 11/15 | 6 |
| D Abismo | Xisto / Xisto | 2880 × 4800 | 1,00 × 2,96 | 27,8% | 31/34 | 9 |
| E Arquivo | Ruínas / Ecos | 5280 × 2880 | 1,83 × 1,78 | 35,7% | 21/24 | 8 |
| F Canal | Calcário / Mineral | 7200 × 2880 | 2,50 × 1,78 | 55,7% | 18/18 | 6 |
| G Jardim | Jardim / Raízes | 3840 × 2880 | 1,33 × 1,78 | 38,6% | 17/18 | 5 |
| H Coro | Ruínas / Cerimonial | 5760 × 2880 | 2,00 × 1,78 | 38,7% | 13/13 | 4 |
| I Vigília | Santuário / Ecos | 5760 × 1920 | 2,00 × 1,19 | 41,4% | 9/10 | 4 |
| J Santuário | Santuário / Cerimonial | 2880 × 1920 | 1,00 × 1,19 | 35,8% | 1/4 | 2 |

**Método.** Sólido é a fração de células com valor 1. Cada faixa é uma sequência horizontal de valor 2. É isolada quando não há célula sólida logo abaixo ou nas duas extremidades da faixa. Componentes sólidos usam quatro vizinhos e excluem as quatro bordas sintéticas do importador, o piso de duelo e as paredes interativas. Um arco atrás de uma faixa altera a leitura da arte, não esta contagem. As células vazias incluem teto cenográfico e poços, portanto a ocupação não mede área acessível nem alcance. Ao todo, **139 de 157** faixas não tocam sólido pelo critério acima. A imagem não implica que as outras 18 tenham sustentação estrutural adequada.

## Composição e experiência por sala

| Sala e gravidade local | Percurso e composição | Pontos para revisão |
|---|---|---|
| A · média | Entrada e primeiro banco à esquerda. Fonte emoldurada, cascata e estátuas frias organizam a bifurcação. Cais e guincho dão motivo concreto de retorno. | A sequência central tem pedras em balanço; raízes pequenas e cachoeira não sustentam visualmente todas as lajes. Confirmar leitura do dreno na queda e do terraço ao seguir para o Átrio. A escala monumental do fundo funciona se ele ficar abaixo do contraste do caminho. |
| B · média | Descanso, sino e três pontos de pouso. Verticalidade curta antes do Arquivo. A saída baixa para D muda a rota. | Módulos repetidos e vazios entre consolas enfraquecem a estrutura da torre. Preservar a prova opcional dos sinos e uma linha principal simples. Integrar visualmente a escada 14 e a saída baixa à mesma obra arquitetônica. |
| C · alta | Eixo longo na cota da Ponte, Véspera e arcos servindo o tabuleiro. Ressonador sob o lado leste muda a escala de jogo. | Arcos de fundo e intradorso têm contraste próximo e teto recortado em degraus. O tabuleiro deve continuar legível no encontro. Diferenciar a descida para o Eco, o poço para D e o retorno para B. |
| D · alta | Poço mais alto, cinco passagens incluindo recepção unidirecional. Fenda violeta e voo opcional; descida aberta favorece mudança de rota. | **31 faixas isoladas** e nove massas sólidas. Muito vazio central pode representar profundidade útil, mas hoje a subida usa degraus semelhantes em longos trechos. Separar descida rápida, recuperação e subida por silhueta e apoio geológico, sem presumir salto de parede ou dash na rota normal. |
| E · alta | Estantes e feixe quente guiam à Presilha. Arquivista e registros ocupam o andar baixo. Saída 13 escondida a leste. | Prateleiras reais e estantes de fundo têm ritmo e contraste semelhantes. As 21 faixas isoladas diluem a hierarquia. Manter o salão de entrada e a ascensão da Presilha distintos do nicho da seda. |
| F · alta | Sala mais larga. Canal leva ao Abismo, com Nácar, fonte e Veio de Vidro no extremo oeste. | Teto e rocha usam diagonais repetidas sobre recortes ortogonais; várias passarelas de aspecto semelhante fazem a rota longa perder ritmo. Preservar a água como direção. Diferenciar inspeção do veio, primeira travessia, encontro e poço de saída. |
| G · alta | Jardim opcional, Jardineira, pena elevada e raízes da alavanca 15 embaixo. | Alta densidade de folhas nítidas em vários planos. Algumas raízes terminam no vazio, com 17 de 18 faixas isoladas no IntGrid. Reduzir competição ao redor dos pés e unir raízes maiores a paredes/solo. Preservar a arquitetura escondida e a pista de ida/volta. |
| H · média | Rosácea e tubos estabelecem uma nave. O vazio central é deliberado e deixa a dupla legível. Contrapeso após combate e saída superior à Vigília. | Na escada lateral, consoles aparentam reaproveitar a subida de B. Diferenciar rota lateral e eixo ritual. A rosácea pode se duplicar no panorama costurado; o quadro real tem prioridade na leitura desse motivo. |
| I · média | Balsa no oeste, lanterna/banco no centro, Barqueiro e nicho leste. Pausa antes de J. | O nicho e a travessia leste têm menos identidade que o cais. Arcos e consoles se parecem com Átrio e Arquivo. Manter o vazio calmo perto do descanso, e comunicar onde começa o limiar superior. |
| J · média | Quase uma tela de largura, vitral central, braseiros e coroa. Limiar no platô e piso inferior em exploração; estado de combate fecha apenas a abertura demarcada. | A composição cerimonial é forte. Testar limites, contraste da silhueta durante as duas fases e leitura da saída após a vitória. A área vazia do duelo é funcional. |

### Evidência visual

![IntGrid atual com colisão, viewport e identificadores de passagem nas dez salas](evidence/intgrid-atual.png)

- [A–E com quadros anotados e vistas gerais](evidence/capturas-1.jpg)
- [F–J com quadros anotados e vistas gerais](evidence/capturas-2.jpg)
- [Guardião e sua arena durante combate, evidência histórica](../encontros/guardiao.jpg)

As capturas foram renderizadas pela cena do motor a partir da revisão auditada. As vistas gerais juntam posições de câmera com sobreposição. Paralaxe, efeitos animados e gradientes podem criar efeitos de costura que não existem numa única câmera; por isso as anotações usam os quadros de jogo à esquerda. As placas das salas seguem a [família estrutural](../../arte/biomas/integracao/composicao_salas.json) e o perfil de [gradação](../../grading.cfg); as categorias não são sinônimos.
