# Nascente · Calcário · Travessia 01.14

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/calcario/Travessia-114.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/calcario/Travessia-114.pkg) · [Percurso em 1080p60, sem áudio](Nascente.mp4) · [Testes](testes.txt) · [SHA-256](SHA256SUMS)

No PC, baixe apenas o EXE e abra em uma pasta local vazia. Uma cópia externa de `Ruinas-do-Silencio.ldtk` ao lado do EXE tem prioridade sobre o mapa interno. A versão preserva o progresso salvo. Se já estiver em outra sala, retorne à Nascente. Use **A/D** para andar, **Espaço** para saltar e **F3** para exibir os FPS.

![EXE executado no Wine após o salto do descanso até a balsa](windows.png)

## O que avaliar

- **0–6 s** · Contato dos pés no piso, emendas e mudança de altura junto da balsa.
- **7–14 s** · Pontas livres e transparência sob os dois primeiros saltos sobre o poço.
- **15–32 s** · Plataformas de larguras diferentes e encontro da travessia inferior com o piso.

Só as superfícies de apoio da Nascente receberam arte. Paredes, volumes sob a pedra, fundo e objetos continuam provisórios. O musgo faz parte dos [11 PNGs fornecidos](../../arte/ruinas/plataformas/). Todos foram comparados byte a byte com o pacote. O arquivo LDtk, o carregador de colisões e a física permanecem idênticos à versão anterior.

## Registro da arte

O [importador](../../tools/calcario.py) usa a conversão do inventário 10.6 com alfa pré-multiplicado. A escala é de 2 px de origem por unidade do mapa e projeção de 2/3 em 1080p. A linha de apoio atravessa a superfície da pedra, abaixo do musgo. O derivado de execução conserva a altura da tela de desenho e limita a largura ao intervalo contínuo de alfa ≥ 200 na linha de apoio. Ocupa 216.276 bytes antes da compressão do EXE.

| Recurso em ordem de variante | PNG | Linha dos pés em 1080p, base zero | Largura útil em 1080p |
|---|---|---|---|
| Piso | 512 × 192 | 9, 14, 14, 14 | 123, 102, 104, 110 |
| Passo | 512 × 128 | 9, 11, 12 | 154, 167, 144 |
| Ponta esquerda | 128 × 128 | 8, 8 | 34, 31 |
| Ponta direita | 128 × 128 | 8, 8 | 38, 35 |

O [renderizador](../../calcario.h) encaixa as peças por sobreposição, sem esticar a textura. Espelha a segunda ponta esquerda na exibição para orientar o suporte para dentro. As pontas ficam nas extremidades livres das plataformas atravessáveis. O vão inferior liga dois pisos e dispensa arremates. O número de peças independe do arredondamento da câmera.

## Verificação

O [teste de encaixe](../../tools/calcario_test.cpp) reconstrói os apoios a partir das células, identifica os 11 desenhos no resultado e compara as faixas sobre preto e branco. Foram verificadas 50.784 amostras na linha dos pés, com nove combinações de arredondamento, nos 12 trechos sólidos e 9 plataformas. Nenhuma amostra ficou abaixo do limite de cobertura. Os pixels laterais permaneceram livres. O percurso automatizado usa comandos de movimento e verifica oito aterrissagens, incluindo a saída inferior.

O tempo de renderização em CPU no Linux foi de 3,07 ms na mediana e 5,04 ms no percentil 95 em 1.918 quadros, sem apresentação na tela nem codificação. Os 14 testes do importador e os 12 programas de regressão passaram. O EXE abriu isolado no Wine, com movimento e salto. O PKG 01.14 para homebrew passou em 28 verificações do PkgTool. Windows nativo e PS4 físico ainda precisam de avaliação.

Para reproduzir no Linux com as [dependências do projeto](../../README.md) e Pillow, use a raiz do repositório.

```sh
bash tools/build-rig.sh
python3 -B tools/arte_test.py
mkdir -p build/cal/saves
g++ -std=c++14 -O3 tools/calcario_test.cpp -lSDL2 -o build/cal/test
build/cal/test
bash tools/test-advanced.sh
```
