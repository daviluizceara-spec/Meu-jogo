# Travessia 01.45 · Encontros da Etapa 12

Véspera antecipa um rasante e pode responder a um erro com uma segunda investida legível. Nácar prepara um jato em altura e direção fixas, alterna a saída lateral e a órbita e abre espaço depois de acertar. O Guardião mantém quatro golpes. No Santuário, a sequência passa por todos antes de repetir, a segunda fase escalona as espirais e os golpes de área dão mais tempo para cura ou contra-ataque.

O código usa perfis de voo e de ataques em [encounter.h](../../encounter.h). Protagonista e inimigos continuam usando a física a 120 Hz. As criaturas em repouso fora da vista dormem, e as comprometidas terminam seu movimento. Colisões de voo usam os sólidos do LDtk, com plataformas de mão única atravessáveis. Cortes e jatos param de causar dano quando um sólido bloqueia o contato. Luz, sombras, gradação e pool de partículas existentes continuam sendo usados. O brilho do Guardião é um ponto adicional no buffer de baixa resolução nos momentos de entrada, fratura, impacto e derrota.

As máquinas de estados existentes são pequenas e seguem fases de animação e combate compartilhadas com o desenho. BehaviorTree.CPP acrescentaria montagem e depuração para decisões que já cabem nas tabelas atuais. O Effekseer ficou fora da compilação porque os renderizadores oficiais avaliados não oferecem um caminho para as superfícies SDL2 usadas pelo OpenOrbis deste projeto. Foram usados os emissores nativos e o atlas existente. Tracy, Context7, Serena e Krita estavam indisponíveis neste ambiente. Foram aplicadas as orientações de Game Feel e Performance Optimization do catálogo [Awesome GameDev Agent Skills](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/).

As novas folhas de arte estão especificadas em [produção de arte](arte.md). A versão entregue melhora o movimento e a leitura com os recortes existentes. As poses desenhadas quadro a quadro identificadas na auditoria permanecem pendentes de produção.

## Validação

- Os dois caminhos de campanha do zero vencem o Guardião com movimento básico, salto e ataque horizontal. As habilidades conquistadas para chegar pelas rotas de cima e de baixo ficam disponíveis, mas nenhuma delas é necessária na luta. O teste verificou 108.240 estados de progressão, 269 superfícies e 29 transferências direcionais.
- O laboratório cobriu 228 situações de rasante, 24 situações de resposta da Véspera, 120 jatos da Nácar e os 16 pares de golpe, fase e direção do Guardião. Cobriram interrupção, cobertura por sólidos, cooldown depois de acerto, ativação fora da vista, intervalos de recuperação e ausência de barras comuns em gameplay. Os replays misturaram mais 140.000 passos. O teste de interativos confirmou destruição, descoberta e persistência.
- Windows x64 testado no Wine a 1280×720 com mouse no título, partida nova, abertura pulável, movimento e descanso. No Linux, 59,22 FPS em gameplay na Nascente após aquecimento com SDL dummy e entrada de controle virtual. Salvas novas e migradas foram exercitadas nos replays. PS4 foi compilado e empacotado com OpenOrbis. 28 verificações do PKG passaram. O executável, o vídeo da abertura e o atlas regional extraídos conferiram byte a byte. Faltam PS4 físico, DualShock 4 físico e Windows nativo.
- A medição abaixo é de desenho de quadro, sem a apresentação. Linux x86-64, um núcleo fixado, 90 quadros por cena a 1920×1080, mesma entrada e configurações, GCC `-O2`. A referência é `83376c9`. O orçamento de 60 FPS é 16,67 ms por quadro completo.

| Cena | Perfil | Mediana antes → depois | p95 antes → depois |
| --- | --- | --- | --- |
| Nascente | PC | 11,43 → 11,85 ms | 15,36 → 14,20 ms |
| Canal | PC | 13,12 → 12,40 ms | 15,83 → 14,22 ms |
| Coro | PC | 14,43 → 14,27 ms | 19,21 → 17,94 ms |
| Nascente | Ajuste de console em PC | 8,25 → 8,84 ms | 9,96 → 10,49 ms |
| Canal | Ajuste de console em PC | 9,85 → 9,97 ms | 12,57 → 11,97 ms |
| Coro | Ajuste de console em PC | 10,72 → 10,86 ms | 11,70 → 18,04 ms |

No teste isolado de 240.000 chamadas de combate com as criaturas fora da vista, Canal passou de 644,9 para 1,8 ms e Coro de 458,6 para 1,9 ms. O resultado mede trabalho evitado nessas chamadas. A mudança de IA tem pouco peso no tempo total de render. O p95 do Coro com o perfil de console oscilou para cima, portanto esta versão ainda exige verificação no aparelho.

## Capturas e downloads

A gravação usa quadros do motor e comandos reproduzíveis. **00:00** Véspera, **00:11** Nácar no Canal, **00:33** luta com as duas e **00:49** Guardião, da entrada à vitória no Santuário. [Vídeo](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.45-build/docs/encontros/encontros.mp4)

- Retratos de gameplay. [Véspera](vespera.jpg) · [Nácar](nacar.jpg) · [Guardião](guardiao.jpg)
- Windows x64. Um executável com mapa e recursos embutidos. [Travessia-145.exe](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.45-build/docs/encontros/Travessia-145.exe)
- Pacote OpenOrbis de teste. Instalação e desempenho no aparelho ainda precisam ser verificados. [Travessia-145.pkg](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.45-build/docs/encontros/Travessia-145.pkg)
- Rode `tools/encounter_test.cpp` para cobertura e fases, `tools/ruins_test.cpp` para campanha e saves, `tools/ps4_frame_test.cpp` para as medições acima e `tools/encounter_review.cpp` para reproduzir a gravação.
