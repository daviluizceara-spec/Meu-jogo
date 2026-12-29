# Produção de arte dos encontros

Os três personagens desta versão usam os recortes existentes. Véspera articula cabeça, asas e gancho. Nácar articula campânula, nadadeiras, filamentos e agulha. O Guardião usa recortes de armadura, pernas, braços, tecido, arma, halo e espiral. Os arquivos compilados somam **5,15 MiB** em RGBA para os 24 recortes, além do fundo de laboratório do Guardião no PC. Os arquivos contêm poses articuladas e efeitos, com espaço para os desenhos adicionais abaixo.

| Personagem | Recortes atuais em pixels, na ordem do asset | Lacunas identificadas |
| --- | --- | --- |
| Véspera | `vespera.bin` 306×297, 275×182, 229×254, 215×194, 309×141, 293×161 | Asa de perfil e asa fechada, silhuetas diferentes para os dois mergulhos, recolhimento do gancho no retorno, dobras na queda |
| Nácar | `nacar.bin` 247×236, 134×75, 194×169, 169×266, 199×74, 46×266 | Campânula comprimida em desenho próprio, torção na troca de lado, extensão da agulha em perfil, fragmentos maiores com a pigmentação da cápsula |
| Guardião | `guardian.bin` 281×291, 300×302, 304×290, 248×267, 287×157, 288×234, 222×209, 313×167, 299×296, 289×292, 312×312, 127×304 | Braço e ombreira em perspectiva durante a ceifa, pé plantado na arrancada, poses de salto carregando o peso da armadura, peito aberto na mudança de fase e colapso desenhado |

## Originais para Krita

Entregar `.kra` por sequência e PNG RGBA sRGB sem fundo, com alpha reto e sem borda branca. Desenhar em perfil de ataque para a direita. Usar o tamanho de célula indicado para desenhar e exportar quadros recortados com o deslocamento original. Entregar metadados em JSON com `x`, `y`, `w`, `h`, `pivot`, `ticks` e âncoras da arma. A importação futura pode usar páginas de 2048×2048 com extrusão de dois pixels e os mesmos desvios de pivô. Publicar os originais com o repositório, se a autoria permitir.

| Folha | Célula e pivô no original | Quadros por sequência | Marcadores na simulação a 120 Hz |
| --- | --- | --- | --- |
| `vespera_voo` | 768×512, centro do tórax (350, 232) | 12 repouso, 10 patrulha, 8 detecção, 10 recuo | Respiração de 96 ticks em loop. Patrulha de 60 ticks em loop. Detecção dura 44 ticks |
| `vespera_gancho` | 768×512, centro do tórax (350, 232) | 10 preparo e 12 execução por variante baixa, alta e de resposta, 10 recuperação, 6 reação por direção, 14 derrota | Primeiro contato no tick 8 no rasante baixo ou 15 no alto e na resposta. Último contato no 32. Execução de 38 ticks. Recuperação usa a duração do estado |
| `nacar_nado` | 512×512, centro da campânula (256, 174) | 12 repouso, 10 nado, 8 detecção, 10 recuo e 12 reposicionamento | Loop de 96 ticks para o repouso e 72 para nado. Detecção de 32 ticks. Recuo de 47 ticks, órbita de 90 |
| `nacar_agulha` | 512×512, centro da campânula (256, 174) | 10 preparo, 10 jato, 6 reação por direção, 14 estilhaçamento | Preparo de 46 ticks. Inícios dos quadros de jato em 0, 2, 4, 6, 8, 10, 12, 15, 17 e 20. Contato entre 4 e 19. Estilhaçamento de 118 ticks |
| `guardiao_armadura` | 1024×1024, solo sob o quadril (500, 848) | 12 marcha, 16 entrada, 16 fratura, 18 derrota | 372 ticks na entrada, 228 na fratura e 348 na derrota. Manter os pés no plano durante paradas e preparação |
| `guardiao_golpes` | 1024×1024, solo sob o quadril (500, 848) | Arrancada 10/12/10, ceifa 10/12/10, salto 10/16/12, espirais 12/14/12. Os números são preparação, execução e recuperação | Início de dano em 12, 18, 70 e 5. As espirais afastadas na fase dois acrescentam 5 ou 10 ticks. Marcar separadamente o contato do salto no chão e a origem das duas ondas |

Para o gancho da Véspera, marcar a junção do antebraço e os três pontos da curva que hoje vêm de `edge(0…2)`. Na Nácar, marcar base e ponta da agulha a cada extensão. Para o Guardião, marcar mão, ponta da arma, centro dos pés, ponto do impacto do salto e origem das espirais. O evento de contato deve continuar alinhado à pose visível mesmo com mudanças no tempo de composição de uma folha.

## Pigmento, retratos e som

- **Véspera.** Referência em `tools/vespera.svg` e na gravação do duelo. Manter marfim, violeta escuro, ferrugem e a borda do gancho. Produzir `vespera_escamas.png` em 512×256, oito células de 128×128, com escamas largas e pequenas que não repitam o contorno da arma. Som futuro de tecido tensionado e membrana seca, com variações de aproximação, rasante e quebra.
- **Nácar.** Referência em `tools/nacar.svg` e na gravação do Canal. Preservar o azul profundo e uma borda leitosa. Produzir `nacar_frag_pigmento.png` em 512×256, oito células de 128×128 com cacos de tamanhos e torções diferentes. Som futuro de sucção curta, jato e três variações de quebra úmida.
- **Guardião.** Referência em `tools/guardian.svg` e na luta do Santuário. Desenvolver uma progressão do metal frio para âmbar queimado. Produzir `guardiao_fratura.png` em 1024×512, oito células de 256×256 com lascas de liga envelhecida e tecido. Produzir `guardiao_rastro.png` em 1024×1024, quatro células de 512×512 com diferenças entre ceifa, arrancada, ondas e espirais. Som futuro de placas em baixo registro, raspagem de pedra, pressão de ar no salto e reverberação de sino rachado.
- As fichas futuras podem usar `retrato_vespera.png`, `retrato_nacar.png` e `retrato_guardiao.png`, todos em 512×640 transparentes e com olhos próximos de (256, 234). Os encontros atuais usam a silhueta e o nome do Guardião como apresentação. Nenhum retrato é necessário em combate.
- Para efeitos de som externos, entregar WAV PCM mono a 48 kHz, 24 bits de edição, acompanhados de `.txt` com marca de sincronismo por evento. Manter a primeira transiente do contato dentro da janela ativa.
