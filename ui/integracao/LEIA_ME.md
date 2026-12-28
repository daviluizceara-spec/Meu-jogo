# Travessia — direção visual e integração da interface
Referência verificada no repositório: README público na branch main informa 01.22 e os arquivos hud.h, main.cpp, survival.h, Ink, story.h, Journal, controls.h e Makefile. O jogo usa framebuffer SDL_Surface ARGB8888 1920×1080 e desenho por software. Confirmar versão atual ao integrar.

## Fonte
- Cormorant Garamond Bold para título e cabeçalhos; Lora Regular/Bold para menus, texto e rótulos. Licenças SIL OFL 1.1 incluídas com os TTFs originais.
- São seis binários TRF1 antialias, gerados offline a partir de TTF, com métricas por glifo, 205 pontos de código por tamanho. O leitor C++14 ui_font.h usa framebuffer opaco ARGB8888 em memória. Nenhum SDL_ttf ou FreeType necessário no runtime. Função draw recebe baseline, cor RGB, escala de opacidade e stride. Textos do português cobertos (acentos, pontuação); sem shaping complexo ou kerning contextual, limitado às línguas latinas suportadas. Para caracteres adicionais, expandir o gerador e o mapa de cobertura.
- Integrar no lugar das letras bitmap de gameplay, menus, caixas de diálogo, indicadores, FPS debug e legendas quando possível. FilmText/cinema atual pode usar um atlas offline existente: preservar timings e renderização, adaptar a fonte no mesmo pipeline. Não apagar diálogos/subtítulos. Carregar as fontes uma vez usando caminhos assets no PC e /app0/assets no PS4 e empacotar nos manifests de build. Não acessar rede no jogo.
- A fonte funciona na resolução lógica; SDL já letterbox/escala para a janela. Não re-rasterizar texto a cada frame. Cachear texto estático quando possível; reduzir redraw de menu parado. Quebra de linha usando measure, baseline, ascent/descent; tratar UTF-8 sem cortar byte no meio.

## HUD
- Substituir apenas a aparência de Hud::draw, e adaptar pipeline hud.bin/Piece conforme necessário. Usar PNGs pela conversão offline premultiplied existente; não introduzir SDL_Renderer nem engine nova.
- Não alterar Vitality::slots=8, initial=5, capacity=6, cost=2, healTicks, hp/shownHP, energy/shownEnergy, wound/bloom, canais, dano e cura. Vida continua em penas individuais; até oito, preencher de acordo com maximum. Lume continua em seis unidades agrupadas em três pares; duas unidades por cura. Estado vazio: preservar silhouette com tint de cinza-ameixa e contraste suficiente; nunca sumir completamente. Animação discreta, sem aumentar shake nem distração.
- Barra longa somente para chefes. Guardião: preservar hp, shown, loss e fases incl. atraso de feedback já existente (450 ms). Fundo escuro, faixa de perda dourada atrás da atual; turquesa fase 1, coral fase 2. Nome centralizado com endcaps pequenos. NÃO mostrar vida sobre inimigos comuns. Acessibilidade opcional: contagem numérica HUD se usuário preferir, desativada por padrão.
- Posição, cores e dimensões de referência em layout.json. Usuário vê as penas e a energia de forma imediata, sem ocupar uma grande área do cenário.
- FPS/debug separado de HUD, manter F3/laboratório atual. Texto da localização só quando necessário, sem plaquinha permanente sobre o cenário.

## Menus
- Tela inicial: nova pintura exclusiva, logotipo tipográfico real e lista de ações. Não gerar palavras dentro do fundo. Continue só se save válido; Novo jogo inicia cinematográfica no fluxo existente. Se houver save, confirmar explicitamente antes de resetar e preservar backup/alternância já implementados. Se ainda não existir reset seguro, não oferecer reset destrutivo; não apagar automaticamente.
- Pausa deve bloquear update da física / combates / inputs de diálogo, manter último framebuffer. Ao retomar, conservar timer fixo e neutralizar inputs pendurados. Não disparar salto/ataque ao confirmar.
- Opções: preservar legends/tela cheia/atalhos existentes. Sliders de volume são proposta de UX; mapear à mixagem real (master/music/SFX sem clipping) e salvar preferências separadas do save. Não criar controles sem efeito; ocultar opções não suportadas. Tela cheia só Windows quando aplicável; manter letterbox.
- Mapa: aproveitar o LDtk real e sinalizadores de progresso. Não inventar conexões, explorar ocultos por antecipação ou criar novas salas. Se não houver dados suficientes para um mapa revelado, fornecer somente informações verificadas até integração completa. Diário: ler estados de missões/registro, sem duplicar recompensa ou usar inventário fictício.
- Diálogo: manter Book, Command, condições, ações e persistência atuais. Renderizar retratos e texto UTF-8, paginar/cortar de forma segura e manter a seleção sem colocar ações no quadro de texto. Não alterar narrativa.
- Controles: adaptar prompts à plataforma e atual input map, inclusive teclado e DualShock 4. Foco visível; ao sair de modal exigir release. Opções inacessíveis com estado claro.
- Voltar ao título: confirmação se progresso pós-último descanso poderá ser perdido. Não forçar gravação num ponto que quebraria o sistema de progresso. Sair só se suportado.
- Créditos: incluir autoria do projeto e as licenças das duas famílias tipográficas. Não atribuir assets de terceiros sem autorização.
- Derrota: nova apresentação discreta e mesma ação de retry/recomeço; vitória do chefe não impede sair, respeita timers atuais. Não alterar intervalo de invulnerabilidade, ataques, vida, itens ou mapas.

## Performance e arte
Cache do fundo redimensionado uma vez; no menu e pausa redesenhar quando seleção ou transição muda. Não fazer decodificação, scaling do fundo ou alocar raster de texto inteiro por frame. Usar cache de texturas/peças e culling. A arte nova inclui 14 sprites RGBA e 1 fundo PNG opaco, dimensões e hashes em manifesto.json. Os ornamentos podem ser espelhados/3-slice; não esticar joias e pontas. As prévias são mockups, NÃO capturas do jogo. Renderizar arte nativa em 1920×1080, margem segura 5% em TV, validar 1280×720 e controle real.

## Testes de aceitação
1. Compile para Windows e OpenOrbis. Teste no PC, depois no PS4 real quando possível.
2. Vida: cinco iniciais, sexta da oferenda, máximo de oito quando suportado, zero, dano, cura, Lume zero e seis, custo dois. Sem alterar combate/colisões.
3. Barra boss: entrada, 16 a zero e transição de fase do Guardião; não mostrar HP de inimigos comuns.
4. Navegação com teclado e controle: título, pausa, ajustes, mapa/diário, controles, créditos, saída/retorno. Verificar resgate de foco e ausência de ações duplicadas; testar novos jogos e saves válidos e corrompidos sem destruir arquivo original.
5. Testar todos os quatro NPCs, acentos, wrap, páginas, legendas e conclusão de missão. Testar 720p/1080p e safe area.
6. Comparar frametime e uso de memória antes/depois no PC; não atestar 60 FPS de PS4 sem hardware. O código de fontes foi compilado e testado localmente; jogo completo não foi compilado aqui.
