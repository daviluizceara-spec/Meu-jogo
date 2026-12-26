# Ruínas do Silêncio · Greybox jogável 01.12

[Baixar para Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/10.4/Travessia-112.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/10.4/Travessia-112.pkg) · [Gameplay em 720p60](Travessia-112.mp4) · [Mapa no LDtk](../../ldtk/) · [SHA-256](SHA256SUMS)

O EXE já contém o mapa e os recursos. Abra diretamente. Na Nascente, aproxime-se do banco turquesa e pressione **E**. Espere **SALVO**. As linhas claras delimitam os sólidos. As plataformas douradas permitem subir por baixo. Para mudar de sala, pouse junto da seta e pressione **E**, inclusive nas saídas verticais.

![Descanso na Nascente, no executável Windows sob Wine](windows.png)

| Ação | Teclado | DualShock 4 |
| --- | --- | --- |
| Mover | A e D ou setas laterais | Analógico ou direcional |
| Saltar, inclusive da parede | Espaço, segure para subir mais | Cruz |
| Dash no chão ou no ar | K | R1 |
| Atacar | J, com W ou S para golpes verticais | Quadrado, com cima ou baixo |
| Curar no chão | Segurar Q | Segurar L2 |
| Interagir, atravessar, descansar ou iniciar o duelo | E | Cima |
| Voltar ao descanso ou à entrada do duelo | R | L3 |
| Percorrer treinos e voltar à região | F4 | R3 |
| Alternar contador de FPS | F3 | Options |

O perfil desta etapa é independente da 01.11. No Windows fica em `%APPDATA%\Travessia\Greybox`. No PS4 usa o contêiner `RUINASGB` do usuário ativo. O jogo alterna entre dois registros e escolhe o mais recente válido. Os desbloqueios também são gravados. A retomada parte do último descanso. Se aparecer **FALHA AO SALVAR**, o último avanço ficou apenas na sessão.

<details>
<summary>Rotas, segredos e pontos para avaliar</summary>

- **Rota alta · A → B → E → C → J.** Suba no Átrio, passe pelas estantes do Arquivo e acione a presilha. Na Ponte, enfrente Véspera ou passe por ela. A alavanca oeste libera a escada 14 de volta ao Átrio.
- **Rota baixa · A → F → D → H → I → J.** Desça da Nascente para o Canal. A fonte fica a oeste. Siga a leste e desça pelo Abismo até o Coro. Vença Véspera e Nácar, suba até a Vigília e descanse antes do Santuário.
- **Desvios.** A queda 05 do Átrio ao Abismo só funciona nesse sentido. O poço permite trocar de rota pela Ponte ou pela Vigília. Investigue a parede leste do Arquivo para entrar no Jardim pela passagem 13. A sexta pena e a alavanca 15 ficam em alturas diferentes. O atalho volta à Ponte.
- **Santuário.** Basta um dos objetivos, presilha ou vitória no Coro, para liberar as duas entradas. Interaja com o limiar para fechar o piso da arena. A vitória reabre o caminho e permite sair pelo outro lado. Somente o Guardião tem barra de vida.

</details>

## Testar uma edição sem recompilar

1. Coloque uma cópia de [Ruinas-do-Silencio.ldtk](../../ldtk/Ruinas-do-Silencio.ldtk) ao lado do EXE com esse nome exato.
2. Edite no LDtk 1.5.3, mantendo os níveis internos. Salve e reabra o jogo. Para voltar ao mapa embutido, renomeie a cópia externa. O [teste com a primeira sala renomeada e o início deslocado](ldtk-externo.png) usou o mesmo EXE.
3. Mantenha os prefixos A a J, a grade de 16 px de **Collision** e a camada **Pontos**. Pinte 0 para vazio, 1 para **Solid** e 2 para **Platform**. Ao mover uma saída, mantenha **Passagem** junto da borda e confira número, destino, regra, sentido e referência **Chegada** no outro nível. Deixe espaço livre de 94 × 272 px sobre o apoio dos pés.
4. Conserve os papéis das salas e dos objetivos. A aceita início e descanso. E e H liberam o Santuário. C e G operam os atalhos. Em J, alinhe **Limiar**, **Guardiao** e **PisoDuelo** na altura do chão. Cada sala comporta um descanso, uma Véspera e um Nácar. O importador aceita até 64 pontos e 508 retângulos de terreno por sala, com projeto externo de até 8 MiB.
5. Repita os testes de percurso após mudanças de geometria. O carregador valida formato, apoio e vínculos ao abrir. A possibilidade de completar o caminho é avaliada nos testes. Para levar o mapa alterado ao PS4, substitua o arquivo em `ldtk/` e recompile o pacote.

O [carregador](../../ldtk.h) usa [jsmn](../../third_party/jsmn.h) v1.1.0 sob MIT. Ele compacta células iguais em trechos, combina fileiras sólidas compatíveis e libera a memória temporária do JSON após a leitura. As salas compartilham a mesma física. A câmera acompanha os dois eixos e os inimigos consideram alturas e obstáculos do terreno.

## Verificação

[Registro dos testes](testes.txt) · [Portas e coordenadas](portas.txt) · [Roteiros](../../tools/ruins_route.h) · [Validações](../../tools/ruins_test.cpp) · [Retomada após reabrir o EXE](retomada.png)

- A suíte Linux com SDL2 passou nos 12 programas de teste. As duas rotas partiram de perfis limpos e terminaram com vitória por comandos simulados. O vídeo reúne trechos de duas sessões, com o desvio do Jardim e a aproximação pela Vigília.
- Foram testadas 29 travessias nas 15 conexões e 9 tentativas bloqueadas ou de sentido único. O teste de portas começa em cada saída e confere o destino, o apoio, a vida e o Lume. Entre os 156 estados de sala e desbloqueios alcançáveis, todos permitiram voltar à Nascente e alcançar o Santuário. A análise física encontrou caminhos entre os patamares de cada sala. Nenhum bloqueio permanente foi encontrado nesses testes.
- O salto curto chegou a 61,1 px, o mantido a 289,6 px e o dash terrestre percorreu 290,5 px. Também foram testados o dash aéreo no Abismo, o salto de parede, os três descansos, a morte, os atalhos e a recuperação de um registro truncado.
- A simulação usa 120 Hz e a apresentação tem meta de 60 FPS. O teste curto com SDL virtual marcou 59,95 FPS. Em Linux, a renderização de 1920 × 1080 teve p95 de até 9,20 ms por sala e pico de 30,98 ms no Santuário. Essa amostragem mede só o desenho de um quadro a cada 12, fora das transições. O pico superou o orçamento de 16,67 ms.
- O EXE foi aberto no Wine 10 com o mapa interno e com uma cópia externa. O PKG MOVE02601 passou pelas verificações de integridade e assinatura do pacote OpenOrbis. A instalação no console, o controle físico e o desempenho em Windows nativo e PS4 ainda precisam de teste nos aparelhos.

Para reproduzir na raiz, siga [Compilar e testar](../../README.md#compilar-e-testar). Use `bash tools/ruins-preview.sh bench` para medir o desenho e `bash tools/ruins-preview.sh` para gerar o vídeo.
