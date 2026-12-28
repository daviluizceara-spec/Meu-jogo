# Travessia 01.33

[Prévia horizontal e vertical](Travessia-133.mp4) · [SHA-256](SHA256.txt)

A imagem escurece por 22 passos e reaparece em 26 passos a 120 Hz, totalizando 400 ms. O jogo mantém a tela preta se o próximo panorama ainda não estiver pronto. A passagem preserva o áudio ambiente e dispensa a captura anterior de 8.294.400 bytes.

- [Transições](region_transitions.log) — 29 direções com o quadro da troca inteiramente preto. Na renderização fora da tela em Linux, 37 de 725 quadros passaram de 16,67 ms.
- [Regressão](ruins_test.log) — rotas, bloqueios, atalhos, movimento e saves.
- [Windows](windows.txt) — partida aberta em Wine. [PS4](ps4.txt) — verificações do pacote OpenOrbis. Sem teste em console físico.
