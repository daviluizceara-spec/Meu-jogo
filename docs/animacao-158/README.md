# Travessia 01.58 · Animação do protagonista · Etapa 1.2

[Windows x64 (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.58-animacao-windows/docs/animacao-158/Travessia-158-animacao.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.58-animacao-ps4/docs/animacao-158/Travessia-158-animacao.pkg)

Abra **Pista de movimento** e pressione **F1** no teclado ou **Triângulo** no controle. Use esquerda e direita para percorrer os 14 clipes. **R** ou **L3** repete o clipe desde o começo. [Vídeo dos clipes](visor.mp4)

## Preparação artística

A prancha sem texto forneceu 88 recortes individuais. As janelas têm larguras diferentes e seguem os limites das poses, com limpeza de alpha residual para revisão. A escala é comum dentro de cada ação, preservando a variação de altura no freio e na queda. A ficha registra caixa original, recorte, escala de revisão e ponto de referência. Os pontos de apoio para gameplay são os pés, o quadril, o ombro e o cotovelo da arte original.

| Marca | Quadros | Uso |
| --- | ---: | --- |
| G | 47 | Poses legíveis usadas como guia para o rig. |
| R | 19 | Refazer antes de qualquer uso como sprite. Incluem pernas sobrepostas, bordas cortadas ou silhuetas incompatíveis. |
| B | 22 | Corpo fundido a rastros, poeira, clarões ou parede. Refazer o corpo em camada separada. |

A aterrissagem pede novos recortes do contato com o chão, especialmente 01, 02 e 04. No dash, 03–05 misturam ecos e rastro com o corpo. Os cinco quadros de deslizamento incluem a parede. Na cura, 04–07 têm brilho fundido às mãos e ao manto. Na derrota, 05–10 perdem contorno ou misturam fragmentos com o corpo. A ficha identifica os demais casos por ação e número. [Prancha de revisão](revisao.jpg) · [Ficha quadro a quadro](quadros.json)

O jogo renderiza as peças ilustradas aprovadas, com novas poses de tronco, pernas, braços articulados e três camadas de tecido. As sobreposições coloridas do pacote serviram como referência. Os efeitos continuam em camadas do motor. Krita e Aseprite estavam indisponíveis neste ambiente. O [preparador de referências](../../tools/hero_reference.py) reproduz a separação técnica a partir do PNG fornecido.

## Integração e verificação

- A fase da passada acompanha a física da 1.1. A aterrissagem usa o contato real, a cura acompanha a carga de Lume, e a interação com objetos ou diálogos tem um gesto visual próprio. A derrota termina apoiada no chão.
- A esquiva está no visor como estudo visual. A campanha conserva as ações e os desbloqueios existentes.
- O replay cobriu os 14 clipes. A verificação do jogo confirmou física, hitstop, contatos e pixels de ataque idênticos no teste com e sem o novo controlador visual. O atlas do protagonista conserva 320 × 354 px.
- O PKG passou nas 28 verificações do OpenOrbis. Execução em PS4 físico aguarda teste.

[Estados do jogo](jogo.log) · [Visor e eventos](visor.log)
