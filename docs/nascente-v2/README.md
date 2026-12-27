# Travessia 01.19 · Nascente

[Baixar para Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/nascente-v2/Travessia-119.exe) · 56.700.928 bytes

[Baixar PKG para PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/ps4-01.19/docs/nascente-v2/Travessia-119.pkg) · 84,5 MiB · [Validação do pacote](ps4.txt)

Execute o EXE em uma pasta sem um mapa LDtk externo para usar a versão embutida. O jogo mantém os saves. Uma partida nova mostra a abertura antes da Nascente. Quem já salvou em outra sala precisa voltar à Nascente para ver a mudança. Rever o filme pelo menu devolve o jogador à sala de origem.

![Chegada à Nascente](nascente.jpg)

[Travessia das plataformas](travessia.jpg) · [Descida até o canal](descida.jpg) · [Contador de FPS](fps.jpg) · [Registro dos testes](testes.txt)

## Escopo visual

O importador verifica o SHA-256, as dimensões e a transparência de 104 PNGs do manifesto. As duas composições de referência e as pranchas de revisão ficaram fora do executável. Os planos de fundo, arcos, cachoeiras, paredes, plataformas e vegetação seguem velocidades de câmera distintas. O banco, os mecanismos, a pluma e os efeitos ligados aos estados do jogo mantêm os recursos funcionais anteriores.

Os panoramas fornecidos têm 516 × 254 e 518 × 125 pixels. A ampliação suaviza os detalhes distantes. Os recortes têm transparência estimada na origem. A montagem ajusta as bordas sem sobrescrever os PNGs. O pacote visual segue a grade aprovada. Uma cópia externa com colisões diferentes na Nascente aciona as superfícies de segurança do renderizador anterior.

## Validação

- O LDtk permanece idêntico ao aprovado. A máscara visual dos sólidos coincidiu com a grade nas dimensões projetadas de 2560 × 1920. As 5.642 colunas de contato tinham arte com pelo menos 50% de opacidade até 5 pixels abaixo do topo. A física continua usando o LDtk.
- Teste nativo em Linux, 3.369 quadros de renderização por CPU a 1920 × 1080. Mediana de 5,34 ms e percentil 95 de 6,89 ms, sem apresentação da janela. Texturas e intervalos das paredes ocuparam 47,7 MiB.
- Abertura, entrada e descanso conferidos pelo Wine. Após o ajuste final de uma pedra, o EXE recarregou o save e completou a travessia até a descida. O teste automatizado também cobriu balsa, guincho, pluma, retorno e recarga.
- Compilação e ligação de verificação com OpenOrbis concluídas. Windows nativo, console físico e desempenho no PS4 seguem sem validação. O pacote 01.19 passou nas 28 verificações do PkgTool. A arte foi extraída e comparada com o arquivo original após a descompactação em blocos de 256 KiB.

SHA-256 do executável `8fe0c636a8cb2b8a7d8f3582c955b1b91b5584d16d18e96cd2924e4a2cee2027`.
