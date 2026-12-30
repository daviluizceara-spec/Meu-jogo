# Escala de sala, câmera e personagem

## Referências atuais

| Medida | Valor |
|---|---:|
| Quadro interno | 1920 × 1080 px |
| Viewport contínuo no mundo | 2880 × 1620 u |
| Zoom de projeção | 2/3 |
| Caixa de movimento do protagonista | 94 × 272 u, aproximadamente 63 × 181 px |
| Altura útil da caixa em uma tela | Cerca de 1/6 do campo vertical |
| Célula do IntGrid | 16 × 16 u |
| Multiplicador visual do herói nas salas de campanha | 0,85 sobre a projeção; a caixa física conserva as medidas acima |

Uma largura de câmera tem cerca de 30,6 larguras de caixa, mas espaço que a câmera mostra pode ser sólido, cenário distante ou vazio. Conte um setor jogável quando a rota mantém pelo menos um trecho transitável, um foco de ação ou decisão e uma leitura de movimento para o próximo setor. Um corredor com zoom móvel e a mesma ação repetida é uma travessia, não vários setores por contagem mecânica. A matriz L/2880 × A/1620 do [piloto](RUINS_EXPANSION_PLAN.md) mede cobertura potencial.

## Envelopes iniciais para prototipar

| Função | Envelope indicativo (u) | Como ocupar |
|---|---:|---|
| Câmara ou nave | 5760–8640 × 2880–4320 | Dois a três campos de largura com entradas, um centro legível e espaço de recuperação. Profundidade pode vir de pátios ou mezanino em vez de um piso plano maior. |
| Corredor ou travessia | 4800–8640 × 2880–3840 | Base contínua, ponto de decisão ou descoberta e mudanças de enquadramento ao longo do eixo. Vista longa só onde comunica destino ou ameaça. |
| Poço ou contraforte | 3840–5760 × 4320–6400 | Cotas com apoio em parede, patamares e saída lateral. Descida legível e via de retorno mais segura; mudar o lado da subida só onde a decisão tem motivo. |
| Repouso e cruzamento | 4800–6720 × 2880–3520 | Um abrigo no enquadramento central, com trechos de aproximação e saída fora da área protegida. Um pequeno abrigo pode ser setor de uma sala maior. |
| Passagem secreta | Setor de ~0,25–1 largura dentro de sala com vários setores | Fissura ou quebra de material, retorno a terreno estável e desfecho claro. Se virar sala própria, manter circuito curto e valor de exploração. |

Use **3–5× de área** como primeiro teste onde a base não comporta as funções planejadas. No piloto foram escolhidos 3× em quatro salas. Isso não define meta de área livre, tamanho de textura, duração, contagem de salas ou custo. Validar primeiro o conteúdo que justifica cada novo campo. A nave de J preserva o orçamento espacial do duelo e põe o aumento junto a vestíbulo e varanda.

## Regras de construção para o futuro protótipo

- **Terreno contínuo.** Estender massas laterais, criar pilares, estantes com ligações e costelas de rocha. Uma plataforma unidirecional pode ser uma prateleira, escora ou madeira com apoio visual. Marcar separadamente o que bloqueia o corpo e o elemento decorativo aparente. Em D exigir apoio visual ao longo da subida, um vazio que oriente e reentrâncias para recuperar uma queda.
- **Folga inicial.** Como ponto de partida de desenho, corredores baixos com pelo menos 352 u livres e nichos de chegada com 256 u de largura e 384 u de altura. Esses valores são margens de esboço em múltiplos de 16, acima de 94 × 272 u. Saltos e travas exigem teste com aceleração, parada, arco de salto, buffer/coyote time, chegada e abertura do campo de câmera. Medir no motor após aprovação. Nenhuma folga substitui esse teste.
- **Saídas físicas.** Conectar cotas por marcas vistas antes de saltar. Em cada lado de ligação reversível, projetar espaço para parar, virar, recuar e pousar sem tocar outro acionador. Enquadrar o alvo do salto e testar pouso deslocado. Em 05, cair em solo seguro com referência para 06/07 e corredor de retorno indireto.
- **Legibilidade.** Escala de materiais ancorada ao herói, planos afastados com contraste e nitidez menores que o chão, luminosidade coerente com o local. Reservar o espaço livre de H/J para leitura de inimigos. Testar com cor e luz reduzidas e durante o fade nominal atual.
- **Verificação de ritmo.** Para cada trecho registrar função, primeiro ponto de vista, saída, tempo de primeira visita, tempo após conhecer o atalho e habilidade mínima. Se dois setores vizinhos oferecem a mesma decisão e a mesma geometria, condensar ou dar a um deles outra função antes de ampliar o mapa.
