# Travessia 01.38 · Interface das Ruínas

[Protótipo editável no Figma](https://www.figma.com/design/IPRyiJYqPTf1gpBHZPrJqo?node-id=1-24) · [Capturas anteriores](antes/) · [Capturas da versão nova](depois/)

## Auditoria e checklist

| Conjunto | Problema observado | Reconstrução e validação |
| --- | --- | --- |
| Título e salvamento | Menu solto sobre o fundo, retorno ao título no PS4 sem a imagem disponível | Composição com arte original, selo, wordmark, foco por forma e cor. Página de carga lê o registro ativo existente. A cópia do reinício e os arquivos originais foram preservados. |
| HUD e morte | Ícones alongados sem rótulo e sem indicação de disponibilidade | Relicário compacto com unidades de vida, reserva de Lume, progressão da cura e estado do dash. Tela de morte com instrução do dispositivo ativo. |
| Guardião | Barra plana sem fase indicada por texto | Moldura de bronze com trilho, vida perdida temporária, nome, subtítulo de interface e fase. O surgimento e a retirada acompanham a luta. Nenhuma barra para inimigos comuns. |
| Pausa e opções | Seleção pouco evidente e legenda no mesmo nível da ação | Hierarquia de título, contexto e seleção. Estado textual de opções, nível de partículas, animação de menu reduzida, volumes, legendas e guia de controles. O Windows mantém a opção de tela cheia. |
| Mapa | Lista e desenho com muito espaço desperdiçado, escala fixa | Atlas de região, enquadramento dos locais conhecidos, zoom e movimento. Mantém a direção das passagens, o último descanso e a posição atual em símbolos distintos. |
| Relíquias e diário | Recompensas permanentes espalhadas por mensagens e registros | Lista de relíquias com seus efeitos reais e entradas desconhecidas sem revelar seus nomes. O diário continua separado do catálogo de efeitos permanentes. |
| NPCs e avisos | Tooltip e notificações sem padrão comum | Retrato preservado, separação de fala e resposta, foco visível e teclas de ação legíveis. Descanso, salvamento e avisos de coleta compartilham o mesmo tratamento. |
| Carregamento | Texto de diagnóstico com aparência de título improvisado | Tela de progresso do PS4 integrada à tipografia e às linhas ornamentais, com os números de diagnóstico mantidos. |
| Pacotes | Conferir os dois destinos | Windows executado via Wine e PS4 compilado pelo OpenOrbis. Testes de FPS, controle e legibilidade no console físico seguem pendentes. |

## Decisões de design

O sistema usa bronze de relicário, marfim, fundo de ardósia, granada para vida e turquesa para Lume e foco. As linhas finas, os losangos e os cantos reaproveitam a iconografia do jogo. Cormorant Garamond e Lora mantêm os atlas e licenças existentes. A arte da tela inicial e os retratos são os recursos já incluídos no projeto. Não entraram fontes ou artes externas.

A skill UI/UX Pro Max orientou foco com mais de um sinal visual, retorno previsível, contraste e animação proporcional à ação. No Figma, sete quadros editáveis usam variáveis de cor e a família de componentes de foco. As rotas do protótipo ligam título, carga, HUD, pausa, mapa e relíquias. Os enquadramentos de HUD e Guardião no Figma usam a arte do título como contexto. As capturas abaixo mostram os cenários reais da implementação nativa.

## Testes e memória

- [Controle SDL virtual, salvamento e medições instrucionais](controle.txt). Inclui carga do registro, partida nova com cópia, falha de gravação, retorno ao título, mapa, diário, relíquias e volume.
- [Regressão das Ruínas e da progressão](regressao.txt).
- [Windows 720p](windows-menu-720.jpg), [partida](windows-nascente-720.jpg), [mapa](windows-mapa-720.jpg) e [retorno ao menu](windows-retorno-720.jpg) capturados pelo Wine. A galeria usa os renderizadores SDL com cenários controlados em 1920×1080, exportados com metade da resolução para revisão.
- [Arquivos incorporados no EXE](windows.txt) e [validação estrutural do PKG](ps4.txt).
- O fundo do título ocupa 2.073.600 bytes, contra 8.294.400 na versão anterior. A captura de pausa usa o mesmo formato reduzido. Os números de desenho do teste Linux excluem a apresentação ao monitor e o desempenho do PS4.

## Escopo restante

O jogo possui um registro ativo e uma cópia de segurança de reinício. A tela de carga oferece o registro ativo. Não foram acrescentados comerciantes, moeda, equipamentos trocáveis, raridades, marcadores manuais, múltiplas campanhas ou remapeamento. O guia mostra os controles implementados. A animação de menu reduzida afeta a seleção dos menus e o título do PS4 continua com renderização por evento para manter o custo baixo. A abertura automática permanece desativada na edição OpenOrbis desde os testes de estabilidade.

O teste em [tela 16:10](windows-carregar-16x10.jpg) carregou o registro ativo e preservou o enquadramento [com barras de proporção](windows-nascente-16x10.jpg). O HUD levou 0,027 ms por quadro em média e a composição do título 0,677 ms no teste fora de tela em Linux. São custos isolados do desenho da interface.
