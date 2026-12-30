# Ruínas do Silêncio · Locais especiais · 13.6.9.5

**Build 01.54** · [Windows (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.54-especiais-windows/docs/world-reconstruction/especiais-13695/Travessia-154-especiais.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.54-especiais-ps4/docs/world-reconstruction/especiais-13695/Travessia-154-especiais.pkg)

| Local | O que testar | Capturas do motor |
| --- | --- | --- |
| O Sino que Esqueceu · Coro | Leia a inscrição na nave. A visão de sete segundos mantém o controle do protagonista e revela uma pista para o nicho. A visão pode ser revista. O Fragmento de Memória é uma coleta única. | [Campanário](sino.jpg) · [Visão](memoria.jpg) |
| O Colosso Partido · Abismo | Atravesse o arco da cabeça para descobrir a câmara e a relíquia. O guincho libera a descida ao caminho inferior. A rota de entrada continua disponível para retornar à câmara. | [Câmara e guincho](colosso.jpg) |
| Santuário dos Peregrinos · Vigília | Converse no abrigo para receber o Amuleto do Viajante. O diário ganha páginas após os marcos já existentes. O banco do ponto de descanso da Vigília continua em sua posição original. | [Refúgio](peregrinos.jpg) |

Os 16 PNGs foram verificados contra o manifesto e integrados pelos pivôs fornecidos. Os recursos de cada local são carregados com a sala. As três recompensas aparecem no inventário com as ilustrações fornecidas. O amuleto é uma relíquia de coleção. O desconto de cura continua pendente de balanceamento, pois o custo atual de Lume usa unidades inteiras. O peregrino conserva a pose sentada do pacote.

## Validação

- O teste percorreu as seis interações com deslocamento e salto básicos, verificou a visão repetível, a coleta única, o retorno após abrir o guincho, as páginas do diário e a persistência ao reabrir o save. Também simulou falhas de escrita para verificar que a recompensa pode ser tentada novamente.
- As duas rotas da campanha voltaram a alcançar o Santuário. A única alteração no LDtk é o recorte da câmara e da passagem no IntGrid do Abismo. O comparativo preservou as entidades, as conexões e as outras salas da 01.53.
- O pacote PS4 passou pela compilação OpenOrbis e pela validação de integridade. O desempenho e a execução em PS4 físico aguardam teste no console. As capturas vieram do motor SDL2 no host de desenvolvimento.
- [Teste dos locais](../../../tools/landmarks_test.cpp) · [Saída do teste](locais.log) · [Regressão da campanha](campanha.log).
