# Nascente — pacote artístico V2

Recortes das duas pranchas conceituais originais. A arte RGB permanece na resolução original; o canal alfa foi estimado a partir do fundo escuro e recuperado manualmente nas regiões sombreadas selecionadas. Há 2 px de margem transparente em cada sprite.

## Conteúdo
- terreno/: plataformas, blocos, bordas, inclinações e uniões.
- estrutura/: arcos, ruínas e colunas.
- decoracao/: estátuas, vegetação, pedras, tecidos e iluminação.
- efeitos/: cachoeiras, respingos, pétalas, névoa e partículas estáticos.
- fundos/: dois recortes panorâmicos opacos; não são camadas de parallax separadas.
- referencias/: composições para orientar o posicionamento, não assets de colisão.
- revisao/: pranchas de inspeção visual.
- manifesto.json: IDs, caminhos, dimensões, retângulos de origem, âncoras sugeridas, categorias e SHA-256.

## Integração com LDtk
1. Preserve o projeto LDtk, as salas, as dimensões e o IntGrid de colisão existentes.
2. Copie o conteúdo em uma pasta nova de arte da Nascente (por exemplo, assets/nascente/v2/).
3. Use entidades ou marcadores de decoração no mapa com campos assetId, scale e layer. Posicione os sprites por essas entidades no carregador do jogo. Para o terreno visual, alinhe os recortes à geometria existente; os blocos não foram produzidos como tiles repetíveis de grade fixa.
4. Ajuste a escala por sprite e registre a escolha. Não deduza colisões a partir de alfa, nem force todos os PNGs em tiles de 32x32. Valide primeiro uma única sala.
5. O manifesto é um formato neutro para integração; não é um arquivo .ldtk, nem substitui as definições do projeto.

## Integração com SDL2
- Resolva IDs e caminhos relativos pelo manifesto.
- Utilize o carregador PNG já existente (stb_image, se for o caso), RGBA de 8 bits e SDL_BLENDMODE_BLEND. Cacheie as texturas e mantenha a ordem de camadas.
- A âncora é apenas uma sugestão, baseada na borda superior esquerda para terreno e base central para decoração; ajuste após observar o alinhamento.
- Para cachoeiras, névoa e luz, prefira movimento procedural discreto ou arte de animação própria posterior. Os arquivos entregues são estáticos. Não confundir variantes com frames.
- Preserve personagens, combate, controles, cutscene e colisões existentes. Teste o enquadramento e a leitura do chão antes de aplicar ao resto da região.

## Limitações
As fontes são pranchas ilustradas com fundo escuro quase opaco, não sprites mestre com alfa verdadeiro. A separação é aproximada; bordas muito escuras, folhas finas e brilhos podem apresentar resíduos ou perda de detalhes. Algumas peças sobrepostas, arcos grandes, raios de luz misturados a outros elementos e composições inseparáveis não foram exportados como sprites individuais. Os fundos opacos têm resolução de recorte limitada; não estique diretamente para uma tela Full HD sem revisão. Não foram criadas colisões, animações, autotiles ou arquivos de mapa. O pacote foi verificado como arquivo de recursos, não executado no motor nem no PS4.
