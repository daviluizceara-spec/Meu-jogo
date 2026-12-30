# Travessia · Auditoria do mundo 13.6.1

Base auditada: código e recursos de jogo da 01.48, no commit `c01aeae`. Ruínas do Silêncio é a única região de campanha disponível. A abertura e os espaços de treino ficam fora da malha de exploração. A auditoria cobre as dez salas, o estado de exploração do Santuário e suas dependências de batalha.

| Documento | Evidência |
|---|---|
| [Inventário de salas](ROOM_INVENTORY.md) | Dimensões, IntGrid, composição e capturas das dez salas |
| [Conexões e progressão](WORLD_CONNECTIONS.md) | Topologia, 15 passagens, requisitos, segredos, NPCs e salvamento |
| [Inventário de arte](ASSET_INVENTORY.md) | Recursos existentes, reaproveitamento e lacunas por família |
| [Desempenho](PERFORMANCE.md) | Medição atual, memória, streaming e limites por plataforma |
| [Prioridades](RECONSTRUCTION_PRIORITIES.md) | Ordem de trabalho proposta e verificações para aprovação futura |

## Estrutura atual e estrutura pretendida

`Mundo → Ruínas do Silêncio → 10 salas → campo contínuo de câmera por sala` é o que o jogo implementa. Calcário/Nascente Mineral, Xisto, Raízes, Ecos e Cerimonial já existem como famílias visuais e perfis. As famílias de terreno, a cor e o áudio podem se sobrepor. Não existe ainda um catálogo de grandes biomas com vários conjuntos de salas, conexões entre regiões e identidade persistente. O Santuário tem uma variante de combate nas mesmas coordenadas de campanha, não um décimo primeiro ID. O reservatório é um setor da Nascente.

A estrutura pretendida admite biomas grandes com múltiplas salas interligadas e setores jogáveis dentro de cada uma. A câmera existente já resolve deslocamento contínuo dentro das salas. A identidade da sala no salvamento e as entradas dirigidas precisam continuar distinguíveis de zonas de câmera, famílias de arte e biomas.

## Achados e severidade

**Crítica** bloqueia expansão segura ou validação de plataforma. **Alta** prejudica navegação, leitura ou orçamento de quadro em parte relevante da região. **Média** é um problema localizado ou uma oportunidade que depende de revisão em jogo. Severidade de risco não equivale a bug reproduzido.

| ID | Severidade | Achado e evidência |
|---|---|---|
| W01 | Crítica para expansão | O importador exige exatamente dez níveis A–J. Índices de sala alimentam composição C++, arte, perfis, flags de visita e saves. Acrescentar biomas ao formato atual sem separar identidade e visual pode rejeitar mapas ou deslocar progresso. |
| W02 | Crítica para validação | A meta de 60 FPS em PS4 físico segue sem comprovação. O histórico inclui relatos de 8 e 15 FPS e falha na carga. O perfil reduzido, medido hoje em Linux, ainda ultrapassa 16,67 ms no P95 de G e H só no desenho. |
| W03 | Alta | D concentra 34 plataformas unidirecionais em 2,96 alturas de câmera, 31 sem contato sólido imediato. E, F e G repetem a mesma forma de degrau. No Canal a massa sólida é contínua em boa parte do quadro, mas teto e recortes criam uma escada escura atrás de lajes isoladas. |
| W04 | Alta | A malha tem voltas e atalhos; a exploração espacial dentro das salas é menos variada. F e C têm longos eixos horizontais, e D concentra a progressão vertical em degraus sucessivos. Abismos, trilhas de retorno e áreas de recuperação às vezes ficam visualmente equivalentes. Nenhum bloqueio novo foi reproduzido nas transições cobertas pelo teste. |
| W05 | Alta | Profundidade irregular. Arcos e estantes ao fundo em C/E parecem pousos. B e I reutilizam consoles, arcos e alvenaria com leitura semelhante. Em G, vegetação nítida em vários planos reduz separação ao redor do protagonista. O material tem acabamento ilustrado com detalhes pintados, mas a repetição de microtextura e motivos pré-compostos aproxima alguns trechos de uma colagem. |
| W06 | Alta | O streaming limita panoramas, mas os sprites regionais e a Nascente permanecem carregados. O modelo atual não representa a residência que um mundo maior vai exigir. |
| W07 | Média | Portas secretas, conexões de retorno e dois caminhos do chefe já dão motivos para revisitar. A sinalização depende de acertar a leitura de portas, plataformas e objetos. A fase de aprovação deve comparar ida e retorno no mesmo quadro, com estados fechado e aberto. |
| W08 | Média | Salas com identidade forte já existem. Nascente, Jardim, Coro e Santuário têm marcos reconhecíveis. Em I, a lanterna e a balsa estão separadas; o percurso posterior ao banco precisa de leitura de direção própria. Preservar os contrastes de exploração, descanso e combate. |

## Dependências verificadas

O Graphify local ligou `Journey`, `Room`, `Passage`, `Gallery` e o projeto LDtk. Conferi as referências no [importador](../../ldtk.h), na [progressão](../../progression.h), na [travessia](../../passage.h) e na [composição](../../room.h). As consultas também mostraram que há âncoras de [NPCs e objetivos](../../story.h) e [objetos interativos](../../interativos.h) em C++, além dos marcadores do editor. Esses pontos precisam de validação conjunta se o terreno for alterado no futuro. A análise de plataforma isolada usa contato de células e as capturas distinguem apoio desenhado de colisão real.

Aplicou-se Ponytail Lite para reutilizar o importador, o renderizador e os ensaios existentes. As imagens da auditoria são capturas de desenvolvimento, sem geração de arte nova. A inspeção visual é uma amostragem por câmera; ela não certifica todos os frames, ângulos de controle ou condições de combate. O [mapa de colisão anotado](evidence/intgrid-atual.png) é a referência de geometria.

## Sistemas a preservar

- Câmera amortecida com antecipação, movimento, hitboxes, combate, colisão unidirecional, Guardião e configurações de acessibilidade.
- Duas rotas até o chefe, retornos úteis, portões direcionais, duas penas e habilidades opcionais. Três descansos e a semântica dos saves existentes.
- Quatro NPCs, nove âncoras de missão, reservas narrativas, destruição de paredes vinculada ao segredo e passagem de volta.
- Cinema, áudio, perfis de bioma, interface V3 e barras de vida exclusivas de chefes.
- Culling, transparência, pivôs, paletas, orçamento de efeitos e caminho de apresentação por plataforma.

A etapa seguinte depende de aprovação da auditoria.
