# Desempenho e residência de recursos

## Medições desta auditoria

Linux Cloud em AMD EPYC 9V45, três CPUs visíveis, G++ com C++14 e `-O3`, SDL2 para infraestrutura. A cena escreve em memória a 1920 × 1080. Capturei os tempos de `Room::explore` em câmera móvel, 180 quadros por sala e por perfil, seis de aquecimento, sem gravar vídeo durante o ensaio. O ensaio usa os dados nativos da árvore local e o [benchmark do projeto](../../tools/design_bench.cpp), com variações temporárias para registrar seleção de panorama, RSS e chamada explícita de `Room::useReducedGraphics()`. A câmera simulada não é percurso de jogador. O perfil reduzido reaproveita as opções gráficas do console, mas usa código Linux de carga e apresentação fora da tela. A linha J é o salão em exploração.

| Sala | Completo mediana / P95 (ms) | Reduzido mediana / P95 (ms) |
|---|---:|---:|
| A · Nascente | 11,86 / 14,11 | 8,68 / 11,12 |
| B · Átrio | 12,70 / 16,66 | 8,57 / 10,36 |
| C · Ponte | 15,11 / **18,11** | 11,45 / 16,47 |
| D · Abismo | 12,03 / **16,94** | 9,42 / 12,24 |
| E · Arquivo | 11,80 / 13,82 | 10,13 / 13,82 |
| F · Canal | 12,30 / 16,51 | 9,31 / 12,02 |
| G · Jardim | 15,56 / **21,95** | 13,45 / **20,27** |
| H · Coro | 15,56 / **18,67** | 13,17 / **18,02** |
| I · Vigília | 9,46 / 11,38 | 9,20 / 11,82 |
| J · Santuário | 9,36 / 10,97 | 8,59 / 10,23 |

O desenho completo estourou 16,67 ms em **121/1.800** quadros, e o reduzido em **75/1.800**. Cada amostra exclui física, áudio, cópia para janela, sincronização de TV e eventos de entrada. Picos isolados em ambiente compartilhado tampouco mostram, sozinhos, qual passagem ou função causou o atraso. O P95 deixa G e H como alvos prioritários, seguido de C para o perfil completo. [Medições por sala e picos](evidence/bench-linux.txt)

- **Carga local medida.** Antes de desenhar, o mapa e o conjunto de recursos da sala levaram 281 ms no ensaio completo e 205 ms na segunda execução com leituras já feitas. A redução gráfica foi aplicada depois da carga nessa medição. Isso não mede o tempo entre confirmar o menu e jogar. Seleções síncronas frias de B a J custaram cerca de **14–32 ms** nos dois ensaios.
- **Travessia medida.** O ensaio separado de física e pré-carga mediu decodificações frias em thread de **15,09–24,19 ms**. Nas 29 direções ensaiadas, a pré-carga terminou antes da entrega, com **0 ms** de espera adicional nas chamadas observadas. Houve **171/725** desenhos acima de 16,67 ms, com mediana de **13,78 ms** e P95 de **21,06 ms**. A amostra de transição usa fase preta, fade e composição da sala. Foi cronometrada fora da apresentação, com amostragem das trocas; não mede o tempo de espera de VSync. [Log e percurso](evidence/transitions-linux.txt)
- **Memória de processo medida.** Pico de **172.928 KiB** no ensaio completo e **172.556 KiB** no reduzido (cerca de 169 MiB). É RSS de um processo auxiliar Linux e inclui imagem interna, biblioteca, dados e alocações temporárias. Não é o consumo do jogo inteiro ou da memória direta do console.

## Custos do código e dimensionamento

O caminho principal é composição em CPU. A janela apresenta a superfície SDL no Windows. No PS4, o VideoOut tenta apresentação direta com três superfícies de vídeo e mantém fallback SDL. SSE2 acelera partes do blend e da conversão, sem tornar a cena um pipeline de texturas de GPU.

| Recurso | Quantidade calculada a partir dos formatos | Observação |
|---|---:|---|
| Quadro BGRA 1920 × 1080 | 8.294.400 B por quadro, 7,91 MiB | Cada passagem de cor, escala ou fade de quadro inteiro adiciona tráfego. O VideoOut reserva três buffers de ~23,73 MiB somados antes de alinhamento e da superfície de desenho da CPU. A taxa de apresentação real precisa de hardware. |
| Galeria regional | 116 sprites decodificados, 28.543.392 B | O conjunto é compartilhado e carregado de uma vez. Uma região nova somada ao mesmo modelo elevaria a residência. |
| Panoramas da região | 10 JPEGs comprimidos, 5.577.894 B retidos, 8,92 a 11,92 MiB por imagem BGRA decodificada | Até duas imagens expandidas na navegação. O pico calculado de **24.579.200 B** coincide com o ensaio. Não inclui o temporário do decodificador. |
| Banco Nascente NAS2 | 255 registros e **42.140.616 B** de pixels/máscaras | A versão PC prepara a alvenaria e a compacta em faixas. O PS4 carrega faixas pré-calculadas na etapa 08. Os dados da Nascente continuam residentes fora de A. |
| Galeria e Nascente, subtotal bruto | Cerca de **96,17 MiB** com dois panoramas nos tamanhos maiores | Estimativa de apenas esses bancos e o JPEG retido. Exclui colisão, outros atlases, canvas, alvenaria adicional, áudio, UI, caches, executável e alocações temporárias. |

**Culling atual.** Sprite e recortes são descartados/clampados pelo viewport; o espalhamento já usa busca por X em dados ordenados e recorte vertical; luz prepara grade de resolução reduzida e limita contribuição visível; VFX tem limites por sala. Isso já evita muito trabalho fora da câmera. Repetição de várias superfícies alfa cobrindo os mesmos pixels, preenchimento de fundo e luz em toda a tela continuam custando com a câmera parada. Comparação entre perfis mostra custo da combinação dos efeitos, sem atribuir percentuais individuais. Para localizar custo por etapa, medir G/H e C com fundo, sólidos, camada frontal, VFX e luz em zonas de CPU separadas. Ver [galeria](../../gallery.h), [terreno](../../relief.h), [espalhamento](../../scatter.h), [luz](../../lighting.h) e [VFX](../../vfx.h).

**Carga e falhas a investigar antes de ampliar.** Passagem direcional antecipa a sala candidata e usa fade nominal de **400 ms** (22 + 26 passos a 120 Hz). A troca normal aguarda o panorama; balsa, guincho, início do jogo e variante de duelo usam outra sequência de viagem. Há seleção síncrona se o panorama esperado não foi pré-carregado. `Gallery::ready()` verifica estado de decodificação e o slot candidato, portanto um slot que terminou sem pixels precisa de uma verificação explícita em futuras avaliações de erro. O estado pode cair na renderização de fallback. Esta é uma leitura do código, sem falha induzida no ensaio. [Viagem](../../journey.h) · [Carga e ciclo principal](../../main.cpp)

## Windows, PS4 e Tracy

- **Windows.** O executável 01.48 foi validado anteriormente via Wine a 720p com save existente. Não há medição Windows nativa desta etapa, nem base para converter o benchmark Linux em FPS do PC. Para medir o custo real, registrar 1080p e uma escala não nativa, sequência A→F→D→H e retorno via balsa, separando desenho, `SDL_BlitScaled` e `SDL_UpdateWindowSurface`. [Validação da 01.48](../ui/animacoes/README.md)
- **PS4.** O OpenOrbis validou estrutura e recursos da 01.48. Os **8 FPS** e **15 FPS** são relatos históricos em builds anteriores, não medição controlada desta revisão. A compilação recente e o teste Linux do perfil reduzido não validam a carga, a apresentação na TV ou a meta em hardware. O contador console e o log `/data/Travessia-143.log` já separam CPU, Cena e TV e registram fallback do VideoOut, se houver. Primeiro registrar menu, nova partida e carga do save em A; depois G, H e o duelo a 1080p. Guardar versão, quadro/tempo, caminho de vídeo e cena antes de atribuir a causa. [Histórico PS4](../ps437/README.md) · [VideoOut e medição anterior](../ps4-mouse/README.md)
- **Tracy.** A árvore e o ambiente não têm cliente Tracy integrado, coletor disponível ou validação de OpenOrbis. Nenhum traço Tracy foi obtido. Os ensaios reutilizaram os cronômetros do projeto, mais o contador existente para a próxima coleta em console. Se houver um build de desenvolvimento Windows com Tracy disponível, zonas de CPU são suficientes para o primeiro diagnóstico. Confirmar suporte antes de habilitar no PS4. Não houve mudança de dependência ou instrumentação no jogo para esta auditoria.
