# Abismo · 13.6.11A.5.1 · build 01.56

[Windows x64 (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.56-abismo-windows/docs/world-reconstruction/abismo-13611a51/Travessia-156-abismo.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.56-abismo-ps4/docs/world-reconstruction/abismo-13611a51/Travessia-156-abismo.pkg) · [Mapa LDtk](../../../ldtk/Ruinas-do-Silencio.ldtk)

O Abismo mantém **5.760 × 6.400 unidades**. Duas massas de xisto enquadram o poço, com terraços de retorno a oeste, uma travessia em níveis a leste e um percurso inferior sob o Colosso. O comprimento total das plataformas de sentido único caiu de **35.248 para 14.144 unidades**. Restaram **27 trechos**, ante 38.

O Colosso repousa sobre uma fundação sólida, com o arco da escultura no acesso à câmara e o guincho abrindo a descida existente. Os cristais marcam os pontos de retorno, e a luz âmbar marca o interior da câmara. A composição reaproveita os recortes ilustrados do jogo. A referência do pacote orientou o contraste e as silhuetas.

## Capturas do jogo

- [Fenda do Impulso](fenda.jpg)
- [Terraços de xisto](terracos.jpg)
- [Desfiladeiro e travessia baixa](desfiladeiro.jpg)
- [Colosso Partido](colosso.jpg)
- [Passagem inferior do Coro](coro.jpg)

## Verificação

- O comparativo do LDtk mostrou alterações apenas no IntGrid Collision do Abismo. Dimensões, entidades, chegadas, passagens e as outras nove salas coincidem com a 01.55.
- A física do jogo conectou 20 pontos de referência e verificou o retorno a partir das superfícies alcançáveis com salto básico, tanto com o guincho fechado como aberto. O ensaio de travessia cobriu a entrada 05, as passagens 06, 07 e 08 nos dois sentidos e o atalho 10 com seu requisito de dash.
- As duas rotas da campanha chegaram ao Santuário em saves novos. O teste do Colosso verificou a descoberta física, a recompensa única, a queda pelo atalho e a persistência do guincho.
- Compilação Windows x64 e compilação OpenOrbis concluídas. O PKG passou nas 28 verificações de integridade. Execução e desempenho em PS4 físico aguardam teste.

[Geometria](geometria.log) · [Passagens](passagens.log) · [Campanha](campanha.log) · [Locais especiais](locais.log)
