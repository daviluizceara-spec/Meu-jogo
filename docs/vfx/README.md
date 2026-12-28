# Travessia 01.34 · Efeitos nas Ruínas

[Vídeo de gameplay](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.34/docs/vfx/Travessia-134.mp4) · [Verificação dos downloads](SHA256.txt)

A prévia é uma sequência de simulações do jogo com entradas programadas. A cura e o dash aparecem na Nascente, o salto na água no Canal, a folhagem no Jardim e os impactos na Ponte e no Santuário. O vídeo é silencioso e foi exportado a 60 quadros por segundo. O [registro da sequência](replay.log) indica os tipos emitidos. Efeitos pequenos ficam menos visíveis na redução para 540p.

![As dez salas em ordem de A a J](salas.jpg)

## Personalização

O executável inclui [vfx.cfg](../../vfx.cfg). Para substituir os valores no Windows, salve uma cópia desse arquivo ao lado do EXE e reinicie o jogo. A primeira linha ativa aceita `quality 2` para a versão completa, `quality 1` para reduzir densidade e capacidade, ou `quality 0` para voltar aos efeitos anteriores. Os valores de sala incluem uma reserva para ações. Cada linha de efeito define duração, largura, opacidade, gravidade, vento e duas cores RGB.

O [sistema nativo](../../vfx.h) usa um atlas de máscaras extraído na inicialização das pinturas fornecidas em arte/regiao/efeitos. Os pincéis definem curva de entrada e saída, escala, rotação e espaço de simulação. O pool tem 192 posições e o conjunto ocupa 173.736 bytes no teste Linux. Luz e gradação são aplicadas ao ambiente antes de desenhar os atores. Efeitos de combate recebem a tonalidade dos personagens. A detecção de golpes, a pausa de impacto e o tremor continuam no sistema de combate.

O [Effekseer](https://github.com/effekseer/Effekseer#supported-platforms) oferece renderizadores para APIs gráficas. Travessia usa SDL_Surface ARGB8888 na CPU. Não encontramos backend oficial direto para essa superfície nem integração pública OpenOrbis confirmada. Mantivemos o mesmo código nativo nas duas builds. Das orientações de [Game Feel](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/game-feel/) e [Performance Optimization](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/performance-optimization/), aplicamos intensidade por evento e medição com orçamento por quadro.

## Testes

- [Teste VFX](vfx_test.log) e [fonte](../../tools/vfx_test.cpp) — 20 pincéis isolados, expiração, impacto por material, repetição da simulação, limites em dois níveis e dez salas. Em Linux com SDL2 e C++14 -O3, renderização a 1920×1080 fora da tela, 90 quadros por sala por modo após seis de aquecimento, mesma trajetória de câmera. Média anterior 9,864 ms, com VFX 10,321 ms. Acima de 16,67 ms em 10/900 e 19/900 respectivamente. No Coro, p95 de 18,533 e 18,870 ms. Os tempos excluem apresentação, áudio e simulação de combate.
- [Passagens](region_transitions.log) — 29 direções, 49/725 quadros acima da meta, p95 de 17,57 ms. [Rotas e saves](ruins_test.log) e [combate e áudio](combat_test.log).
- [Windows](windows.txt) — 28 conteúdos validados, partida aberta no Wine. [PS4](ps4.txt) — 28 verificações de pacote, vídeo e dados de região e NPCs extraídos e comparados. Sem medições em hardware de destino. O erro CE-34878 relatado anteriormente continua sem confirmação no console.
