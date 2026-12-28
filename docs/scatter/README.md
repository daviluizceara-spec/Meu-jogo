# Travessia 01.30 · Composição orgânica

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.30/docs/scatter/Travessia-130.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.30/docs/scatter/Travessia-130.pkg) · [SHA-256](SHA256.txt)

No PC, pressione **F8** durante a exploração para alternar entre a composição anterior e a nova. A escolha vale apenas para a sessão. No encontro com o Guardião, a composição da arena continua fixa.

## Direção e edição

O [sistema](../../scatter.h) lê os blocos já interpretados pelo carregador LDtk. Não escreve no mapa ou no save. Reaproveita apenas recortes da galeria do jogo. O perfil mineral reserva juncos e flores aquáticas para as cotas baixas do Canal. O xisto concentra ametistas nas manchas de ruído positivo. O Jardim recebe mais folhagem, enquanto os salões usam intervalos maiores e tons quentes. O centro do Coro fica livre para o altar.

- Em `profiles`, os índices repetidos dão maior peso ao recorte. Depois das listas de chão e teto vêm passo, largura mínima, amplitude, densidade, influência do agrupamento, chance de espelhar, variação de luminosidade e cor RGB. `biome` associa salas aos perfis.
- Em `masks`, use sala, x, y, largura, altura e percentual. Zero proíbe qualquer interseção. Outros valores multiplicam a densidade local. A origem é o canto superior esquerdo em pixels LDtk.
- Em `pins`, use sala, índice da galeria, x, y, largura assinada e face. As peças manuais têm prioridade, mas precisam de apoio válido e respeitam áreas reservadas. Ajustes exigem recompilação.
- Dois campos Perlin em escalas distintas modulam a distribuição. A semente local independe do combate. O carregamento gera uma lista por sala ordenada por X. A câmera seleciona um intervalo por busca binária e descarta posições fora da faixa vertical. O compositor por software processa quatro pixels por vez com SSE2 quando disponível, sem criar texturas ou passes de tela adicionais.

## Comparação a 1920 × 1080

As colunas mostram o tempo em milissegundos da composição anterior e da atual. Clique nas imagens para ampliar.

Sala | Peças | Mediana | P95 | Antes | Depois
---|---:|---:|---:|---|---
Nascente | 27 | 8.99 → 9.10 | 10.45 → 10.49 | ![Antes](A-off.jpg) | ![Depois](A-on.jpg)
Átrio | 24 | 7.26 → 7.49 | 8.44 → 8.58 | ![Antes](B-off.jpg) | ![Depois](B-on.jpg)
Ponte | 32 | 9.72 → 9.97 | 11.65 → 13.54 | ![Antes](C-off.jpg) | ![Depois](C-on.jpg)
Abismo | 53 | 6.62 → 6.72 | 9.34 → 9.37 | ![Antes](D-off.jpg) | ![Depois](D-on.jpg)
Arquivo | 40 | 7.48 → 7.60 | 8.71 → 8.77 | ![Antes](E-off.jpg) | ![Depois](E-on.jpg)
Canal | 63 | 6.96 → 7.08 | 8.20 → 8.92 | ![Antes](F-off.jpg) | ![Depois](F-on.jpg)
Jardim | 39 | 7.32 → 7.40 | 8.44 → 8.46 | ![Antes](G-off.jpg) | ![Depois](G-on.jpg)
Coro | 22 | 7.34 → 7.38 | 8.74 → 8.43 | ![Antes](H-off.jpg) | ![Depois](H-on.jpg)
Vigília | 28 | 6.25 → 6.35 | 7.15 → 7.52 | ![Antes](I-off.jpg) | ![Depois](I-on.jpg)
Santuário | 9 | 6.52 → 6.58 | 7.91 → 7.74 | ![Antes](J-off.jpg) | ![Depois](J-on.jpg)

## Evidências e limites

- O [teste de composição](../../tools/scatter_test.cpp) verificou apoios, exclusões, sobreposições entre instâncias, peças manuais, reprodução com a mesma semente e variação com outra. Foram 337 peças e 12.344 bytes para o objeto e a capacidade reservada das listas, sem contar o alocador ou a galeria compartilhada. Reconstrução com capacidade já reservada em 1,232 ms.
- [Benchmark local Linux](bench.log) com 120 quadros por modo e sala, câmera parada e em movimento, ordem alternada, iluminação e gradação ativas. Média das medianas de renderização de 7,45 para 7,57 ms. Acima de 16,67 ms foram 9 de 1.200 antes e 4 de 1.200 depois. A amostra não mede simulação, apresentação ou estabilidade no console.
- [Varredura](region_views.log) de 1.015 quadros e [29 travessias](region_transitions.log) pelas 15 conexões. As verificações geométricas não substituem a avaliação artística de cada enquadramento.
- [EXE x64](windows.txt) com 28 recursos conferidos, filme e legendas. Partida carregada no Wine e F8 testado na Nascente com [decoração ativa](wine-on.jpg) e [composição anterior](wine-off.jpg). Os contadores instantâneos de 60 e 52 FPS dessas capturas não constituem um benchmark.
- [PKG OpenOrbis](ps4.txt) com 28 verificações estruturais. Após extração, vídeo, região e NPCs coincidiram com os originais. Sem validação em Windows nativo ou PS4 físico. O CE-34878 relatado no console continua sem confirmação de correção.

### Variação nos enquadramentos da região

A varredura troca de posição e estado de progressão e inclui o encontro do Guardião. O P95 da Nascente foi 46,43 ms com compilação paralela, 19,30 ms [durante a publicação](upload.log) e 14,60 ms [sem essas tarefas](isolated.log). Na última passagem o Santuário atingiu 18,28 ms no P95 em 34 quadros. São amostras pequenas em máquina compartilhada. Os resultados não garantem 60 FPS constantes e não isolam a causa dos picos.
