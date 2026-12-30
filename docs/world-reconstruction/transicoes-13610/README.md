# Travessia 01.55 · Transições naturais

[Windows x64 (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.55-transicoes-windows/docs/world-reconstruction/transicoes-13610/Travessia-155-transicoes.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.55-transicoes-ps4/docs/world-reconstruction/transicoes-13610/Travessia-155-transicoes.pkg)

As travessias horizontais e verticais usam um fade colorido de 100 ms na saída e 150 ms na chegada. A câmera conserva o enquadramento no eixo perpendicular dentro dos limites da sala. A velocidade horizontal, o impulso aéreo e a animação seguem na chegada. A física usa as coordenadas de pouso do LDtk.

A proximidade e a velocidade do protagonista orientam a pré-carga. A sala de origem e seus recursos permanecem ativos até a próxima ficar pronta. A cortina mantém parte da cena visível durante a espera. Falha ou tempo excedido reabre a origem. Saídas ocultas conservam seus critérios de descoberta.

As duas bocas compartilham a cor da soleira. Os vãos usam guarnições compatíveis, com vegetação e ornamentos do destino introduzidos junto à entrada. Gradação, névoa e ambiente sonoro aproximam-se do perfil seguinte antes da troca. A música conserva o crossfade existente e continua quando as salas usam a mesma faixa.

## Fronteiras futuras

Passagens usam os IDs e destinos já registrados no LDtk. O motor aplica a mesma aproximação visual e sonora ao conectar duas regiões. T01 mantém a previsão de um aqueduto em declive entre a Galeria de Adução e o Delta. T02 mantém um terraço com passagem apoiada até o Bosque. Os dois primeiros pátios devem conservar a boca de retorno, harmonizar o piso dos dois lados e usar a trava de Vitória prevista no mapa mestre. Essas fronteiras são especificações de encaixe para o conteúdo futuro. A geometria da campanha e seus três locais especiais permanecem iguais à 01.54.

## Verificação

- Campanha: 29 direções, 9 travas, caminhada, salto, dash e shafts. O teste de falha de orçamento conservou a origem.
- Mundo de teste: 218 travessias em 36 salas, incluindo 18 cruzamentos entre regiões. Houve uma espera acima de 1 ms, de 24,2 ms, com a pré-carga do ensaio. O desenho em 1080p no host teve mediana de 11,6 ms e P95 de 18,3 ms. Esses tempos incluem somente o desenho fora da tela.
- Os testes dos três locais especiais passaram novamente. O PKG compilou com OpenOrbis e passou nas 28 verificações do pacote. Execução e desempenho em console físico aguardam teste.
- [Travessias da campanha](rotas.log) · [Streaming entre regiões](streaming.log) · [Locais especiais](locais.log)
- O áudio manteve a faixa entre salas do mesmo perfil, fez crossfade ao trocar de perfil e rodou em SDL sem interrupções no ensaio. O executável Windows abriu o menu via Wine. [Teste de áudio](audio.log) · [Inicialização do executável Windows](windows-menu.jpg)
