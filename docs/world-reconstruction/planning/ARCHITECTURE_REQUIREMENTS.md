# Requisitos para 13.6.2A · arquitetura futura

O objetivo é acomodar mais salas mantendo A–J equivalentes. Esta etapa entrega contratos e testes de aceitação para implementação futura. Consultas Graphify localizaram `World`/`Level`, `Journey`, `Journal`, `Gallery`, LDtk e caminhos de composição e progressão. Conferi seus limites diretamente no [importador](../../../ldtk.h), [mundo](../../../region.h), [save](../../../journal.h), [viagem](../../../journey.h), [mapa e seleção de saves](../../../menus.h), [ciclo de desenho/carga](../../../main.cpp) e [galeria](../../../gallery.h). Ponytail Lite foi usado para limitar o plano aos acoplamentos confirmados.

## W01 · identidade, dados e compatibilidade

| Estado atual | Contrato proposto para 13.6.2A |
|---|---|
| `World::levels[Count]`, enum de 10 salas, importador LDtk 1.5.3 exige exatamente A–J. | Conjunto de níveis carregados de um manifesto de regiões, com registro denso em execução e lookup de IDs estáveis. Manter LDtk/IntGrid e entidades, validação de `Collision` e `Pontos`, compactação atual e caixas de movimento. Substituir contagem fixa de salas por limite explícito de entradas e bytes validados. `maxBlocks` e `maxPoints` são limites por sala distintos; manter diagnóstico claro se um teste exceder algum. |
| IDs numéricos e destinos lidos pela primeira letra. Pontos de chegada e fronteiras já existem. | ID estável de sala `regiao.nome`, gravado como metadado e independente da ordem, arquivo, nome da tela e posição de câmera. Travessias têm ID estável, destino explícito, ID de chegada, direção, requisito e ponto de retorno. LDtk permanece fonte de coordenadas. Adaptador traduz A–J e 01–15 sem exigir editar o mapa primeiro. |
| Visitas em 10 bits, flags regionais em 13, bits narrativos por cima, técnicas e amuletos no campo de formato. `Journey` mantém outros estados compactos por índice. | Separar registro persistente de visitas, progresso, técnicas/equipamento e flags estáveis. Distinção entre estado de sessão (inimigos abatidos antes de repousar) e estado persistente (como Coro/Vitória, coleta e travas). IDs numéricos em runtime são derivados no carregamento, nunca escritos como identidade. O mapa descobre e desenha salas pelos IDs e posição do descritor, mantendo segredos ocultos e contando visitas de saves por essa mesma fonte. O par de bits por sala em `Journey::defeated` precisa ser substituído por estado local indexado pelo registro de salas, antes que uma sala possa deslocar a máscara além dos 32 bits. |
| Renderização, luz, cor, VFX, áudio, arena e narrativa têm seletores por sala ou tabela fixa. | Definição por sala aponta região proprietária e perfil de subárea, conjunto de recursos, ambiente e vínculos existentes de NPC/objetivo. Manter seletor de comportamentos especiais que já funcionam (Nascente/arena) e visões de configuração do mapa/UI. Substituir aos poucos os arrays de tamanho fixo por dados indexados; nenhum ECS, novo motor, formato de física ou árvore de processamento é exigido. |

Mapa de migração de IDs. Congelar a correspondência com o significado histórico, sem derivá-la da ordenação de JSON:

| Legado | ID estável proposto | Legado | ID estável proposto |
|---|---|---|---|
| A · 0 | `ruinas.nascente` | F · 5 | `ruinas.canal` |
| B · 1 | `ruinas.atrio` | G · 6 | `ruinas.jardim` |
| C · 2 | `ruinas.ponte` | H · 7 | `ruinas.coro` |
| D · 3 | `ruinas.abismo` | I · 8 | `ruinas.vigilia` |
| E · 4 | `ruinas.arquivo` | J · 9 | `ruinas.santuario` |

Para checkpoints, adotar identificadores como `ruinas.nascente.banco`; a chave aponta para âncora na sala, com fallback permitido para um descanso conhecido se a âncora não existir. A arena, reservatório e setores de câmera não recebem IDs de sala novos. Prever IDs reservados para ambientes novos apenas quando forem authorados.

### Migração e falha de I/O

- **Leitura.** Preservar leitor legado, inclusive a normalização da versão antiga dos atalhos e concessão histórica de técnicas. Ler a melhor revisão íntegra dos dois registros de 20 bytes aceitos hoje. Traduzir checkpoint, visitas, flags, técnicas/equipamentos e bits das quatro missões. Qualquer flag novo fica ausente por padrão. Registrar diagnósticos de migração sem resetar campanha. O esquema novo tem versão, comprimento máximo, revisão, integridade e coleções limitadas de IDs, com serialização explícita independente do layout C++.
- **Gravação.** Manter dois slots completos em nomes novos no mesmo contêiner, preservando os originais. Gravar slot alternado, fechar e validar antes de atualizar estado persistente em memória. Em escrita interrompida, usar o último slot válido; se nenhum slot novo foi validado na primeira migração, usar legado intacto. Arquivo de versão futura ou referências desconhecidas exigem recuperação explícita, sem sobrescrever silenciosamente. Com checkpoint removido de dados futuros, resolver alias ou base segura da região, conservar flags e apresentar o problema de conteúdo.
- **Compatibilidade.** Para equivalência A–J, testar saves legados aceitos, A/B/I, Vitória e início novo, todos os amuletos/segredos isolados e combinados, narrativa perto do limite, revisões alternadas, escrita curta, truncamento, checksum falso, armazenamento indisponível e relançamento. Reordenar salas no teste e manter o mesmo estado migrado. Validar em arquivos temporários no PC e em contêiner de teste no console. Leitura por builds antigos dos slots novos não é requisito; os registros originais continuam disponíveis.

## W02 e W06 · streaming e orçamento

**Residência em três grupos.** Recursos comuns (herói, interface e itens compartilhados) permanecem fixos. A sala atual fica pinada com seu conjunto regional e o mínimo necessário de salas vizinhas para seleção. Um slot de destino recebe carregamento por orçamento antes da troca. Preparo de áudio, iluminação e metadados deve ser mensurável separadamente. Liberar recursos regionais sem uso após a transição e compartilhar referências físicas, de modo que mudar de direção não duplique o mesmo banco. Um atlas regional pode ser particionado onde as medições justificarem. Começar com atual + destino e reaproveitar a pré-carga existente. Nada exige carregar cada setor de câmera como cena separada.

**Entrega atômica em runtime.** Validar colisão, âncora de chegada, recursos mínimos e decodificação bem-sucedida antes de publicar estado `Ready`. Checar ponteiros, não só posição do slot. Aplicar contrato a portas comuns, balsa, guincho, jogo salvo, reinício e arena. Manter a origem disponível até o commit da troca. Manter jogador seguro e sem salvar mudança incompleta se faltar arquivo, se a thread falhar, se o pedido for cancelado ou se faltar memória. Repetir ou ficar na origem com feedback explícito conforme o caminho existente. Prever um limite de espera documentado e cancelável para não congelar em tela preta. Preservar o fade nominal de 400 ms e medir tempos extras em carga fria; a duração por si só não celebra sucesso de streaming.

**Linha de base.** Em Linux, a auditoria mediu até 24.579.200 B de panoramas simultâneos e aproximadamente 169 MiB de RSS do processo auxiliar. P95 de desenho no perfil reduzido de G/H foi 20,27/18,02 ms. Estes são dados de referência, sem extrapolação para o hardware do PS4 ou para a nova expansão. Meta de quadro total de 16,67 ms a 60 FPS, com orçamento subdividido depois de medir desenho, simulação, áudio, I/O e apresentação. Limites de memória devem partir do pico e da folga reproduzíveis em hardware. Preservar resolução e aparência por perfil durante comparações.

| Verificação após aprovação | Evidência esperada |
|---|---|
| Paridade A–J e expansão mínima | A–J com geometria, chegada, estado e imagem de referência; fixture maior que 10 salas com links inter-regionais, sem modificar o mapa de campanha. |
| Carga fria/quente e falhas | Tempos P50/P95, tempo máximo de prontidão, quadros acima do orçamento, bytes ativos/destino e pico. Testar voltar logo após a troca, entrar e sair em sequência, arquivo ausente e seleção de entrada inválida. |
| Windows x64 e PS4 físico | Mesma versão, cena e perfil registrado. Recortes A→F→D→H, G, Ponte, menu, abertura e arena J. Capturar CPU, cena e apresentação, diferenciar VideoOut direto/fallback e escala Windows. A falta de coleta real de PS4 impede concluir W02; aprovar em separado quando houver dados. |

## Matriz de cobertura da auditoria

| Achado | Resposta do plano | Fase de prova |
|---|---|---|
| W01 | IDs estáveis, catálogo, migração e adaptação dos consumidores | 13.6.2A |
| W02 | Orçamento medido por etapa e alvo de 60 FPS, com validação em hardware | 13.6.2A para linha de base, repetição antes de ampliar |
| W03 | Estruturas ancoradas e duas faixas de travessia em D, cortes claros em E/F/G | Protótipo LDtk após arquitetura |
| W04 | Rotas alta/baixa preservadas, alternativas locais e encontros/pausas com ritmo distinto | Protótipo, dois percursos completos e retornos |
| W05 | Três planos com contraste, silhueta e escala coerentes, começo por C/E/G | Protótipo visual depois da prova da colisão |
| W06 | Memória por região e sala, slot de destino validado, liberação e diagnósticos | 13.6.2A |
| W07 | Portas, segredos, mecanismos e voltas explicitados como estados e rotas | Testes de dados em 13.6.2A, prova de legibilidade no protótipo |
| W08 | Fonte, sino, estantes, fenda, rosácea, balsa, vitral e descanso preservados | Comparação de cenas e orientação no protótipo |

**Limite da fase.** Aprovar este planejamento antes de iniciar 13.6.2A. A primeira implementação futura pode ser fatiada em identidade/importação, save e streaming mantendo o jogo atual como caso de equivalência. Os desenhos de salas e arte final exigem outra aprovação e ficam separados da implementação de arquitetura.
