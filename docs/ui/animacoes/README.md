# Travessia 01.48 · Animações da V3

O Tweeny existente agora controla a abertura e o fechamento da pausa, o cruzamento entre telas e o deslocamento das pontas de seleção. O jogo aceita a navegação durante o fade e retoma a simulação assim que o comando é confirmado. A opção de movimento reduzido suprime o cruzamento, o deslocamento de foco e a animação atmosférica do título.

As penas preservam o rastro de dano e a recuperação. O Lume tem curvas distintas ao ganhar ou consumir unidades. Na barra do Guardião, as pontas e o nome entram em tempos separados, com o indicador de vida perdida ainda visível antes de recuar. Os avisos de habilidade e item usam a tipografia e as ilustrações existentes. Os efeitos de foco, confirmação, abertura, retorno e descoberta passam pelo barramento de interface.

A atmosfera do título desloca a mesma ilustração em poucos pixels e acrescenta 14 partículas discretas. As transições reutilizam uma captura de 960×540 com 1,98 MiB, sem carregar novos PNGs ou fontes.

## Aprovação visual e verificação

- Comparei os 14 enquadramentos renderizados com as exportações aprovadas da V3. Título em repouso, inventário, mapa, habilidades, seleção de save, configurações e diário coincidiram byte a byte com as capturas anteriores do mesmo teste. A pasta de arte V3 permanece idêntica. O limite de chamadas do Figma impediu a validação direta nó a nó.
- O teste do controle virtual passou com a navegação completa, inclusive pressionamento mantido e cancelamento. Os testes também cobriram troca rápida, movimento reduzido, dano e recuperação, dano atrasado do chefe, reutilização do buffer e escalas de 720p, 1080p e letterbox. A build Windows foi executada pelo Wine a 720p com um save existente.
- No Linux, o fundo animado custou **0,32 ms** por quadro em média. Durante o cruzamento, fundo e composição somaram **3,76 ms** no teste de 180 quadros. O custo adicional se concentra na duração do cruzamento. A captura do Guardião mediu **19,14 ms** de desenho por quadro com a codificação concorrente. Esse cenário excedeu o orçamento de 16,67 ms no ambiente de captura.
- OpenOrbis compilou as mesmas alterações e o PKG passou nas 28 verificações. A extração confirmou o executável e os recursos principais. A instalação, os controles físicos e o desempenho no PS4 ainda precisam de teste.

[Capturas das 14 telas](telas.jpg) · [Vídeo com menus, descoberta e luta](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.48-build/docs/ui/animacoes/animacoes.mp4)
