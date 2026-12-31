# Travessia 01.61 · Fauna da Nascente

Abra **Pista de movimento** e pressione **F2** ou **L1** duas vezes. Na arena, **R** ou **L3** reinicia. **F4** ou **R3** alterna entre as técnicas de treino e as disponíveis num novo jogo. **Tab** ou **R2** mostra as áreas de acerto. A arena tem progressão e estado próprios. Somente a vida e o Lume do protagonista são mostrados durante o encontro.

| Inimigo | Comportamento | Tempo de antecipação e recuperação |
| --- | --- | --- |
| Casco de Vertente | Patrulha, persegue e desfere um golpe frontal com o antebraço. Solta lascas no contato. | 420 ms e 410 ms |
| Saltador de Junco | Abaixa antes de saltar em arco. A investida tem uma janela aérea curta e deixa poeira no pouso. | 380 ms e 370 ms |
| Esporídeo | Abre a vagem e dispara uma semente com mira fixa, bloqueada pelo terreno e consumida no primeiro impacto. O pólen é visual. | 570 ms e 520 ms |

A vida equivale a quatro, dois e três cortes básicos, respectivamente. O motor reutiliza o golpe, a esquiva, o pogo, a detecção de terreno e o mixer existentes. Os três compartilham o controle de compromisso para evitar antecipações simultâneas. A patrulha respeita paredes e bordas. Mapas, inimigos da campanha, saves e requisitos de progressão permanecem preservados.

O importador verifica os SHA-256 dos 48 quadros, quatro texturas da semente e 18 WAVs, respeitando a raiz de cada manifesto. Os quadros usam o pivô fornecido com compensação após o recorte das bordas transparentes. Os passos seguem os marcadores. Os clipes são editados para aproximar o início audível dos eventos, com fades nas bordas. As poses do pacote são discretas, com uma única pose de execução em alguns golpes. A biblioteca carrega ao entrar na arena, com cerca de 10,2 MiB de pixels e áudio decodificados. [Importador](../../tools/fauna-assets.py)

## Evidências

- [Prévia da arena com áudio](previa.mp4) e [captura do executável Windows no Wine](arena-windows.jpg).
- Passaram testes das três espécies nos dois sentidos, das janelas ofensivas, de acerto e derrota, das bordas e do disparo contra parede. Também passaram as regressões do combate, dos efeitos 1.4, dos desbloqueios e do Guardião. [Teste da fauna](../../tools/fauna_test.cpp)
- Na pista em Linux, 579 quadros tiveram mediana de 1,72 ms, percentil 95 de 2,06 ms e máximo de 24,85 ms de renderização por software. A medição não inclui apresentação da janela e não representa a campanha nem o console.
- O executável x64 abriu a arena via Wine, com navegação, ataque e reinício por teclado. A compilação OpenOrbis passou nas 28 verificações do PKG. O desempenho em PS4 físico e com DualShock 4 segue pendente.
