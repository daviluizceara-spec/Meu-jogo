# Ruínas do Silêncio · 01.24

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.24/docs/biomas/Travessia-124.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.24/docs/biomas/Travessia-124.pkg) · [SHA-256](SHA256.txt)

![Salas A a J em ordem de leitura](salas.jpg)

| Família | Capturas do motor e composição |
|---|---|
| Calcário | [Nascente](A.jpg) com a fonte sob o arco e a margem junto ao banco. [Canal](F.jpg) com dois vãos sobre a água. |
| Ruínas | [Átrio](B.jpg) com pedestal do sino, [Arquivo](E.jpg) com galeria sustentada e [Coro](H.jpg) com contrafortes laterais e rosácea livre. |
| Xisto | [Ponte](C.jpg) com núcleo mineral revestido e [Abismo](D.jpg) com saliências alternadas nas paredes da fenda. |
| Jardim | [Jardim](G.jpg) com raízes ao redor da clareira, plantas pendentes e apoio sob a Jardineira. |
| Santuário | [Vigília](I.jpg) com pilares sob o cais, [Santuário](J.jpg) com moldura cerimonial e [arena](J-boss.jpg) livre para o Guardião. |

O [importador](../../tools/region_art.py) valida o manifesto, os arquivos e a associação das famílias. Os 106 registros anteriores permanecem idênticos. Os 20 módulos adicionais usam alfa pré-multiplicado e até 384 px no lado maior no arquivo de execução. Os originais ficam em [arte/biomas](../../arte/biomas/). Os dois pacotes de terceiros citados como candidatos no material não estão incluídos.

As [composições](../../compositions.h) usam coordenadas da versão aprovada do LDtk. As cornijas acompanham o terreno. Os arcos de fundo usam parallax a 90%. Os apoios recuados são atravessáveis. Alguns degraus de salto continuam separados, sobretudo no Abismo. Uma edição da geometria exige revisar os encaixes visuais.

## Verificação

- [Exploração](ruins_test.log) com 278 superfícies, 32.960 estados, rotas, retornos, salvamento e atalhos. [Transições](region_transitions.log) com 29 chegadas em 15 conexões.
- [Quatro NPCs](npc.log) com 176 combinações de condições, recompensas e recarga. O código de combate, a cinematográfica, os saves e o mapa permanecem inalterados.
- [Amostragem com capturas](render.log) em 1.015 vistas com cobertura opaca. O teste registra os módulos desenhados antes da sobreposição das camadas. A Ponte chegou a 17,20 ms no percentil 95 durante a coleta. Na [medição isolada](solo.log), sem gravação de imagens, o percentil 95 por sala ficou entre 7,77 e 15,00 ms. Linux, GCC O3, CPU em 1920 × 1080, sem física, áudio ou apresentação. As capturas são posições de teste, sem uma partida contínua.
- [EXE no Wine](windows.jpg) com o contador na Nascente e [28 arquivos conferidos](win.txt). [PKG](ps4.txt) com 28 verificações e comparação de região, NPCs e vídeo após extração. Execução em Windows nativo e PS4 físico pendente. A meta de 60 FPS depende do hardware.

Para reproduzir, gere os recursos com os importadores da versão anterior, incluindo tools/npc.py e a versão atual de tools/region_art.py. Compile tools/region_views.cpp com C++14, O3 e asserções habilitadas. Sem argumentos mede o desenho. Dois diretórios existentes recebem respectivamente miniaturas PPM e capturas BGRA de 1920 × 1080.
