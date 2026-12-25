# Comparativo do ciclo de 2,5 s

| Variante | Poses/s | Intervalo a 60 Hz | Dados em disco (MiB) | Memória dos dados e buffers (MiB) | Carga (ms) | Decodificação média por atualização (ms) |
|---|---:|---|---:|---:|---:|---:|
| Original 150 | 60 | 1 atualização | 134,23 | 224,95 | 1902,23 | já decodificado |
| 30 | 12 | 5 atualizações | 6,37 | 8,51 | 0,38 | 0,033 |
| 60 | 24 | alterna 3 e 2 | 10,79 | 12,93 | 0,59 | 0,065 |
| 150 | 60 | 1 atualização | 21,55 | 23,69 | 1,43 | 0,166 |

Medições de carga no Linux x64 com arquivos em cache, mediana de sete execuções da rotina de carga. O original decodifica todos os PNGs e reduz para 627 × 627 antes de exibir. A nova versão lê um único arquivo em memória, prepara a superfície e decodifica a primeira pose. O custo restante ocorre durante a reprodução. A média de decodificação inclui 450 atualizações a partir da memória, sem desenhar. Os valores não medem o tempo total de abertura, a leitura a frio ou o desempenho no PS4.

A memória é calculada pelos tamanhos dos buffers residentes, sem contar janela, bibliotecas, alocador ou memória gráfica. O original conserva 150 superfícies ARGB8888 de 627 × 627. Cada versão otimizada conserva seu arquivo compactado e dois buffers de 456 × 615 × 4 bytes. Uma textura dinâmica adicional requer cerca de 1,07 MiB na via acelerada.

## Qualidade e fluidez

A escala da apresentação continua em 50% do PNG de 1254 × 1254. O recorte comum preserva as coordenadas pelo deslocamento de 61 pixels à direita e 2 para baixo. O armazenamento usa LZ4 sem perdas, com um quadro completo a cada 15 e diferenças exatas de bytes entre eles. As 450 apresentações das três versões foram comparadas com as capturas RGB de referência em SDL2 por software, sem divergências. A amostragem reduzida usa os quadros originais mais próximos. Pular apresentações em hardware lento pode prejudicar a fluidez.

O avanço em passos é mais evidente nas pontas do manto com 30 poses. Com 60 a amplitude de cada passo diminui, mas o intervalo alternado pode introduzir irregularidade. A versão de 150 conserva todas as mudanças sutis da respiração e do tecido.

## Atlas e aceleração

O ensaio comparou uma textura dinâmica de 456 × 615 e quatro atlas RGBA sem preenchimento, três de 3648 × 3690 e um de 2736 × 615. A área útil total dos atlas ocupa 160,47 MiB. O ensaio usou SDL2 OpenGL offscreen com Mesa llvmpipe, renderização por CPU e glFinish a cada apresentação. Uma volta de 150 quadros após carregar os dados indicou 0,48 ms de preparação e 1,48 ms por apresentação com a textura dinâmica. Os atlas exigiram 109,83 ms de preparação e 1,11 ms por apresentação. A textura dinâmica foi escolhida pelo menor custo de memória e inicialização. Os resultados de OpenGL são locais e não estimam a GPU do PS4 ou do Windows.

O SDL2 do OpenOrbis usado aqui referencia o renderizador por software. O PKG segue a via de superfície do exemplo oficial. A versão Windows tenta aceleração com retorno ao software. O teste físico dos dois sistemas segue pendente.
