# Travessia 01.65 · Correções de gameplay

[Capturas dos três inimigos na campanha](inimigos.jpg) · [Dez salas](salas.jpg) · [Vídeo do Guardião](guardiao.mp4) · [Execução Windows via Wine](windows.jpg) · [Resultados](testes.txt)

## Campanha

O LDtk tem seis spawns nas rotas jogáveis. Casco de Vertente aparece na Nascente, no Jardim e no Coro; Saltador de Junco aparece na Ponte; Esporídeo aparece no Canal e no Coro. Os seis pontos têm piso verificado e os três inimigos foram capturados durante combate no compositor de gameplay. Nácar e Véspera perderam suas quatro instâncias, o caminho de spawn anterior e os bancos de arte dos executáveis. A campanha conserva geometria, IIDs e todos os pontos que não são inimigos. As 29 direções de passagem foram exercitadas no carregamento e chegada. O Coro mantém sua condição de vitória pelo encontro local. A interface mantém barras de vida exclusivas de chefes.

## Guardião e cenários

O encontro é o do Guardião Esquecido V2. A entrada agora sai da pose sustentada para o repouso animado antes de devolver o controle, o ciclo de passos avança pelo deslocamento e o fim da transição usa a animação da segunda fase. Ajustei as poses e o tempo de leitura da queda e mantive os quadros de ataque, hitboxes e eventos existentes. O teste de combate percorreu os seis padrões, incluindo projétil, transição e derrota. O vídeo registra as duas fases com as poses de corpo inteiro disponíveis.

A produção externa ainda deve desenhar uma segunda pose corporal de reação forte da fase 1, a recomposição da guarda após o projétil da fase 2 e o recuo corporal após o ataque de área da fase 2. Os quadros fornecidos já cobrem o golpe e o repouso, mas faltam essas ligações distintas. A versão usa as poses ilustradas existentes nessas lacunas.

Os cinco efeitos de cascata da Nascente e do Canal receberam bocas de pedra e destinos ajustados aos apoios do mapa. O piso e as passagens conservam os contornos jogáveis. Atenuei os padrões de alto contraste nas paredes das cinco famílias visuais e reduzi o trabalho nas margens transparentes das camadas. As dez composições foram renderizadas e revisadas. O preenchimento de fundo das paredes ainda usa amostras repetíveis da arte existente. A animação ambiental permanece ativa.

## Salvamento e desempenho

A escrita grava em arquivo temporário e promove o resultado ao slot somente após fechar ou sincronizar. O teste bloqueou a escrita de propósito e reabriu o último slot válido. Checkpoint, recompensas e as quatro árvores de diálogo persistiram nos testes. A causa exata da mensagem vista no aparelho original continua sem confirmação. O EXE abriu e carregou um save no Wine. O PKG passou nas 28 verificações do OpenOrbis. Execução e FPS em PS4 físico continuam pendentes.

A [captura Tracy](perfil.tracy) e o [CSV das zonas](zonas.csv) identificam composição pintada, iluminação e terreno entre os maiores custos. A captura foi instrumentada e teve concorrência de processos. No comparativo normal em Linux, a 1920 × 1080 e com o mesmo roteiro de câmera, o P95 do Coro foi de 12,30 para 7,92 ms e o da Nascente de 9,47 para 9,12 ms. O Jardim passou de 10,67 para 10,81 ms. A Nascente registrou dois quadros acima de 16,67 ms em 120, com pico de 35,39 ms. A meta de 60 FPS ainda exige validação em hardware. [SHA-256](sha256.txt)
