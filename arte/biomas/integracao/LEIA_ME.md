# Ruínas do Silêncio — kit estrutural de cinco sub-biomas
O objetivo é combater a sensação de dezenas de plataformas soltas e elementos sem ligação visual. Este é um kit de estruturas grandes, complementar ao pacote artístico anterior, não uma coleção para espalhar aleatoriamente. As cinco famílias distinguem áreas dentro da primeira região; não são cinco regiões novas com mapas próprios.

## Integração com a versão atual
Leia o manifesto e composicao_salas.json. Preserve mapas interligados, saídas, NPCs, missões, checkpoints, combate, transporte e segredos. A reformulação da geometria interna já solicitada deve ser medida, aprovada e validada no jogo. Não apagar zonas opcionais. Não substituir o fundo original por pranchas de assets completas, nem adicionar sprites só para preencher espaço.

### Regras de level design
1. Primeiro identificar chão, paredes que delimitam o espaço, altura do salto e caminho possível na planta LDtk. Usar o IntGrid e a física existente como fonte de colisão; nunca gerar colisão automaticamente pela transparência de uma imagem.
2. Priorizar terreno contínuo, paredes espessas, passarelas apoiadas e cavidades legíveis. A massa de cada estrutura deve conectar-se visualmente a parede, chão, teto ou pilar. Se houver plataforma suspensa intencional, justificar visualmente por corrente, suporte ou mecanismo existente. Aberturas de arcos devem continuar transparentes e desobstruídas.
3. Cada enquadramento deve ter 1–2 formas estruturais dominantes, profundidade e respiro. Não empilhar módulos retangulares em grade. Usar plataforma pequena somente quando necessária para salto, caminho alternativo ou mecanismo. Não aplicar um limite arbitrário que quebre a jogabilidade.
4. Escolher os módulos segundo a geometria desejada; recortar/ocultar a parte que cruza o limite da sala e emendar sobre paredes já existentes. Os módulos são ilustrados, não tiles seamless. Não esticar de forma desproporcional. Não usar o topo orgânico como rampa colidível sem suporte de física.
5. Manter uma faixa clara de leitura próxima a cada superfície jogável. Elementos altos, arcos e raízes que não colidem são fundo/intermediário, nunca obstáculo fictício no primeiro plano. Se uma massa é visivelmente sólida, deve corresponder ao IntGrid ou ficar inequivocamente atrás da área jogável.
6. Preservar os fundos e objetos exclusivos já desenvolvidos. Usar cada nova estrutura com intenção; decorar junções com um número pequeno de plantas ou rochas existentes. Não colocar um arbusto em cada ponta.
7. Escala e colisões: ajustar à altura do protagonista e sua capacidade de salto medida. Depois testar retorno, atalhos, dimensões de áreas de combate, acesso aos NPCs e ao chefe. Não inventar teletransporte para contornar defeitos.
8. A ornamentação de arquivos, coro e santuário tem cor e gravura diferentes, mas deve permanecer coerente em volume, contorno e direção de luz. Não saturar o todo.

## Ordem de renderização
Fundo distante (parallax), silhuetas intermediárias e arcos sem colisão (parallax moderado), massa estrutural sólida vinculada à física (parallax 1.0), protagonista/inimigos, uma ou outra silhueta de primeiro plano sem ocultar o movimento, HUD. Cada grupo deve ser recortado na câmera.
## Performance
O print mostrou 12 FPS, mas a causa não foi medida. Instrumentar frametime de update/render, tempo de carga e número de draw calls. Comparar com NPC/animações, efeitos e parallax desativados individualmente. Não carregar 730 PNGs como 730 texturas simultâneas. Converter sequências AUTORIZADAS para atlas por clipe com a resolução útil à câmera, cachear texturas por sala, recortar fora da câmera; usar timestep independente da animação visual. Manter o pipeline SDL2 + stb_image e compatibilidade OpenOrbis. Meta 60 FPS exige medida no hardware; transmissão pode interferir.
## Aprovação
Entregar uma captura de cada sala, testes de todas as rotas/retorno, desempenho medido em PC e build Windows. Registrar PS4 como pendente até teste real. Não adicionar nova região nesta etapa; não chamar o kit de mapa pronto.
