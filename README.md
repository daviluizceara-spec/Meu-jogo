# Meu jogo · Travessia

Sala de teste do protagonista. [Prévia da movimentação](docs/movimento/travessia.mp4) · [Histórico do idle](IDLE.md)

| Ação | DualShock 4 | Teclado |
| --- | --- | --- |
| Caminhar | Inclinar parcialmente o analógico esquerdo | Shift e A/D ou setas |
| Correr | Inclinação total ou direcional | A/D ou setas |
| Saltar | Cruz (×) | Espaço |
| Alternar contador de FPS | Options | F3 |

Solte cedo para encurtar o salto. Esc fecha a versão de computador. No PS4 a leitura usa scePad. No computador usa SDL GameController. O deslocamento usa aceleração, frenagem e mudança de sentido com física a 120 Hz e meta de apresentação a 60 Hz. A janela após sair da borda é de 12 passos (100 ms). O comando de salto fica guardado por 14 passos (cerca de 117 ms). As plataformas suspensas permitem a passagem por baixo. Os blocos e as extremidades são sólidos. A colisão usa o corpo, sem incluir manto, chifres ou espada.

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
SDL_VIDEODRIVER=dummy build/controller
bash tools/preview.sh
```

O teste de controle virtual requer SDL 2.0.14 ou superior. A prévia usa entradas programadas no mesmo simulador e renderizador. O vídeo tem 750 imagens a 60 FPS, com saída reduzida de 1920 × 1080 para 1280 × 720.

Para Windows x64, depois de gerar assets/motion.bin, defina SDL2_DIR com o diretório x86_64-w64-mingw32 do SDL2 2.32.4 MinGW e use LLVM-MinGW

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
