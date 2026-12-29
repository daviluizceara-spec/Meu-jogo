# Validação 01.42

- Foram gravadas sete sequências de combate e uma amostra na Nascente. A prévia contém 504 quadros a 60 quadros/s e áudio estéreo reproduzido pelo mixer do jogo. A revisão visual reuniu 16 quadros consecutivos por sequência, incluindo o impacto e a recuperação. [Comparativo 01.41 e 01.42](comparacao.jpg) · [Revisão de 112 quadros](revisao.jpg)
- O teste verificou o primeiro tick de resposta, a retenção e expiração do buffer durante hitstop, o encadeamento, o cancelamento por dash, um contato por alvo e a coincidência da ponta da espada com a hitbox. Também verificou que o pogo ocorre uma vez no alvo de treino e que os requisitos da campanha permanecem fechados.
- O SDL recebeu J e as três direções de ataque no DualShock 4 virtual. O executável final também foi iniciado sob Wine com um save anterior, e recebeu salto e ataque pelo teclado. [Captura da versão Windows](windows.jpg)
- A bateria anterior passou com 24 casos de corte, 29 transições direcionais da região e 269 superfícies verificadas. A descoberta de Vidro e Eco continuou acessível com a lâmina alinhada à escala visual. Os testes de Véspera, Nácar, Guardião, vida, cura e destruição passaram. O Guardião percorreu as duas fases e os quatro ataques em cada fase. Os inimigos comuns apresentaram igualdade de pixels no teste de HUD com vidas diferentes.
- A build Windows teve 29 recursos internos conferidos. O build OpenOrbis passou por 28 verificações estruturais do PKG. A extração confirmou o executável, o rig, o terreno, os interativos, os cenários e a abertura. Execução no PS4 físico e teste com DualShock 4 físico permanecem pendentes.

## Desempenho

Linux, GCC com C++14 e `-O2`, 1920 × 1080. Três rodadas pareadas, cada uma com 420 quadros do laboratório e 60 da Nascente após aquecimento. Os resultados abaixo são as medianas das três rodadas e medem desenho em CPU, sem apresentação da janela.

| Cena | Mediana 01.41 | Mediana 01.42 | P95 01.41 | P95 01.42 |
|---|---:|---:|---:|---:|
| Laboratório | 1,718 ms | 1,702 ms | 2,062 ms | 2,007 ms |
| Nascente | 11,400 ms | 10,966 ms | 13,215 ms | 12,038 ms |

O rastro guarda até 12 amostras da lâmina em armazenamento fixo e rasteriza somente os spans visíveis. O teste de janela e o benchmark de CPU são medições distintas. [Medições brutas](bench.txt)

As poses e os rastros desta etapa usam o rig aprovado e a renderização nativa. A folha de produção descreve as poses raster e os rastros pintados que ainda precisam de acabamento artístico. [Especificação para Krita](README.md)
