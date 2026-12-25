# Meu jogo · Travessia

Sala de teste do protagonista. [Prévia atual 01.03](docs/combate/103/combate-103.mp4) · [Combate 01.02 com som e câmera lenta](docs/combate/combate.mp4) · [Prévia da movimentação](docs/movimento/travessia.mp4) · [Histórico do idle](IDLE.md)

| Ação | DualShock 4 | Teclado |
| --- | --- | --- |
| Caminhar | Inclinar parcialmente o analógico esquerdo | Shift e A/D ou setas |
| Correr | Inclinação total ou direcional | A/D ou setas |
| Saltar | Cruz (×) | Espaço |
| Corte horizontal | Quadrado | J |
| Corte ascendente ou descendente | Cima ou baixo + Quadrado | W ou S + J ou setas verticais + J |
| Alternar áreas de colisão | L1 | F2 |
| Abrir e fechar o laboratório | Triângulo | F1 |
| Alternar contador de FPS | Options | F3 |

Solte cedo para encurtar o salto. Esc fecha a versão de computador. No PS4 a leitura usa scePad. No computador usa SDL GameController. O deslocamento usa aceleração, frenagem e mudança de sentido com física a 120 Hz e meta de apresentação a 60 Hz. A janela após sair da borda é de 12 passos (100 ms). O comando de salto fica guardado por 14 passos (cerca de 117 ms). As plataformas suspensas permitem a passagem por baixo. Os blocos e as extremidades são sólidos. A colisão usa o corpo, sem incluir manto, chifres ou espada.

## Enquadramento e combate 01.03

[Vídeo em 1080p60](docs/combate/103/combate-103.mp4) · [Testes](docs/combate/103/testes.txt) · [Validação do pacote](docs/combate/103/validacao.txt)

A câmera usa escala constante de dois terços. A silhueta em repouso passou de 304 para 203 pixels de altura. A arte original permanece na resolução aprovada, com quatro amostras filtradas por pixel. A interface conserva o tamanho anterior.

Cada golpe combina a transferência de peso com a flexão dos joelhos, o giro da máscara e a reação defasada do tecido. A direção do brilho acompanha o ângulo efetivo do braço. A prévia mostra a mesma sequência de comandos da 01.02 em tempo real, sem ampliações. O teste local usa vídeo, áudio e controle virtuais. A execução no PS4 e no Windows ainda requer avaliação física.

## Combate 01.02

As três direções funcionam no chão e no ar. No salto, o corte descendente aponta para baixo e termina em um corte baixo ao se aproximar do chão. O golpe preserva a direção inicial da espada enquanto a física de deslocamento continua. Cada acionamento permite um contato por alvo. A lâmina usa a mesma articulação para o desenho e a colisão, com quatro amostras por passo ativo. Os contornos dos rastros são curvas de Bézier desenhadas manualmente e animadas pelo ângulo do braço. O som de corte muda de altura conforme a direção. O toque metálico, o brilho e as partículas dependem do contato.

Com o laboratório aberto, use cima e baixo para selecionar uma linha e esquerda e direita para ajustar. O painel reserva o direcional para os ajustes e permite testar o corte horizontal. As alterações valem para a sessão. O indicador azul marca o corpo, o dourado marca os alvos e o vermelho mostra a lâmina nos instantes ativos.

| Parâmetro | Inicial | Intervalo |
| --- | --- | --- |
| Pausa no impacto | 5 passos, cerca de 42 ms | 0 a 100 ms |
| Tremor da câmera | 5 px | 0 a 12 px |
| Raio de contato da lâmina | 12 px | 0 a 25 px |
| Volume | 75% | 0 a 100% |

A [prévia](docs/combate/combate.mp4) usa o renderizador e o mixer do jogo com comandos programados. São 12,3 s em velocidade normal e três detalhes a um terço da velocidade. O [registro da simulação](docs/combate/roteiro.log) indica o quadro a partir de zero e usa os códigos 1 para horizontal, 2 para cima, 4 para baixo e 8 para impacto. Nove golpes produziram sete contatos nos quatro alvos.

[Resultados dos testes](docs/combate/testes.txt) · [Validação e extração do PKG](docs/combate/validacao.txt) · [SHA-256](docs/combate/arquivos.sha256)

O teste de apresentação mediu 59,99 FPS no Linux com vídeo e áudio virtuais durante cerca de três segundos. Windows x64 e PS4 foram compilados. Latência do som, controle físico e desempenho no console aguardam validação no hardware. O PKG usa o mesmo título MOVE02601 da sala de movimentação.

## Arte e memória

O desenho em tools/approved.png é a única fonte artística do protagonista. O gerador reutiliza os recortes do idle. Sete peças com alfa pré-multiplicado ocupam 400.372 bytes no arquivo. Uma perna serve aos dois lados, com tons e fases diferentes. Os pés seguem a distância percorrida e a articulação do joelho é calculada a cada pose. O tronco acompanha o impulso e a aterrissagem. A máscara permanece rígida. Duas respostas amortecidas movimentam as camadas do tecido.

A sala usa repouso articulado para misturar poses sem carregar os antigos 150 quadros. O resultado em repouso pode diferir em detalhes da sequência anterior. O arquivo da animação exclui memória da sala, superfícies de vídeo e código. O cenário pré-calculado ocupa cerca de 15,3 MiB e a superfície de desenho cerca de 7,9 MiB.

## Compilar e testar

No Linux x64 com GCC, libpng, SDL2 de desenvolvimento e FFmpeg, execute na raiz

```sh
bash tools/build-rig.sh
g++ -O2 -fsanitize=undefined tools/motion_test.cpp -o build/physics
build/physics
g++ -O3 -std=c++14 tools/pose_test.cpp -o build/poses
build/poses
g++ -O3 -std=c++14 tools/controller_test.cpp -lSDL2 -o build/controller
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/controller
g++ -O3 -std=c++14 -fsanitize=undefined -fno-sanitize-recover=all tools/combat_test.cpp -lSDL2 -o build/combat_test
build/combat_test
g++ -std=c++14 -O2 -fsanitize=address,undefined -fno-sanitize-recover=all tools/framing_test.cpp -o build/framing
build/framing
bash tools/combat-preview.sh
bash tools/preview.sh
```

O teste de controle virtual requer SDL 2.0.14 ou superior. A prévia de movimentação usa entradas programadas no mesmo simulador e renderizador. O vídeo tem 750 imagens a 60 FPS, com saída reduzida de 1920 × 1080 para 1280 × 720.

Mantenha a pasta audio com os dois arquivos PCM mono de 48 kHz junto ao executável. Para Windows x64, depois de gerar assets/motion.bin, defina SDL2_DIR com o diretório x86_64-w64-mingw32 do SDL2 2.32.4 MinGW e use LLVM-MinGW

```bat
x86_64-w64-mingw32-clang++ -std=c++14 -O2 -static -I"%SDL2_DIR%\include" main.cpp "%SDL2_DIR%\lib\libSDL2.dll.a" -o travessia.exe
copy "%SDL2_DIR%\bin\SDL2.dll" .
testar.cmd
```

Para PS4, defina OO_PS4_TOOLCHAIN com o caminho absoluto do PS4Toolchain v0.5.4 no Linux. Após gerar assets/motion.bin, execute make com clang++ e ld.lld, seguido de bash package.sh. O PkgTool.Core usado depende de libssl 1.1. O título MOVE02601 é separado do idle. O pacote requer um console compatível com homebrew OpenOrbis.

## Evidências

- [Física e colisões](docs/movimento/fisica.txt) e [trajetória programada](docs/movimento/demo.log).
- [Controle virtual e cadência local](docs/movimento/realtime.log). A medição cobre cerca de três segundos no Linux sem saída física.
- [Validação do PKG](docs/movimento/validation.txt) e [SHA-256](docs/movimento/arquivos.sha256). O executável e as peças extraídos coincidiram byte a byte com os originais.
- Windows e PS4 foram compilados. A instalação, a resposta do DualShock 4 real e a cadência no console aguardam teste físico.

## Revisão 01.01

[Corrida e salto em câmera lenta](docs/movimento/detalhe.mp4) · [Trajeto completo](docs/movimento/travessia.mp4)

O pé em apoio fica fixo no mundo. A inclinação do tronco acompanha a aceleração, e duas respostas amortecidas controlam a faixa e as dobras do manto. A velocidade vertical define as poses de subida, ápice e queda. A preparação da aterrissagem considera a superfície alcançável nos próximos 105 ms. A compressão e a recuperação variam com o impacto. A poeira aparece no contato das passadas rápidas e nas aterrissagens, com até 48 partículas reutilizadas. A câmera filtra a antecipação horizontal e limita a previsão vertical à plataforma de chegada.

Na rota programada, tools/pose_test.cpp verificou 24 apoios e 370 pares de amostras consecutivas em contato, com deslocamento máximo de 0,00000 px no ponto de apoio. Nos 750 quadros, nenhuma região desconectada da silhueta excedeu oito pixels. A maior variação entre deslocamentos consecutivos da câmera foi 1,30 px por quadro. Esses testes cobrem a rota da prévia e complementam a avaliação visual.
