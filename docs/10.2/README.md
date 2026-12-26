# Ruínas do Silêncio · Etapa 10.2

**Proposta para avaliação.** A reconstrução e a expansão estão suspensas. A versão jogável 01.11 permanece na branch [seguranca/ruinas-01.11](https://github.com/daviluizceara-spec/Meu-jogo/tree/seguranca/ruinas-01.11), no [commit 83764ac](https://github.com/daviluizceara-spec/Meu-jogo/commit/83764acf1f198eaed5871c4074fca9afdeb0801a).

[Abrir o caderno de planejamento e auditoria · 21 páginas](output/pdf/Ruinas-10.2.pdf)

## A primeira escolha

Uma gota atinge um sino envolto em tecido. O protagonista prende a ponta solta com o punho da espada e se levanta. Quando a câmera recua, a costura sobe à direita e a água desaparece sob o chão. A abertura proposta dura até 20 segundos, pode ser pulada e entrega o controle a partir do segundo 17. A mesma gota volta depois da vitória sobre o Guardião. Só então o bronze ressoa inteiro.

![Mapa em corte das dez salas. A rota alta passa pelo Arquivo, a baixa passa pelo Coro e o Abismo conecta as duas.](mapa.png)

| Escolha | Percurso de referência | O que muda |
| --- | --- | --- |
| Seguir a costura | A Nascente → B Átrio → E Arquivo → C Ponte → J Santuário | Usar as paredes e soltar a presilha. É possível passar por Véspera sem lutar. |
| Seguir a água | A Nascente → F Canal → D Abismo → H Coro → I Vigília → J Santuário | Ler a investida de Nácar e enfrentar a dupla no Coro para liberar o contrapeso. |
| Mudar de ideia | H → D → C → E ou B → D → H | O poço liga cinco alturas. A queda 05 de B para D tem retorno por outro caminho. |
| Investigar o desvio | E → G Jardim → C → B | Encontrar a passagem 13, a sexta pena e os atalhos 15 e 14. A pena é opcional. |

**Basta resolver o Arquivo ou o Coro.** Isso abre as duas entradas do Santuário. Concluir ambos revela um detalhe da armadura. A luta só começa quando o jogador levanta o tecido no vestíbulo. Apenas o Guardião tem barra de vida visível. O HUD do protagonista permanece.

## Por que mudar a estrutura

- **Percurso.** Na 01.11, as duas rotas exigem a dupla do Coro antes do primeiro acesso à Vigília. Oito das nove salas externas têm piso contínuo na mesma altura. Ver [geometria e destinos](../../region.h) e [regras da jornada](../../journey.h).
- **Arte e abertura.** A mesma efígie monumental domina Nascente, Arquivo e Coro. A chegada ao assento antecede qualquer gesto de apresentação do protagonista. Comparar os três quadros da página 3 com a [prévia da 01.11](../ruinas/travessia-111.mp4) e as [peças de cenário](../../tools/ruins.py).
- **Escuta.** O toque do Guardião também anuncia passagens e atalhos. O [misturador](../../sound.h) envia a mesma amostra aos dois canais. A proposta dá ao bronze uma função narrativa e usa sons de contato para indicar os materiais.
- **Desempenho.** Os [tempos de desenho](../ruinas/render.txt) e o [percurso automatizado](../ruinas/visual.txt) documentam a base. Ainda é preciso medir quadros completos no Windows e no PS4 para avaliar a meta de 60 FPS.

## Materiais de revisão

| Páginas | Material | Uso |
| --- | --- | --- |
| 2–5 | [Mapa em alta resolução](mapa.png) e auditoria no caderno | Comparar o desenho proposto com os problemas da 01.11. |
| 6–11 | [15 conexões](conexoes.csv) | Conferir âncoras, sentido, condições de abertura, atalhos e sequência de encontros. |
| 12–15 | [Inventário de arte por sala](arte.csv) | Planejar volumes no LDtk e pintura no Krita. ChatGPT Images fica restrito a estudos opcionais de material e composição. |
| 16–19 | [Inventário sonoro](som.csv) | Planejar captação, edição, variações, disparos e prioridade. Os 73 grupos e 302 variações são um teto de produção. A primeira prova prevê nove tomadas. |
| 20–21 | Compatibilidade e critérios de aceite | Revisar migração de saves, recursos em memória, suporte a cenas e textos futuros, testes de leitura e desempenho. |

**Verificação documental.** As dez salas não se sobrepõem. As 15 âncoras coincidem com as duas bordas correspondentes na grade de 16 unidades. Partindo de A, foram enumerados 156 estados alcançáveis por sala, objetivos E e H e atalhos 14 e 15. Todos permitem retornar a A e alcançar J com ações futuras. Nenhum permite entrar em J sem cumprir E ou H. O modelo pressupõe travessia interna entre portas. Saltos, colisões, legibilidade e desempenho exigem uma versão jogável futura.

**Decisões para aprovação** — o sino abafado pela costura, a abertura de 20 segundos e a possibilidade de chegar ao Guardião por exploração ou combate. Nenhuma sala, cena, gravação ou mecânica foi implementada nesta etapa.
