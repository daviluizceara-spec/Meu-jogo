# Travessia 01.62 · O Guardião Esquecido

Ao avançar pelo limiar do Santuário, a cena começa automaticamente. Depois da primeira apresentação registrada no save, as novas tentativas usam uma entrada abreviada. A derrota abre a saída. Aproxime-se do Núcleo para recolhê-lo. O Núcleo aparece no inventário e usa um ID persistente. O limiar é o checkpoint do encontro. Saves anteriores mantêm as recompensas que já possuíam e podem disputar o Núcleo.

O V2 substitui o chefe anterior e seu acionamento por botão. O combate usa 26 pontos de vida, com transição aos 13. Na primeira fase há investida, golpe vertical e arco. Na segunda há raiz localizada, projétil e golpe de área. As janelas de atividade e recuperação seguem os marcadores das poses. As três sequências cinematográficas rodam no motor e os ataques ficam suspensos durante as transições.

A arena usa as três camadas do pacote, oito quadros de água com cinco fases independentes, luz localizada e partículas. Foram importadas as 48 poses, oito efeitos visuais, nove sons e os três loops. A barra V3 usa a vida real do chefe, com preenchimento animado. A música é transmitida pelo leitor PCM existente, com emendas para os loops e fade entre as fases. O compositor SDL2 foi reaproveitado porque o backend Effekseer no OpenOrbis continua sem validação para este renderizador.

## Validação

- O teste cobriu os seis ataques nos dois sentidos, antecipação sem dano, fuga usando movimento e salto básicos, projétil bloqueado por terreno, dano único por golpe, transição de fase, vitória, recompensa persistente e reabertura do checkpoint. [Teste do chefe](../../tools/boss_test.cpp)
- O executável Windows abriu via Wine com um save de teste no Santuário. A entrada foi acionada pelo movimento e devolveu o controle após a apresentação. [Captura Windows](entrada-windows.jpg)
- A prévia reúne entrada, padrões, transição e vitória em casos controlados capturados no motor. Em 1.585 quadros de renderização por software em Linux, a mediana foi 8,31 ms, o percentil 95 ficou em 14,98 ms e o maior tempo foi 88,37 ms. A medição exclui a apresentação da janela e não confirma 60 FPS sustentados. [Prévia com áudio](previa.mp4)
- O PKG OpenOrbis passou em 28 verificações. O desempenho e os controles no PS4 físico seguem sem teste.
