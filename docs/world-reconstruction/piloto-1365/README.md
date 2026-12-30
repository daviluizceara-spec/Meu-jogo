# Ruínas do Silêncio · Piloto estrutural 13.6.5

[Planta dos três pilotos e mapa das dez salas](visao-geral.png) · [Projeto LDtk 1.5.3](../../../ldtk/Ruinas-do-Silencio.ldtk)

| Sala | Envelope | Reconstrução |
| --- | --- | --- |
| **Canal** | 8.640 × 3.840 u · 1,60× a área anterior | Dreno reversível, margem da fonte e do Veio de Vidro, tabuleiro que encurta a travessia sobre a cisterna e desvio inferior. [Capturas](canal.jpg) |
| **Abismo** | 5.760 × 6.400 u · 2,67× | Fenda alta, escarpas com patamares, reentrância transversal e marcha baixa. A ligação curta com a Vigília conserva a exigência de Dash na ida. [Capturas](abismo.jpg) |
| **Coro** | 7.200 × 3.840 u · 1,67× | Vestíbulo de retirada, piso longo para a dupla, reentrância do contrapeso, galeria do registro e subida lateral para a Vigília. [Capturas](coro.jpg) |

Dimensões calculadas com câmera de 2.880 × 1.620 u e células de 16 u. A camada `Collision` conserva `Solid = 1` e `Platform = 2`. O campo LDtk `Blockout` exibe a geometria nas três salas e permite avaliar os apoios, os personagens e os objetos funcionais no motor. O pacote de arte complementar é referência para a 13.6.7.

Os IDs de salas, passagens e chegadas são os da 01.50. As três âncoras de missão no Canal e no Coro foram reposicionadas sobre o terreno novo, assim como três objetos reativos no Canal e no Abismo. Aberturas verticais e bocas de retorno foram testados com o movimento básico. A ascensão da Fenda conserva o desafio e a recompensa existentes. Os desvios da cisterna e das galerias já são percorríveis dentro das salas. As extensões K–O pertencem à expansão prevista no plano.

## Validação

- **Mapa.** Validado pelo esquema LDtk 1.5.3 e pelo importador da engine. A comparação com a 01.50 confirmou as outras sete salas e as condições originais das 15 passagens.
- **Física.** Foram verificadas 97 superfícies e 35 pontos de interesse ou travessia com a simulação do salto básico. A regressão percorreu as 29 direções autorizadas e verificou nove bloqueios, com variantes de corrida, salto, queda e dash. A sondagem detectou e orientou correções nas descidas dos shafts e na folga aérea da passagem 06.
- **Progressão.** Um save novo foi da Nascente à entrada do Santuário pela rota baixa, passando pelo Veio de Vidro, pedestal de Dash, desafio da Fenda, dupla do Coro e repouso na Vigília. A recarga do save preservou as conquistas. Outro save chegou pela Presilha do Arquivo e pela Ponte, sem depender da dupla. O teste dos quatro NPCs verificou 13 âncoras, 44 nós de diálogo e 17 estados de missão.
- **Capturas.** Seis quadros do motor a 1920 × 1080, organizados em três pranchas. A planta usa as células `Collision` da versão de teste.
- **Plataformas.** Build Windows x64 portátil e PKG OpenOrbis para avaliação. O PKG passou nas 28 verificações e os 41 arquivos de execução extraídos coincidiram com os originais do pacote. Execução no Windows nativo, instalação e desempenho no PS4 físico aguardam teste.

Para repetir o percurso no host com os bancos de desenvolvimento e SDL2 já preparados:

```sh
c++ -O3 -std=c++14 tools/structural_pilot.cpp $(sdl2-config --cflags --libs) -o build/structural-pilot
run=$(mktemp -d)
build/structural-pilot "$run" --capture
```

[Windows x64 (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.51-piloto/docs/world-reconstruction/piloto-1365/Travessia-151-piloto.exe) · [PS4 (.pkg)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.51-piloto/docs/world-reconstruction/piloto-1365/Travessia-151-piloto.pkg)
