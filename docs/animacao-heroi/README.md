# Etapa 9 · Animação do protagonista

A simulação mantém seus passos fixos de 120 Hz. O observador em [hero_animation.h](../../hero_animation.h) recebe o resultado de cada passo e seleciona uma pose por prioridade. Dano, ataque, cura e habilidades podem interromper a locomoção no mesmo passo. A mistura começa na pose que estava visível. Hitstop congela tanto o relógio do jogo quanto a pose, e a entrada em outra sala invalida a pose anterior. A física, a ponta da espada usada nas colisões e a janela de dano continuam sob controle de `Motion` e `Combat`.

As chaves têm duração variável. Caminhada e corrida usam a fase do passo por distância. Salto separa impulso, subida, ápice, queda e preparação para contato. A recuperação do pouso varia com a força e cede imediatamente a um salto aceito pela física. O apoio já plantado é preservado na resolução visual dos joelhos, e três camadas de manto têm respostas distintas. A máscara mantém seu recorte rígido. Cura se alinha ao progresso efetivo do canal, inclusive na variante rápida. Sentar e acionar um objeto aceito usam o gesto de interação. Os ataques usam as poses anteriores durante toda a ação, inclusive na recuperação.

## Auditoria da arte aprovada

A fonte visual em [tools/approved.png](../../tools/approved.png) tem 1254 × 1254 px. [tools/rig.cpp](../../tools/rig.cpp) mantém sete recortes de uma vista voltada para a direita no plano de coordenadas 320 × 320. O atlas em memória encaixa os mesmos recortes em 320 × 354 px. Os PNGs e os arquivos `30.bin`, `60.bin` e `150.bin` do protótipo de idle foram derivados da mesma arte por `tools/bake.cpp`. A implementação atual de movimentação usa `motion.bin`.

| Recorte | Origem no plano | Dimensões | Pivô de referência | Observação |
|---|---|---|---|---|
| Cabeça | 117, 2 | 112 × 133 | 185, 125 | A máscara, os chifres e a rachadura formam uma peça rígida. Falta uma vista de perfil dedicada para poses da parede. |
| Fita | 30, 93 | 111 × 43 | 139, 130 | Acompanha o gesto com atraso. Falta um desenho com a fita enrolada ou dobrada no fim de um movimento. |
| Braço com espada | 131, 163 | 127 × 135 | 157, 173 | Mão e espada usam uma única empunhadura. Faltam mão livre, apoio de palma e uma empunhadura de cura. |
| Pano traseiro | 32, 130 | 131 × 73 | 146, 155 | Usa um recorte aberto. Faltam desenhos para a inversão de dobras durante frenagem e mudança de sentido. |
| Aba do manto | 35, 138 | 147 × 111 | 166, 151 | Pode acompanhar o ombro. Faltam dobras comprimidas para o pouso e pano acumulado junto ao chão. |
| Corpo e broche | 52, 100 | 178 × 200 | 164, 234 | O broche, a gola e o corpo estão no mesmo recorte. Faltam vistas comprimidas de tronco e poses de perfil mais fechadas. |
| Perna | 173, 231 | 23 × 77 | 182, 269 e 182, 300 | O recorte é usado nas duas pernas, com coxa, canela e sola articuladas. Faltam as duas pernas desenhadas separadamente, planta do pé, ponta, calcanhar e contato com a parede. |

O rig é suficiente para revisar ritmo e leitura, com limites no cruzamento das pernas, nas mãos, no contato da bota com a parede e na silhueta da derrota. A etapa entrega poses articuladas sobre a arte aprovada. O acabamento quadro a quadro dessas ações continua pendente.

## Especificação dos quadros para Krita

Uma tela de **640 × 640 px por pose**. Projeto fonte em **KRA RGBA 8 bits, sRGB**, exportado em **PNG RGBA** transparente. Pivô de mundo aos **328, 628 px**, coordenadas a partir do canto superior esquerdo. A altura de repouso do topo do chifre à sola é **624 px** nessa tela. Todas as proporções partem da arte aprovada. A tela inteira contém espada, fita e chifres, inclusive nos extremos do movimento. A direção mestre é para a direita. O flip já acompanha a direção do personagem em jogo.

Separe a cabeça e seu desenho interno, a gola com broche, a mão e a espada, cada perna e as três camadas de pano. Deixe as guias de contato do pé, de apoio da mão e de articulações em camadas ocultas. Mantenha os chifres e a máscara alinhados ao pescoço, sem redistribuir os planos da rachadura. Exporte `<clip>_<00–NN>.png` com o pivô na tela inteira. Ao empacotar recortes, grave `trimX`, `trimY`, `width`, `height`, `pivotX`, `pivotY` e `durationTicks`. Planeje margem extrudida de 2 px na borda de cada recorte. Um tick equivale a 8⅓ ms.

| Clip | Quadros | Duração de cada quadro em ticks | Referência para o desenho |
|---|---:|---|---|
| `idle` | 10 | 30, 28, 30, 34, 28, 31, 29, 32, 29, 29 | Um ciclo de 2,5 s. Duas solas no apoio, peito discreto, fita fecha a ondulação por último. |
| `walk` | 8 | 12, 10, 9, 11, 12, 10, 9, 11 | Contato, peso, passagem e elevação em cada lado. Sincronizar o contato pela distância percorrida. |
| `run` | 10 | 6, 5, 6, 5, 7, 6, 5, 6, 5, 7 | Joelho à frente e calcanhar traseiro elevado. Na passagem, uma perna deve se distinguir da outra. |
| `stop` | 5 | 4, 5, 5, 6, 9 | Pé freia o avanço, quadril recua, gola assenta antes da ponta do pano. |
| `takeoff` | 4 | 1, 2, 2, 2 | Transferência rápida de peso, apoio nos dedos e extensão de quadril. O impulso acontece assim que o comando é aceito. |
| `rise` | 5 | 4, 6, 7, 8, 8 | Perna da frente flexionada e perna traseira alongada, com a espada perto do corpo. |
| `apex` | 4 | 4, 5, 5, 5 | Joelhos aproximam. Manto ainda sobe enquanto o centro de massa desacelera. |
| `fall` | 5 | 4, 6, 6, 7, 8 | Pernas desenham silhuetas distintas. Tecido retém a direção de queda antes da abertura. |
| `brace` | 3 | 2, 2, 3 | Tornozelos procuram a superfície prevista, joelhos preparados para o impacto. |
| `land` | 6 | 3, 4, 4, 5, 6, 7 | Contato no primeiro quadro, compressão no segundo e soltura progressiva do pano. |
| `dash_ground` | 5 | 2, 3, 4, 5, 6 | Pé impulsor e braço recolhido. Manto abre no arranque, fecha na desaceleração. |
| `dash_air` | 5 | 2, 3, 4, 5, 6 | Impulso horizontal com as duas pernas recolhidas em direções distintas. |
| `wall_slide` | 6 | 9, 12, 14, 10, 14, 15 | Palma e sola voltadas para a parede. A borda do manto desliza atrás do corpo. |
| `wall_jump` | 5 | 2, 3, 5, 7, 10 | Pé empurra a parede e a capa vira depois do tronco. Liberar pose no mesmo tick se o dash for aceito. |
| `heal` | 9 | 5, 6, 8, 9, 10, 10, 11, 12, 13 | Mostrar recolhimento, mãos de cura, expansão e recuperação com o Lume. Normalizar ao canal de 84 ou 60 ticks. |
| `hurt` | 5 | 2, 3, 5, 7, 10 | Tronco cede ao golpe. Desenhar o retardo da espada e da cabeça em relação ao corpo. |
| `death` | 10 | 4, 6, 7, 7, 9, 10, 11, 12, 14, 18 | Torção, joelho no chão, espada abaixa, capa se acumula na base. Sustentar a pose final até o reinício. |
| `interact` | 7 | 4, 4, 5, 7, 7, 8, 8 | Mão toca o ponto de uso no tick 8. Desenhar variantes para descanso, fonte e alavanca usando o mesmo encaixe. |

As durações definem guias para o desenho e a edição das poses. Os limites de aterrissagem, janela de cura e execução do dash continuam com a simulação. Os quadros de ataque ficam para a próxima etapa autorizada.

## Manutenção e ferramentas

- Edite as chaves em `hero_animation.h`. A duração de um trecho é a diferença entre os ticks de duas chaves. Use `Stride` para passar pelo ciclo pela fase do passo e `Channel` para uma ação cuja duração varia sem mudar a ordem das poses. Estados longos usam `Loop` ou seguram a última chave. Ângulos usam radianos e deslocamentos usam pixels do rig.
- Consuma `serial[Event]` comparando com o último contador visto. `Contact`, `PlantFront`, `PlantRear`, `Launch`, `Burst`, `Recoil` e `Mend` refletem acontecimentos existentes. `Touch` vem de uma chave da interação. Os efeitos e sons existentes já seguem o jogo, então a etapa evita emitir o mesmo efeito duas vezes.
- O Tweeny 3.2.1 existente calcula a curva curta de mistura. A seleção de estado e os eventos continuam em ticks inteiros.
- A busca por OpenBone encontrou projetos homônimos sem um runtime C++ verificável para este pipeline. Krita fica como destino do desenho dedicado e estava indisponível no ambiente de compilação. Effekseer mantém a avaliação anterior de [backends em VFX](../vfx/README.md). O sistema usa o renderizador SDL2 atual e os efeitos nativos disponíveis.
- As referências de Game Feel e Performance Optimization orientaram as interrupções e o ensaio de desempenho com o mesmo roteiro e resolução. A skill específica de animação em Godot tem instruções ligadas à engine de origem. [Awesome GameDev Agent Skills](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/)

## Reprodução dos testes

Execute na raiz do projeto com SDL2 de desenvolvimento e os assets do jogo preparados.

```sh
mkdir -p build/hero-test/save
g++ -std=c++14 -O2 tools/hero_animation_test.cpp -lSDL2 -o build/hero-test/check
build/hero-test/check build/hero-test/save
g++ -std=c++14 -O2 tools/hero_animation_bench.cpp -lSDL2 -o build/hero-test/bench
build/hero-test/bench
```

O benchmark mede o trecho de jogo na Nascente em 1920 × 1080. Cada execução usa três lotes de 240 quadros após aquecimento, com dois passos de lógica por quadro. O tempo inclui o desenho da sala em CPU e exclui a apresentação da janela. Para regravar a prévia, passe `capture` seguido do diretório temporário de save e receba BGRA 960 × 540 a 60 quadros/s na saída padrão.
