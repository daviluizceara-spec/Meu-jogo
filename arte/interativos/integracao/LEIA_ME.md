# Etapa 8 — Integração C++/SDL2

Este pacote acrescenta arte ao sistema de interação/destruição, sem substituir o sistema existente. A engine, mapas, cinematográficas, NPCs, física e progressão permanecem no repositório.

## 1. Arquivos e coordenadas
- manifesto.json: estados, dimensões, ponto de origem, limites visíveis e SHA-256. Os 3 estados de cada entidade compartilham a mesma área de imagem e o mesmo pivot.
- sprites/: PNG RGBA straight alpha; faça premultiplicação uma única vez no conversor já usado no projeto. Nunca trate a prancha inteira como uma textura de cenário.
- fragmentos/: 21 elementos individuais, e não pranchas com vários pedaços. Pivot do fragmento sugerido: centro da caixa visível.
- efeitos_reaproveitados/: nove cópias idênticas de assets anteriores para integração offline; se já houver arquivo com o mesmo hash, referencie o existente.
- interacoes.json: perfis de timing, reação, persistência e orçamento de VFX. São valores iniciais, calibráveis após testes.
- A escala de referência é a altura visível do sprite intacto / altura do protagonista. Calcule uma escala por entidade e mantenha a mesma nos estados quebrados, nunca redimensionar cada estado separadamente. Desenhe com origem = worldAnchor - pivot * scale. A caixa de colisão é independente do PNG.
- Paredes: encaixar o plug de parede numa abertura coerente da arte e colisão já existentes. Não abrir um buraco no cenário sem área acessível atrás. Manter alinhamento e proporção. Não remodelar as salas agora.

## 2. Máquina de estados
Vasos, caixas e rochas: Intacto -> Danificado -> Quebrado. Paredes: mesmos estados, porém bloqueiam a passagem até o evento BreakCommit. Plantas: Intacto <-> Dobrado; Cortado tem prioridade, não voltar a intacto antes do reset de sala/regrowth configurado.

Cada swing gera ID de ataque por alvo; processar uma vez por janela ativa, inclusive ataques verticais, diagonais e aéreos, sem recompensar o jogador por múltiplos frames de sobreposição. Não conceder Lume de objetos cenográficos, salvo decisão de design posterior e explícita.

### Sequência de quebra
1. O golpe válido aciona recoil curto, visual de dano e efeito do material.
2. Quando HP chega a zero, iniciar janela curta de ruptura; após o tempo, commit atômico: remanescente quebrado + remoção da colisão da parede + persistência + partículas/som + prêmio apenas se já definido pelo conteúdo.
3. Fragmentos saem na direção do golpe com variação semeada, queda, rotação e aterrissagem leve. Limitar rebotes e tempo de vida; fragmentos não bloqueiam o jogador. Renderizar restos ancorados, sem encolher a entidade.
4. Usar eventos reais de combate e colisão. Pausa congela timers. Não aumentar dano, hitstop ou força do ataque.
5. Se o objeto já estiver quebrado, não repetir quebra, prêmio ou áudio.

### Vegetação
- Sem colisão sólida; intersecção com proximidade do personagem dispara dobrar para o lado do movimento. Espelhar o frame dobrado em torno do pivot de base (não do centro).
- Os três desenhos são poses discretas, não animação completa frame a frame. Suavizar transições com deformação/rotação pequena ao redor da base, conforme a renderização suportar. Evitar crossfade longo que duplique folhas.
- Cortar somente no evento de hit válido: manter base e lançar folhas. Cortado ganha prioridade sobre reação ao movimento e vento.
- Luzes e sinos: oscilar ao redor do pivô superior de suspensão. Atualizar posição da fonte de luz apenas com a transformação válida; áudio com cooldown.
- Água: disparar respingo e ondulação somente no contato real com superfície. Efeitos antigos são imagens/partículas, não simulação hídrica nova.

## 3. Integração com LDtk
Criar ou reaproveitar entidades configuráveis com campos: spriteId, material, durability, worldScale, persistent, rewardId (opcional), collisionRect, requiresAbility (opcional, sem criar nova habilidade nesta etapa). IID estável ou ID equivalente para saves. Não modificar a topologia ou adicionar passagens obrigatórias.
Posicionar intencionalmente em pequenos grupos coerentes; não espalhar caixas, vasos e paredes quebráveis em toda sala. Não gerar vegetação em plataformas sem superfície. Paredes secretas devem parecer parte da arquitetura, sem ícone ou contorno chamativo.

## 4. Performance e efeitos
Reutilizar VFX da Etapa 7; Effekseer somente se a integração já é viável, senão backend nativo. Nenhum arquivo .efkproj criado neste pacote. Os nomes de eventos são contratos sugeridos, não efeitos Effekseer prontos. Use materiais e partículas adequados à paleta. Fragmentos de xisto não devem ficar evidentes numa parede de calcário; para raiz evitar pedaços da caixa com metal. Os pools referenciados são aproximações e podem precisar de arte adicional. Fragmentos de pétalas adicionais podem usar FX_petalas.
Culling de partículas/decoração fora da câmera; persistência e colisões continuam corretas fora de tela. Pools e limites configuráveis. Pré-carregar atlas em memória, sem ler PNG no impacto. Sem dependência nova obrigatória ou shader incompatível com backend atual.

## 5. Testes e aprovação
- Compare a caixa visual e o pivot em todos os estados, especialmente após o golpe; nenhum salto ou mudança de escala.
- Teste visuais em Nascente e nos outros ambientes em que as entidades realmente se encaixem.
- Teste dano único por golpe, contato sem dano, corte, parede com colisão até BreakCommit, reentrada, respawn, carga de save antigo e persistência; não deixar regressões de quests.
- Teste 720p e 1080p, teclado e DualShock 4; verificar contraste e visibilidade. Capturar vídeo curto e FPS/frametime antes/depois.
- Compilar Windows e PS4 conforme pipelines existentes. Não declarar 60 FPS nem compatibilidade em hardware não testado.
- Não avançar à Etapa 9 nem reconstruir os biomas: a expansão do mapa foi adiada para a fase final.

Limites: arte gerada original com estética ilustrada, limpa e recortada; não é desenhada manualmente por um artista humano. Três poses por objeto e fragmentos individuais permitem animação por estado e efeitos procedurais; ainda não há spritesheets temporais completas, código de integração executado, novos sons, projetos Effekseer ou build. A aprovação visual final depende da renderização dentro do jogo.
