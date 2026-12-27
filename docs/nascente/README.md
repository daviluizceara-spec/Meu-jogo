# Travessia 01.15 · Nascente

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/nascente/Travessia-115.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/nascente/Travessia-115.pkg) · [Vídeo de gameplay](Nascente-115.mp4) · [Resultados](testes.txt) · [SHA-256](SHA256SUMS)

**No Windows, baixe apenas o EXE em uma pasta local vazia.** O jogo inclui SDL2, áudio, arte e o mapa. Uma cópia externa de `Ruinas-do-Silencio.ldtk` ao lado do EXE tem prioridade. O salvamento anterior continua válido. Se o personagem estiver em outra sala, volte à Nascente para avaliar a arte.

Use **A/D** para andar, **Espaço** para saltar, **E** para interagir e **F3** para ver os FPS.

![Descanso da Nascente no EXE em execução pelo Wine](windows.png)

## O que observar na prévia

| Tempo aproximado | Trecho |
|---|---|
| 0–7 s | Banco, pulso de descanso e balsa travada |
| 7–18 s | Concha, plataformas de calcário e paralaxe dos arcos |
| 18–36 s | Bifurcação, xisto e descida até o dreno |
| 37–56 s | Segunda gravação com progresso de teste após a vitória, guincho, reservatório, pluma e retorno |

O roteiro usa os comandos de movimento, o renderizador e o áudio do jogo. Há uma troca de salvamento de teste entre os percursos. Nenhum desbloqueio foi acrescentado à versão jogável. O guincho depende da vitória sobre o Guardião e a balsa depende da ligação pela Vigília.

## Integração

O [pacote original](../../arte/ruinas/) cobre os 135 arquivos da sala A no [inventário](../10.6/). Os 11 PNGs de calcário coincidem com a versão 01.14. Os arquivos fornecidos contêm quadros derivados de montagens. A integração preserva esses desenhos e sua resolução de origem. A apresentação das outras nove salas permanece igual.

| Camadas | Tratamento |
|---|---|
| 0 e 10 | Fundos com deslocamento de 12% e 38% nos dois eixos, com sangria para tremores. |
| 20–25 | Concha e faixa de água, reservatório, dreno, suportes, cais e vãos. A névoa na base da concha separa o monumento dos apoios jogáveis. |
| 30–34 | Paredes recortadas pela grade de sólidos, oclusão por profundidade e alternância de variantes. Cordas, sal, musgo e gotas com inícios defasados. |
| 40–41 | Dois materiais e 22 peças. Encaixe pela linha pintada de apoio. Pontas livres e junção contínua na saída inferior. |
| 45–52 | Máscara L8 do banco e pulso de 10 quadros. Balsa e guincho com correção horizontal das margens de 6 e 5 pixels por estado, respectivamente. Comando de retorno e pluma que desaparece após a coleta. |
| 60 e 70 | Personagem na escala anterior. Recortes nos limites laterais antes do HUD. |

O [importador](../../tools/nascente.py) lê as dimensões e os pivôs do catálogo. O retângulo de armazenamento é comum a todos os quadros de cada sequência, com compensação da origem. Os quadros 1 e 10 do pulso são transparentes no pacote e mantêm sua duração. Os ciclos usam 12 desenhos por segundo. As paredes são compostas uma vez sobre a máscara do LDtk, compactadas por linha e liberam as texturas de origem após a composição.

## Verificação

- O teste de contato cobre 12 pisos, 9 plataformas e 50.784 amostras sobre preto e branco. A máscara de paredes foi comparada pixel a pixel com o IntGrid projetado em 2.560 × 1.920. A cobertura dos fundos foi testada em 25 posições da câmera.
- Na passagem de desempenho sem codificação, o tempo de renderização em CPU no Linux ficou em 5,39 ms na mediana e 6,65 ms no percentil 95. São 3.369 quadros de 1.920 × 1.080. A medição exclui apresentação de vídeo e carregamento inicial.
- Texturas e faixas de parede residentes ocupam 45.190.500 bytes, cerca de 43,1 MiB. A conta exclui os outros sistemas do jogo e a memória temporária de carregamento.
- O EXE foi aberto isoladamente no Wine. A leitura de cada recurso incorporado foi conferida com os dados de entrada. O PKG 01.15 passou pela validação do PkgTool. O desempenho em Windows nativo e PS4 físico ainda precisa ser medido.

### Reprodução no Linux

Com as [dependências do projeto](../../README.md) instaladas, execute na raiz do repositório. O roteiro usa apenas a pasta de teste `build/nas/saves` e redefine seus dois slots ao iniciar.

```sh
bash tools/build-rig.sh
python3 -B tools/arte.py validar arte/ruinas --sala A
python3 -B tools/arte_test.py
mkdir -p build/nas/saves
g++ -std=c++14 -O3 tools/calcario_test.cpp -lSDL2 -o build/nas/test
build/nas/test
bash tools/test-advanced.sh
```
