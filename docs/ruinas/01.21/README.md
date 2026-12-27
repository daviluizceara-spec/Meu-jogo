# Ruínas do Silêncio · Travessia 01.21

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.21/docs/ruinas/01.21/Travessia-121.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.21/docs/ruinas/01.21/Travessia-121.pkg) · [SHA-256](SHA256.txt)

No PC, abra apenas o executável em uma pasta sem mapa LDtk externo. O jogo usa o save existente. F3 alterna o contador de FPS.

## Comparação

[Versão anterior](../referencia-01.20/salas.jpg) · [Desvios e opcionais](desvios.jpg) · [Combate e guincho](detalhes.jpg) · [29 pontos de chegada](chegadas.jpg) · [Captura do EXE no Wine](windows.jpg)

![Nascente, Átrio, Ponte, Abismo, Arquivo, Canal, Jardim, Coro, Vigília e Santuário](salas.jpg)

As imagens da grade usam os mesmos pontos da referência 01.20. A folha de chegadas segue a ordem de [travessias](region_transitions.log). As miniaturas são inspeções estáticas com progresso inicial, inclusive nos pontos que exigem desbloqueio. O teste de travessias usou os estados liberados.

## Composição e desempenho

A importação verifica a ordem dos IDs e os hashes, dimensões e transparência dos 106 PNGs do [manifesto](../../../arte/regiao/manifesto.json). A [composição](../../../compositions.h) segue o [plano por sala](../../../arte/regiao/composicao.json). Os fundos usam enquadramento proporcional com margem, suavização e JPEG de qualidade 94 no pacote. Os sprites usam alfa pré-multiplicado e compressão sem perdas após redução para o tamanho de exibição. Os originais permanecem no repositório.

A câmera desloca o panorama a 0,18 da velocidade do mundo, com limite nas bordas. A decoração intermediária usa 0,65 e os elementos próximos usam 1,08. A geometria do terreno vem do LDtk. O guincho decorativo representa o estado travado, preservando a animação original do mecanismo ativo. O protagonista conserva a escala visual de 85% da Nascente em toda a região, com as áreas de combate originais.

- [Renderização por sala](render.log) em Linux com GCC, C++14 e otimização O3. O teste cobre 1.014 quadros em 1920 × 1080, incluindo uma amostra da arena. O tempo mede a CPU, sem a apresentação na tela. Cobertura opaca e amostragem de texturas não garantem ausência de toda emenda visual.
- [Exploração](ruins_test.log) com 278 superfícies, duas rotas, atalhos, recompensas e salvamento. [Validação da Nascente](calcario_test.log) com os estados interativos. A memória informada nesse teste mede apenas os recursos antigos da sala.
- [Transições](region_transitions.log) com troca de panorama em SDL, chegada e descarte do fundo anterior. O jogo mantém o panorama da sala atual e antecipa apenas o próximo durante a saída.
- [EXE](windows.txt) com 27 recursos descomprimidos e comparados, vídeo e legendas incluídos. [Registro da abertura](abertura.txt) no Wine com saída de áudio virtual.
- [PKG](ps4.txt) com 28 verificações. Após a extração, o arquivo da região, a abertura e os dados descomprimidos da Nascente coincidiram com os originais da compilação. A execução em Windows nativo e PS4 físico ainda precisa de validação.

## Reprodução dos testes

Execute `python3 -B tools/region_art.py` e `python3 -B tools/nascente.py` com os demais recursos de execução disponíveis. O [procedimento de referência](../referencia-01.20/) permanece válido. Para testar o carregamento em paralelo, compile também `tools/region_transitions.cpp` com SDL2, sem definir NDEBUG. Para a compilação multiplataforma, siga a [preparação do FFmpeg](../../abertura/).
