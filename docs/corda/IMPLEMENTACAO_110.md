# Travessia 01.66 · Corda do Peregrino

[Vídeo do percurso](previa.mp4) · [Captura do Santuário](santuario.jpg) · [Execução Windows via Wine](windows.jpg) · [Resultados](testes.txt)

## Percurso

| Sala | Modificação localizada no LDtk |
|---|---|
| Átrio do Sino | Carretel coletável no piso do banco, anel sob a alvenaria e patamar de treino. A passagem Nascente–Átrio continua utilizável sem corda. |
| Nascente | Um encaixe no calcário sustenta o anel que dá acesso ao depósito alto. O retorno concede uma unidade de capacidade de Lume. |
| Canal | Dois anéis e apoios formam a rota alta opcional. A pena aumenta a vida máxima. O tensor separado baixa a ponte e registra um atalho persistente; o caminho inferior segue aberto. |
| Santuário | A entrada lateral desce para a antecâmara inferior, onde se junta ao acesso da Vigília. O patamar obrigatório fica 640 unidades acima. Depois de usar o anel e pousar, o selo abre. O limiar, a arena e o Guardião continuam funcionando. |

As outras seis salas conservam suas geometrias. Os anéis de salas visitadas aparecem no mapa após o desbloqueio. O mapa só mostra a ponte como atalho após acioná-la. Checkpoints antigos do Santuário com base anterior à corda continuam acessíveis.

## Controle e integração

**F / L1** lança e solta. Direcione com o movimento ou cima/baixo e use cima/baixo durante o balanço para alterar o comprimento. A simulação a 120 Hz verifica alcance, linha de visão, colisões e soltura. A corda pode puxar um Esporídeo apto sem tirar vida. Um ataque, dash, salto ou dano pode interromper a ação conforme o estado. A progressão usa o registro existente de habilidades e eventos, com persistência do selo, atalhos e depósitos.

As peças do rig são desenhadas separadamente, com IK de dois ossos no braço. O primeiro segmento sai da mão e o último termina no anel durante a ancoragem. A ponte gira na dobradiça, a roldana gira no seu eixo e o contrapeso percorre a guia. A colisão da ponte é ativada quando o tabuleiro assenta. O portão desloca a sua colisão junto com a abertura. O importador verificou os 48 PNGs e empacotou 36 recursos. As 12 poses de corpo inteiro ficaram como referências para a animação articulada. Áudio e sistemas das etapas anteriores foram preservados.

## Validação

O replay criou um save sem corda, cruzou da Nascente ao Átrio pelo percurso jogável e adquiriu a habilidade no mundo. Os demais trechos foram exercitados a partir de pontos jogáveis de cada sala, usando o mesmo estado de progressão e a mesma simulação da campanha. Passaram o treino, os dois anéis do Canal, o uso físico da ponte depois de reentrar, o segredo da Nascente, a subida obrigatória, o lançamento bloqueado, o puxão, o dano, a morte e o retorno ao checkpoint. O registro foi fechado e reaberto com a habilidade e as recompensas. O teste do Guardião passou nos seis padrões, nas duas fases e na recompensa.

O compositor Linux renderizou 1.156 quadros do replay em média de **11,55 ms**, com pico de **131,78 ms** numa sequência que inclui trocas de sala. O vídeo usa saída a 60 quadros por segundo. O EXE abriu no Wine e carregou o save. O PKG passou nas 28 verificações do OpenOrbis. Ainda falta medir a estabilidade e o FPS em PS4 físico. [Hashes](sha256.txt)

A importação usa `python3 tools/corda-assets.py /caminho/extraido/corda`. O banco usado pelo jogo já está versionado. Para reproduzir o teste, compile `tools/rope_test.cpp` com C++14 e SDL2 e passe uma pasta de save de teste vazia. O argumento adicional `video` emite BGRA 960 × 540 pelo compositor real.
