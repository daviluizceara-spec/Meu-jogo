# Ruínas do Silêncio — NPCs | Etapa 11
## Instalação
Descompactar o ZIP conservando a pasta Ruinas_NPCs. Começar lendo manifesto.json e narrativa/dialogos_pt_BR.json. O pacote contém apenas arte e dados novos, além de helper de animação independente de plataforma. Não substituir a engine, mapas ou arquivos de save.

## Posicionamento
- Peregrino Velado: A / Nascente (Spring), em área segura após a cinematográfica, sem obstruir a travessia.
- Arquivista: E / Arquivo (Archive), junto ao acervo existente.
- Jardineira: G / Jardim (Garden), fora da faixa de combate em superfície alcançável.
- Barqueiro: I / Vigília (Vigil), junto à margem/atracadouro existente, sem duplicar o mecanismo de transporte.
Confirmar enum e marcador real na versão atual. Se não existir entidade apropriada, usar âncora de spawn não física na posição verificada in-game. Não alterar a geometria, conexões, IntGrid, plataformas, portas, comportamento de inimigos, câmera ou save existente. NPCs não bloqueiam a movimentação e não recebem dano. Definir proximidade de interação proporcional à altura do protagonista (aprox. 0,9 a 1,4 vezes a altura, ajustar na tela).

## Arte e reprodução
- Cada atlas RGBA é 3 colunas por 2 linhas. Ler dimensões, retângulos e pivôs do manifesto, não adivinhar coordenadas. A mesma origem dos pés permanece fixa em todos os frames. Não calcular colisão a partir da transparência. Escala relativa à altura visual do protagonista está no JSON.
- Não inverter horizontalmente retratos; inverter sprite de corpo somente se parecer natural e o bastão/objeto não interferir com decor. Manter consistência de iluminação e contorno; usar o filtro existente (linear para arte HD se compatível, sem recriar pixel art).
- Helper npc_animacao.h usa tempo monotônico desde entrada no estado e retorna índice do frame. Idle: 4 s, fala: 1,5 s, interação: 1,05 s e volta ao repouso. São poses ilustradas e movimento procedural discreto, não um rig esquelético nem animação longa quadro a quadro.
- Simples SDL_RenderCopyEx: obtenha retângulo fonte pelo índice, multiplique destino pelo tamanho relativo, mantenha pivô inferior no mundo. Escala vertical opcional de respiração no idle; deslocar topo para preservar pés. Diálogo aberto => Talk, ao fechar => Idle; início pode passar por Interact.
- Decodificar RGBA com o caminho stb_image existente e usar blend padrão. Carregar atlas + retratos da sala atual; liberar com o cache já usado pelo projeto. Não criar textura por frame. Não introduzir dependências pesadas, shaders ou biblioteca de animação nova nesta etapa. Windows e PS4 devem usar os mesmos dados. Atenção à diferença de maiúsculas/minúsculas dos caminhos.

## Narrativa e progressão
O JSON é a fonte de verdade. O arquivo .twee é uma vista editorial dos nós para Twine/Twee; não é o runtime e não foi compilado. Rodar o teste de dados em Python se disponível; produção não exige Python nem Twine.
1. Mapear a flag global guardian_defeated para o estado real do chefe, e archive_seen para a interação com registro do Arquivo. Não inventar novo chefe ou duplicar flags existentes.
2. A entrada do diálogo é a primeira regra de entries cujo all está integralmente presente e none está ausente (listas vazias são verdadeiras). Renderizar nodes[node].lines em ordem; portrait indica retrato neutral/attentive/solemn; choices somente após a última página.
3. Controle: interação explícita com teclado/controle conforme bindings existentes, avançar página, voltar/encerrar, navegar escolhas. A interação não deve disparar ataque, salto ou travessia no mesmo input. Em perigo imediato não iniciar diálogo; se sair da sala ou perder foco, encerrar sem executar ação pendente. Não exigir leitura para progredir no caminho principal.
4. Executar on_finish só quando confirmar o encerramento normal do nó (última página + escolha). set_flag é idempotente. complete_quest_once verifica require_all e ausência de set_flag de conclusão, concede reward_id e grava flag **na mesma transação persistente**; falha em salvar deve ser recuperável sem duplicação. Não conceder por abrir a caixa de diálogo.
5. Objetivos são flags monotônicas, inclusive se inspecionados antes de aceitar missão. Use ações/interações existentes se apropriado, novos pickups narrativos não físicos apenas em caminhos acessíveis já presentes e com marcadores no sistema existente. Não mover itens antigos. Não consumir itens de outras missões. Adicionar flags de forma retrocompatível; saves antigos começam sem flags novas, preservando estado/base anterior.
6. Peregrino: inspecionar registro em E. Arquivista: três marcas narrativas B/C/H. Jardineira: sementes A/F/G. Barqueiro: duas marcas C/F. As marcações são sugestões de colocação textual, não coordenadas medidas. Não bloquear conclusão se a área tiver rota já aberta; verificar acesso em jogo e usar pontos seguros.
7. Recompensas são opcionais. Fragmento, amuleto, frasco e mapa devem usar inventário/diário existente; se não houver suporte, registrar recompensa narrativa sem modificar dano, cura, atributos ou progressão. O mapa das correntes é uma pista de rota opcional real, não uma instrução para criar/destravar novo mapa. Não gerar novos atalhos. Confirmar com o usuário qualquer efeito de item que altere balanço.
8. Caixa de diálogo: seguir HUD existente, fundo escuro translúcido, moldura discreta, nome, retrato, texto UTF-8, paginação e duas ou três opções. Não usar texto incrustado nas imagens. Usar sistema de fontes existente. Checar acentos e quebras em 720p/1080p; foco/controle por gamepad. Sem dublagem por ora.
9. Não traduzir o conteúdo automaticamente, não renomear personagem ou reescrever a cinematográfica. Os novos nomes de missões e recompensas são decisões narrativas propostas neste pacote, sujeitas à aprovação.

## Critérios de aceitação no jogo
- Cada NPC aparece na sala indicada, com sprites legíveis e sem tremor perceptível, interação disponível e não atrapalha combate/rota.
- Todos os retratos e falas correspondem ao NPC e não cortam texto/menu.
- Testar aceitar, adiar, recolher antes de aceitar, completar, repetir interação, fechar antes do fim, sair/entrar da sala, salvar e carregar antes/depois da recompensa, chefe antes/depois das missões. Nunca duplicar recompensa.
- Testar o transporte existente, progressão principal, segredos e retorno por todas as rotas que já existiam; nenhuma modificação de geometria.
- Compilar Windows e OpenOrbis conforme pipeline atual. Testar em Windows; PS4 no console quando possível. Medir tempos de carregamento, memória de texturas e FPS. Meta 60 FPS, não comprovada por este pacote.
- Capturar quatro encontros e concluir as quatro missões; entregar uma build Windows. Não avançar para novas regiões até avaliação do usuário.

## Ícones de missão
Os 8 ícones transparentes ficam em arte/itens. O manifesto mapeia evento → ícone. Reutilizar os mesmos ícones para diferentes marcas/fragmentos com IDs de objetivo distintos. O ícone não é o trigger. Use escala apropriada ao HUD/diário existente; não tornar recompensas obrigatórias. Para definir a altura do atlas em mundo, use a altura visual de referência do manifesto: escala = altura atual do protagonista × altura relativa / altura visual de referência em pixels.
