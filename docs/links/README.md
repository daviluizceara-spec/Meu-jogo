# Travessia 01.32 · Passagens das Ruínas

[Vídeo do motor a 60 quadros por segundo](Travessia-132.mp4) · [Executável em Wine](windows.jpg) · [SHA-256 dos pacotes](SHA256.txt)

Atravesse as laterais em movimento e suba pelos vãos saltando. Caia pela abertura ou segure para baixo se já estiver apoiado nela. Barca, elevador e mecanismos mantêm a interação explícita. Os requisitos de passagem continuam nos dados do LDtk.

| Trajeto | Aproximação | Travessia | Chegada |
|---|---|---|---|
| Nascente → Átrio | ![](A-1-00.jpg) | ![](A-1-16.jpg) | ![](A-1-30.jpg) |
| Nascente → Canal | ![](A-2-00.jpg) | ![](A-2-16.jpg) | ![](A-2-30.jpg) |

A câmera antecipa quedas. A passagem usa uma captura do cenário anterior com borda suave. O protagonista e a interface continuam separados. A junção ainda pode ser percebida entre biomas contrastantes. Se o próximo fundo demorar, a imagem anterior permanece até a conclusão da leitura.

## Validação

- [Percurso e persistência](ruins_test.log) — 10 salas, 269 superfícies, 32.960 estados, 3 descansos, retorno pelos 3 atalhos, morte, migração e recarga. Das 15 ligações, uma é de mão única. Foram verificadas 29 travessias e 9 condições de bloqueio, incluindo a volta proibida.
- [Tempos por ligação](region_transitions.log) — teste nativo Linux SDL, 464 quadros medidos, mediana 10,69 ms, p95 17,35 ms, 26 acima de 16,67 ms. Decodificação a frio de 10,58 a 29,98 ms. Espera adicional medida separadamente de até 12,63 ms. O vídeo foi exportado em passo fixo e não mede desempenho.
- O pré-carregamento prioriza uma saída próxima pela posição e velocidade. Dois panoramas e a captura ocupam até 31,35 MiB juntos, excluindo decodificação, demais texturas e memória geral do processo.
- [Windows](windows.txt) compilado e aberto até a partida via Wine. [PS4](ps4.txt) compilado com OpenOrbis e verificado estruturalmente. Falta testar em Windows nativo e no console, inclusive o erro CE-34878 relatado no menu.
