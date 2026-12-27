# Nascente · 01.20

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.20/docs/nascente-v3/Travessia-120.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.20/docs/nascente-v3/Travessia-120.pkg)

No PC, use apenas o executável em uma pasta sem mapa LDtk externo. Um save em outra sala exige voltar à Nascente. A abertura, as legendas e os recursos da partida estão embutidos.

| Enquadramento | 01.19 | 01.20 |
|---|---|---|
| Entrada | [Antes](https://github.com/daviluizceara-spec/Meu-jogo/blob/v01.20/docs/nascente-v3/antes.jpg) | [Depois](https://github.com/daviluizceara-spec/Meu-jogo/blob/v01.20/docs/nascente-v3/view0.jpg) |
| Canal inferior | [Antes](https://github.com/daviluizceara-spec/Meu-jogo/blob/v01.20/docs/nascente-v3/fundo-antes.jpg) | [Depois](https://github.com/daviluizceara-spec/Meu-jogo/blob/v01.20/docs/nascente-v3/view5.jpg) |

Os seis enquadramentos do renderizador posicionam o personagem para inspecionar a cena. [A captura do EXE no Wine](https://github.com/daviluizceara-spec/Meu-jogo/blob/v01.20/docs/nascente-v3/windows.jpg) mostra o retorno ao banco com F3 ativo.

A escala de 85% afeta apenas o desenho na Nascente, com pivô nos pés. A colisão do personagem conserva o tamanho original e pode ultrapassar o contorno visível. A mão ancora o rastro. O HUD mantém vida e cura em 76% do tamanho anterior. A oclusão é uma aproximação 2D por sombras suaves sob plataformas e pés.

[Validação da sala](testes.txt) · [Validação OpenOrbis](ps4.txt) · [SHA-256](SHA256.txt)

O tempo de CPU mede a renderização em Linux. O teste do executável usou Wine e áudio virtual. O PKG passou por extração, comparação do cenário descomprimido e da abertura com os arquivos originais. Instalação e desempenho no console continuam sem verificação.
