# Travessia 01.64 · Mundo Vivo

[Prévia de 21 segundos com áudio do jogo](previa.mp4) · [Dez salas](dez-salas.jpg) · [Execução Windows via Wine](windows.jpg) · [Resultados](validacao.txt)

Os efeitos usam 35 dos 36 sprites verificados no pacote. O coral fica reservado até existir um encaixe adequado. Cada sala tem composição própria nos planos intermediário, próximo e frontal, sob a iluminação da cena. A geometria, os saves, o combate, os diálogos, a música e as cinematográficas continuam usando os dados anteriores.

O compositor C++/SDL2 usa recortes com alfa pré-multiplicado, culling por instância e intervalos de pixels opacos por linha. Faixas deformáveis mantêm o pivô de tecidos e plantas fixo, sem exigir SDL_RenderGeometry. As cascatas da Nascente e do Canal combinam os quadros 1.8 com espuma, gotículas e ondulação. O fluxo usa camadas pintadas e fase contínua. Aves e mariposas pousam em apoios verificados, antecipam e levantam voo quando o jogador se aproxima. O relógio segue a simulação e congela em pausa. O perfil reduzido omite parte dos efeitos frontais e a deformação secundária.

Os seis OGG fornecidos foram verificados e convertidos para WAV estéreo a 24 kHz, formato já aceito pelo mixer nos dois alvos. O ambiente ativo e o anterior se cruzam por ganho, mantendo o cursor ao entrar numa sala do mesmo perfil. A água usa um loop único, com posição, atenuação e oclusão dos emissores próximos. A arena mantém seu próprio som. O roteiro semeado atingiu 14.082 de 32.767 no mixer, sem clipping, e comprovou água local sem alvo sonoro nas salas secas. O núcleo fornecido passou no ensaio de 7.200 amostras, com verificação de âncoras e índices.

Em Linux, no mesmo roteiro de câmera, o P95 passou de 8,24 para 8,76 ms na Nascente, de 8,78 para 10,67 ms no Jardim e de 10,50 para 12,13 ms no Coro. No ensaio adicional das dez salas, o Coro chegou a 18,99 ms no P95. Houve picos acima de 16,67 ms. Os 60 FPS seguem como meta. As 29 direções de passagem passaram no ensaio de carregamento e chegada; a mais lenta levou 160 ms.

O EXE x64 abriu no Wine e carregou o encontro a partir do save. A build OpenOrbis compilou e o PKG passou nas 28 verificações do empacotador. Estabilidade e FPS em PS4 físico continuam sem medição. [SHA-256](sha256.txt)

Reimportação com `python3 tools/mundo-vivo.py /caminho/do/zip-extraido`. O caminho deve conter a pasta `mundo_vivo/`. A gravação usa `tools/vivo_review.cpp` com o compositor e o mixer reais.
