# Travessia 01.60 · Efeitos de combate

No menu, abra **Pista de movimento** e pressione **F2** ou **L1**. Na pista, **F1** ou **Triângulo** abre os ajustes de hitstop, tremor e volume. **E** ou **Cima** aciona a ameaça do treino para testar a esquiva perfeita. [Prévia com áudio](previa.mp4)

O importador verifica dimensões, pivôs normalizados, transparência, mistura, PCM mono 48 kHz, referências e SHA-256 dos 28 PNGs e 20 WAVs do pacote. A importação é reproduzível com `python3 tools/combat-effects.py Travessia_14_Efeitos_Combate.zip`. Os bancos preservam os recortes com pivôs compensados e ajustam as bordas dos WAVs para aproximar os transientes dos eventos. São carregados na inicialização, com cerca de 1,04 MiB de pixels e PCM residentes. Cada efeito reutiliza o mesmo banco e o mixer existente.

Os arcos pintados entram junto à janela ativa e o rastro continua seguindo a lâmina da animação. Acertos em alvos usam o ponto de colisão. Madeira, pedra e armadura têm sons distintos quando o tipo é conhecido. Poeira e passos acompanham o contato dos pés, com tratamento por superfície. O descendente usa a interseção da lâmina ou uma aterrissagem confirmada durante a animação para acionar o efeito de chão. Dash, esquiva, esquiva perfeita, carregamento e dano têm seus próprios eventos. Parry, magia especial e escudo ficam com recursos disponíveis para quando houver os eventos correspondentes no jogo. As rotas e requisitos de desbloqueio da campanha permanecem os mesmos.

A fila visual tem 32 eventos, com recorte ao viewport e no máximo dois fragmentos por impacto na qualidade econômica. O hitstop usa o relógio de simulação e o buffer mantém o comando durante a pausa. No padrão do laboratório, o corte básico pausa por 5 ticks de 120 Hz, o carregado por 9 e a esquiva perfeita por até 5. A câmera usa o amortecimento existente e respeita a opção de redução de movimento.

O Effekseer publica backends para DirectX, OpenGL, Vulkan e Metal. A documentação direciona suporte a consoles para contato com o projeto. As superfícies SDL2 em CPU do Travessia não têm um backend público OpenOrbis validado, e o pacote traz PNG/WAV. A integração usa o compositor nativo do jogo. [Effekseer](https://github.com/effekseer/Effekseer#supported-platforms)

## Validação

- Passaram os testes direcionados de banco, quadros ativos, acerto único dos dois lados, passo, pouso, impacto descendente, esquiva perfeita e áudio de madeira e pedra. Dois impactos concorrentes atingiram 9.016 de 32.767 no teste do mixer. O pico da captura foi de −10,5 dBFS.
- Passaram as regressões de combate, animação, desbloqueios, Guardião e duas rotas das Ruínas, incluindo reabertura de saves. O teste antigo de colocação dos objetos falha na 01.59 e na 01.60, antes da lógica dos novos efeitos. O teste isolado cobre colisão, material e deduplicação dos objetos.
- Na renderização por software da pista, em Linux, foram medidos 478 quadros por modo. O percentil 95 foi 1,92 ms com os efeitos antigos, 1,96 ms com o pacote e 2,02 ms no modo econômico. Os números cobrem a renderização da pista, sem apresentar a janela, e não medem o custo total da campanha.
- O executável Windows x64 abriu no Wine. Foram testados o menu, a pista, os ajustes e o ataque carregado com teclado. A compilação OpenOrbis e as 28 verificações do PKG passaram. O desempenho em console físico ainda precisa de medição.

[Captura do carregado no executável Windows](windows-carregado.jpg)
