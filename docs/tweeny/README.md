# Travessia 01.40 · Animações com Tweeny

[Windows](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.40/docs/tweeny/Travessia-140.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.40/docs/tweeny/Travessia-140.pkg) · [Prévia de 8,7 s](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.40/docs/tweeny/Travessia-140.mp4)

## Integração

O Tweeny vem da [tag oficial v3.2.1](https://github.com/mobius3/tweeny/tree/v3.2.1), commit `4fc3b2b01f384a12bfec84205d4f4367cce6fa3a`. Os headers foram copiados com a [licença MIT](../../third_party/tweeny/LICENSE). A série 4 exige C++17. A versão escolhida compila com o C++14 do jogo, usando as declarações POSIX já configuradas no OpenOrbis. A biblioteca é usada por inclusão de headers e não adiciona bibliotecas ao link nem altera a renderização SDL2.

A camada [`UiAnim`](../../ui_animation.h) usa curvas oficiais da biblioteca em trilhas de armazenamento fixo. O título e os menus recebem o tempo de parede a partir do contador SDL. Alguns eventos visuais, como descoberta e entrada do chefe, conservam sincronização com a duração que o jogo já define em ticks. A atualização de barras de vida e Lume saiu da simulação e passou para a camada de apresentação. Vida, Lume, cura, dano, colisão e comportamento do Guardião seguem as mesmas regras.

A interface conserva o visual da 01.39. As penas têm eco temporário de dano, recuperação e pulsação discreta com uma unidade restante. O Guardião tem preenchimento inicial, nome e epíteto em etapas, rastro de vida perdida, cor de fase interpolada e retirada ao fim da luta. A entrada do logo, seleção, inventário, controles, salvamentos, entrada dos diálogos, notificações e panorama do mapa ganham movimentos curtos. A seleção e os comandos mudam no momento da entrada. No PS4 os redesenhos decorrentes apenas de animação de menu são limitados a 30 Hz. Em repouso, o menu só redesenha quando há uma mudança.

O fluxo usa as recomendações de resposta imediata e redução de movimento da skill UI/UX Pro Max, com a [composição editável existente no Figma](https://www.figma.com/design/IPRyiJYqPTf1gpBHZPrJqo?node-id=1-24) como referência. **Movimento reduzido** em Configurações corta as interpolações de interface e o dissolve de saída do vídeo. O ajuste usa o campo de preferência existente. As operações de carregamento continuam exibindo seu progresso a cada etapa. A arte do fundo do menu fica estática para preservar a leitura e o custo quando não há interação.

## Reutilização

Armazene uma trilha no dono da interface. Um canal pode representar posição, escala, opacidade, dimensão ou um contador. Use `UiAnim::rgb` para três canais de cor. Atualize com milissegundos decorridos, de preferência uma vez por quadro e somente enquanto a tela estiver visível.

```cpp
UiAnim::Track<2> reveal;
reveal.set({8.f, .8f});   // deslocamento e opacidade
reveal.append({0.f, 1.f}, 150, UiAnim::Ease::Out);
reveal.append({0.f, 1.f}, 80, UiAnim::Ease::Linear);
// Durante a atualização da tela
reveal.advance(deltaMs);
// Em caso de nova entrada, começa do valor atual
reveal.to({3.f, .90f}, 90);
// Em caso de redução de movimento, aplica o destino
reveal.settle();
```

`cancel()` mantém o valor atual, `set()` reinicia com um estado explícito e `active()` indica se há etapas por executar. Para dano com rastro e recuperação rápida já existe `UiAnim::Meter`.

## Medições e testes

O [benchmark](benchmark.txt) executou a 01.39 e a 01.40 no Linux, em ordem alternada, desenhando em 1920×1080 com SDL2 e sem apresentação. HUD ficou em cerca de 0,026–0,027 ms. Guardião ficou em 0,053–0,057 ms. A composição do título variou de 0,62 a 0,70 ms. Trata-se de custo isolado da interface, sem medição de FPS total em hardware.

- [Temporização, interrupções e escala SDL](timing.txt) de 8 a 144 FPS simulados, 720p, 1080p e saída 16:10. O contador de alocações do teste ficou estável durante a execução das trilhas.
- [Controle virtual e saves](interface_test.txt), [vida e cura](survival_test.txt), [Guardião](boss_test.txt) e [regressão da região](ruins_test.txt).
- Windows aberto no Wine, com vários ciclos de pausa e [movimento reduzido ativado](windows-opcoes.jpg). [Recursos do EXE](windows.txt) e [validação estrutural do PKG](ps4.txt). O funcionamento em hardware PS4 ainda precisa de teste.
- A prévia usa situações controladas e o renderizador SDL2 real a 60 quadros por segundo. Ela é silenciosa.
