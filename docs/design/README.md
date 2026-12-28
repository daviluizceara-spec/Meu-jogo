# Travessia 01.31 · Ruínas do Silêncio

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.31/docs/design/Travessia-131.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.31/docs/design/Travessia-131.pkg) · [SHA-256](SHA256.txt)

O executável já inclui o mapa. Se houver um LDtk externo de outra versão, teste o EXE em uma pasta limpa.

## Revisão das dez salas

Cada vista geral reúne capturas sobrepostas do motor, sem HUD e com tempo fixo. A paralaxe pode duplicar detalhes distantes nas junções, especialmente a rosácea do Coro. Use a captura de jogo em 1920 × 1080 para conferir a composição real. Os tempos em milissegundos são da câmera em movimento.

Sala e revisão | Vista geral | Jogo | Mediana / P95
---|---|---|---
**Nascente** · O vertedouro liga a fonte ao dreno. Desloquei o passadiço de madeira e prolonguei as colunas. A queda de água preserva o vazio entre as duas margens. | ![Vista geral de Nascente](A-full.jpg) | ![Jogo em Nascente](A-play.jpg) | 11.15 / 13.75
**Átrio** · Elevei o sino e trouxe a luz âmbar para o bronze. A varanda continua livre para o desafio dos sinos. As abóbadas apoiam o retorno inferior. | ![Vista geral de Átrio](B-full.jpg) | ![Jogo em Átrio](B-play.jpg) | 10.71 / 13.63
**Ponte** · A travessia central repousa sobre arcos partidos e um pilar de xisto. Corrigi a descida ao ressonador e mantive a linha de combate aberta. | ![Vista geral de Ponte](C-full.jpg) | ![Jogo em Ponte](C-play.jpg) | 13.54 / 18.59
**Abismo** · Dois veios violetas marcam mudanças de direção. A subida passou de 37 para 34 plataformas. Alguns recortes de pedra ainda se repetem nos trechos estreitos. | ![Vista geral de Abismo](D-full.jpg) | ![Jogo em Abismo](D-play.jpg) | 10.84 / 14.63
**Arquivo** · As estantes ocupam galerias laterais. O feixe quente recorta o instrumento elevado. Reabri o acesso ao patamar superior e mantive o nicho secreto sem sinalização. | ![Vista geral de Arquivo](E-full.jpg) | ![Jogo em Arquivo](E-play.jpg) | 10.45 / 13.22
**Canal** · A comporta e as bicas dão sentido aos aquedutos. A galeria horizontal permite recuperar o ritmo entre os poços. Os encontros de alvenaria ainda usam módulos semelhantes. | ![Vista geral de Canal](F-full.jpg) | ![Jogo em Canal](F-play.jpg) | 9.42 / 11.96
**Jardim** · Raízes ligam as passagens ao arco do jardim. Reduzi o espalhamento ao redor da personagem e usei luz dourada para conduzir ao portão superior. | ![Vista geral de Jardim](G-full.jpg) | ![Jogo em Jardim](G-play.jpg) | 13.41 / 15.70
**Coro** · Os bancos delimitam o espaço da cerimônia. Pendentes e nichos sugerem um percurso lateral até o alto. O centro sob a rosácea fica livre para os dois inimigos. | ![Vista geral de Coro](H-full.jpg) | ![Jogo em Coro](H-play.jpg) | 13.39 / 17.61
**Vigília** · A balsa separa o memorial da luz de descanso. A urna e o nicho da pena marcam o regresso pela margem oposta. | ![Vista geral de Vigília](I-full.jpg) | ![Jogo em Vigília](I-play.jpg) | 9.52 / 11.80
**Santuário** · O vitral e os braseiros enquadram o limiar. Acesso inferior com arcos e apoios alternados. Mantive a arena de combate e a simetria do duelo. | ![Vista geral de Santuário](J-full.jpg) | ![Jogo em Santuário](J-play.jpg) | 8.90 / 12.92

## Escopo e produção

Editei à mão os intervalos de plataformas no [IntGrid do projeto LDtk](../../ldtk/Ruinas-do-Silencio.ldtk) e conferi a abertura no [LDtk 1.5.3](ldtk.png). Os [990 ajustes de células](collision.log) alteram plataformas unidirecionais em todas as salas. As 163 faixas passaram a 157. O terreno sólido, as entidades e as conexões continuam idênticos. A leitura das duas rotas, dos nichos e dos três atalhos existentes foi reforçada. Nenhuma passagem nova foi aberta. As molduras das entradas seguem as coordenadas das transições atuais.

A [estrutura de apoio](../../relief.h) e os [acabamentos](../../compositions.h) usam a arte existente. As zonas de pouso seguem o mapa. Arcos, vegetação e raízes em segundo plano são atravessáveis. Os testes de geometria não medem a coincidência de cada pixel semitransparente com a colisão. A direção seguiu os critérios de alcance e progressão de [Platformer](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/genres/platformer/) e [Level Design](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/level-design/).

Para acabamento em Krita, priorizar três terminações assimétricas de xisto no Abismo, duas quinas de aqueduto com erosão no Canal e uma transição raiz–rocha no Jardim. Usar arquivos KRA em camadas e exportar PNG RGBA com a linha de contato registrada. As superfícies sólidas ainda têm alguns cantos ortogonais visíveis. Nenhuma arte externa nova foi incluída.

## Verificação

- [Rotas e saves](routes.log) com 269 superfícies, 32.960 estados de progressão, duas rotas principais, três atalhos e três descansos. [29 travessias pelas 15 conexões](region_transitions.log). [Quatro NPCs, 44 nós e 176 combinações](npc_test.log). [Dispersão determinística](scatter_test.log).
- [Varredura de 991 quadros](region_views.log) com 126 recursos amostrados. O P95 chegou a 21,72 ms no Coro e 18,44 ms no Santuário. A varredura inclui mudanças de posição, progressão e carregamento.
- [Câmera contínua](design_bench.log) em Linux, 180 quadros por sala após seis de aquecimento. Em 56 de 1.800 quadros a renderização passou de 16,67 ms, sobretudo na Ponte e no Coro. O teste não cronometra simulação nem apresentação. Não garante 60 FPS sustentados.
- [Windows x64](windows.txt) com 28 recursos verificados. Partida salva [carregada](windows-wine.jpg) e [movimento pelo teclado](windows-walk.jpg) via Wine. Sem execução em Windows nativo.
- [OpenOrbis](ps4.txt) com 28 verificações do pacote. O [teste de leitura](../../tools/design_stream_check.py) compara os registros ativos da Nascente, o IntGrid e os fluxos de interface e Guardião extraídos do PKG. A versão do console exclui as antigas camadas de panorama 0, 10 e 18. O CE-34878 relatado anteriormente continua sem confirmação de correção em hardware.

Para repetir as capturas, compile [design_views.cpp](../../tools/design_views.cpp) com C++14 e os mesmos recursos de region_views. Na raiz do projeto, encaminhe a saída do executável para `python3 tools/design_views.py pasta_de_saida`. O [benchmark](../../tools/design_bench.cpp) usa os mesmos pontos de observação.
