# Ruínas do Silêncio · Inventário de cenário 10.6

[Planilha por sala e categoria](Inventario.xlsx) · [Arquivos](arquivos.csv) · [Catálogo de autoria](catalogo.csv) · [Âncoras e plataformas](salas.json) · [Importador](../../tools/arte.py) · [Testes](../../tools/arte_test.py)

A planilha cobre as dez salas da versão 01.13b. Abra **Por sala** para separar uma encomenda, **Arquivos** para conferir a entrega e **Âncoras** para localizar os pontos do LDtk. Os 557 PNGs são arquivos previstos para o cenário jogável. Herói, criaturas, Guardião, HUD e efeitos de combate continuam com os recursos existentes. As reservas de cena, NPC e inscrição permanecem livres de conteúdo narrativo.

| Categoria | Famílias | Variações incluindo a primeira | Famílias animadas | PNGs com quadros |
| --- | ---: | ---: | ---: | ---: |
| Plataformas | 24 | 66 | 0 | 66 |
| Paredes | 30 | 85 | 0 | 85 |
| Arquitetura | 38 | 49 | 0 | 49 |
| Fundos parallax | 20 | 20 | 0 | 20 |
| Decorações | 31 | 63 | 9 | 177 |
| Objetos interativos | 45 | 47 | 11 | 160 |
| **Região** | **188** | **330** | **20** | **557** |

## Escala e composição

A referência **H** é a altura de 304 u da silhueta em repouso, medida no [teste de enquadramento](../10.5/testes.txt). A câmera mostra 2.880 × 1.620 u em 1.920 × 1.080 px. Assim, 1 H ocupa cerca de 203 px. A caixa física permanece em 94 × 272 u. A planilha compara a largura e a altura da tela de pintura, incluindo as margens, a essa mesma referência.

| Sala | Extensão em u | Trechos Platform | Marco e tratamento local |
| --- | ---: | ---: | --- |
| A · Nascente | 3.840 × 2.880 | 9 | Concha partida e mudança de calcário para xisto na bifurcação. Separar o cais, o guincho e a câmara alta. |
| B · Átrio | 3.360 × 2.880 | 12 | Sino deitado. Os três sinos menores têm um, dois e três entalhes na ordem dos marcadores. |
| C · Ponte | 5.760 × 1.920 | 16 | Costelas de casco sustentam madeira naval. Preservar o vão do ressonador e a silhueta da escada 14. |
| D · Abismo | 2.880 × 4.800 | 37 | Cabo sem contrapeso na Fenda. Usar xisto na base e manter os dois pontos do voo livres. |
| E · Arquivo | 5.280 × 2.880 | 25 | Leques de argila indicam a subida à presilha. A seda em contrafluxo sinaliza a passagem 13. |
| F · Canal | 7.200 × 2.880 | 19 | Canaleta com borda de sal. Separar o vidro da bica e reduzir detalhe atrás da trajetória de Nácar. |
| G · Jardim | 3.840 × 2.880 | 18 | Raízes no berço suspenso. Distinguir a pena do alto da alça de retorno 15. |
| H · Coro | 5.760 × 2.880 | 13 | Tubos cerâmicos enquadram a arena. Reservar a quebra do tubo para a descida do contrapeso. |
| I · Vigília | 5.760 × 1.920 | 10 | Banco sob chaminé, cais a oeste e nicho leste livre. A lanterna marca a pausa. |
| J · Santuário | 2.880 × 1.920 | 4 | Abóbada alinhada à câmera do duelo. A faixa móvel cobre 400 u durante a luta. Deixar livre a barra do Guardião. |

- **Pisos.** Usar os seis materiais do [plano original](../10.2/som.csv). Nos trechos de 224 a 1.456 u, reservar 64 u por ponta e repetir ou recortar o centro em múltiplos de 16 u. A linha de apoio fica em Y = 16 px da imagem. Para trechos sólidos menores, recortar as pontas no centro do apoio. Recortar as massas pelo IntGrid. A colisão vem sempre do LDtk.
- **Reuso.** Alternar centros, pontas e desgaste por posição estável, mantendo a escolha no retorno. Evitar centros idênticos consecutivos. Nas quinas, v01 a v04 correspondem a NO, NE, SE e SO. Nos sinos usar o campo Nome. Cada sala possui silhueta focal, fundos e ação local próprios.
- **Camadas.** 00 e 10 são fundos, 20 a 25 arquitetura e movimento local, 30 a 34 paredes e detalhes, 40 e 41 contatos, 45 luz, 50 e 52 objetos e eventos, 60 atores, 70 bordas próximas. Nenhum recorte deve encobrir pés, portas ou golpes. Somente o chefe tem barra visível.
- **Fundos.** Proposta de deslocamento de 12% e 38% da câmera nos dois eixos. À vista útil de 2.560 × 1.440 px acrescentar 128 px de sangria por lado. Sobre a base de 2.816 × 1.696 px somar, em cada eixo, a extensão `(sala − vista em u) × fator × 8/9` arredondada para cima ao próximo múltiplo de 8 px. O catálogo já inclui as extensões, como a largura de 4.280 px do plano médio do Canal.
- **Fontes.** Preservar os mestres focais e as dez ações do [plano de arte](../10.2/arte.csv). Trabalhar em KRA sRGB de 16 bits por canal. Agrupar módulos de piso em seis pranchas de 2.048 × 1.024. Manter KRA e estudos fora da pasta de entrada. Exportar as telas individuais do inventário. Elementos pequenos usam 2 px/u, mestres focais 1 px/u e fundos 8/9 px/u.
- **Eventos.** Estados como escada recolhida, intermediária e aberta são arquivos distintos. O estado persistente escolhe a pose final. A 12 fps, sustentar cada desenho por cinco quadros a 60 Hz. Não duplicar a primeira pose no fim do ciclo. Preservar tela e pivô. Não atrasar a ação do jogo.
- **Âncoras.** Pivô em pixels de autoria a partir do canto superior esquerdo, inclusive a borda final. O JSON usa coordenadas locais em u, Y para baixo. Cada trecho é `[x, y, largura]`. Os pontos trazem IID, origem LDtk e âncora visual. As passagens usam o apoio calculado pelo carregador. Ressonador e vidro ficam 325 e 134 u acima da origem. Os vínculos indicam peças candidatas. Evitar sobrepor estados incompatíveis.

## Importação offline

Use Python 3.10 ou mais recente na raiz do repositório. A conferência do catálogo usa apenas a biblioteca padrão. Para validar e importar use Pillow com suporte ICC. O openpyxl só é necessário para republicar a planilha. No Windows, pode-se substituir `python3` por `py -3`.

```sh
python3 tools/arte.py conferir
python3 -m pip install "Pillow>=11" "openpyxl>=3.1"
python3 tools/arte.py validar caminho/para/pngs --sala A --parcial
python3 tools/arte.py importar caminho/para/pngs --sala A
python3 tools/arte.py importar caminho/para/pngs
```

Use os caminhos da coluna **Arquivo** de [arquivos.csv](arquivos.csv), como `plataformas/calcario_piso_v01.png` e `decoracoes/a_concha_gesto_v01_f001.png`. Respeite maiúsculas e minúsculas. Cada variação começa em v01 e cada sequência em f001. A opção `--parcial` aceita famílias ausentes e exige todos os quadros e variações de cada família iniciada. Sem essa opção a sala ou região solicitada precisa estar completa.

A importação valida automaticamente o mapa, o catálogo, os vínculos, a cobertura dos fundos, os nomes, a numeração, os canais de 8 bits, o tamanho, a integridade do PNG e a transparência. RGBA8 exige alfa reto. RGB8 é opaco. L8 é uma máscara de intensidade. Exportar em sRGB. Arquivos sem perfil são interpretados como sRGB. O código verifica o nome do perfil ICC e a gama declarada quando disponíveis. Cor, alfa reto, continuidade e leitura dos contatos ainda precisam de avaliação visual.

### Saída para o futuro leitor C++14

A saída fica em `build/arte106/<regiao ou sala>/<completa ou parcial>/`. O índice JSON UTF-8 versão 1 referencia um binário nomeado pelo SHA-256 do conteúdo. Cada lote usa uma pasta temporária e só substitui o índice após concluir as verificações. Um pacote parcial não substitui o completo. Os originais ficam intactos.

- Cada recurso informa tamanho original, tamanho de saída, escala, camada, cadência, pivô e salas. Converter o pivô por eixo com `pivo × tamanho_saida / tamanho_original`. O importador reduz a tela para o zoom atual e pré-multiplica o alfa uma única vez.
- Cada bloco contém `[x, y, largura, altura, offset, bytes]`. Ler o intervalo e descompactar com zlib. Em memória, usar BGRA8 pré-multiplicado, compatível com ARGB8888 little-endian, ou L8 para máscaras. A margem extrudada de 4 px por lado fica fora do retângulo útil. O tamanho bruto é `(largura + 8) × (altura + 8) × canais`. Blocos inteiramente transparentes são omitidos. Tratar lacunas como transparentes.
- Os blocos úteis têm até 256 × 256 px. A janela de 1.920 × 1.080 cruza no máximo 9 × 6 blocos por fundo. Dois fundos nessa condição custariam até 28,72 MiB de pixels decodificados com as margens. O teto de planejamento de 48 MiB de cenário comportaria 180 blocos completos BGRA8 incluindo os dois fundos, antes de metadados e temporários. Evitar manter toda a sequência de animação residente.
- O formato é comum aos dois alvos. O jogo ainda não lê estes pacotes. O orçamento de 16,67 ms por quadro precisa ser medido após a integração gráfica no PC e no PS4.

### Manutenção e verificação

O [catálogo](catalogo.csv) é a fonte de autoria. A verificação usa o SHA-256 do mapa aprovado na revisão 47a7bb7, normalizando CRLF. Uma edição posterior do LDtk requer revisar os vínculos e atualizar a referência no importador. O LDtk continua editável e o jogo independe dessa verificação.

```sh
python3 tools/arte.py exportar
python3 -B tools/arte_planilha.py
python3 -B tools/arte_test.py
```

Os 14 testes usam amostras preexistentes e dados temporários. Cobrem mapa, canais, tamanho, máscara, alfa, integridade, sequência incompleta, filtro de sala, capitalização, blocos, repetibilidade e conservação do último índice válido. A planilha e o CSV foram cruzados nas 557 linhas. Nenhum recurso definitivo foi gerado.
