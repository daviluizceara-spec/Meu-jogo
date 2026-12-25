# Meu-jogo

## Protagonista em repouso

A etapa atual cobre apenas o ciclo de 2,5 segundos. O PS4 usa 150 quadros. A instalação, a exibição do contador e a estabilidade a 60 FPS ainda dependem de teste no console.

- [Comparação em vídeo](docs/comparar.mp4)
- [Avaliação de tecnologias e compatibilidade](docs/Tecnologias.md)
- [Medições iniciais e critérios](docs/Metricas.md)
- [Teste de regressão em Linux](docs/teste-linux.txt)
- [Validação do pacote](docs/pkg-check.txt) e [SHA-256](docs/PS4.sha256)

O commit `6e2bb16` preserva a implementação original. O desenho aprovado e o gerador permanecem em tools. Os arquivos intermediários são gerados localmente.

### Preparação no Linux

Use GCC com C++17, libpng 1.6 e SDL2 de desenvolvimento. Gere os PNGs somente na primeira execução ou após alterar o desenho ou o ciclo.

```sh
mkdir -p build assets/idle
g++ -O3 -std=c++17 tools/bake.cpp -lpng -o build/bake
build/bake tools/approved.png assets/idle 0 149
```

Após alterar os PNGs ou o formato dos dados, atualize os três arquivos de reprodução.

```sh
gcc -O3 -c third_party/lz4.c -o build/lz4.o
gcc -O3 -c third_party/lz4hc.c -o build/lz4hc.o
g++ -O3 -std=c++14 tools/pack.cpp build/lz4.o build/lz4hc.o -lSDL2 -o build/pack
build/pack assets/idle
```

### Testes

Para conferir pés, recorte e continuidade após alterar a arte, compile tools/check.cpp com C++17 e libpng. Para comparar as três variantes com o renderizador original, execute na raiz do projeto

```sh
g++ -O3 -std=c++14 tools/test.cpp build/lz4.o -lSDL2 -o build/test
SDL_VIDEODRIVER=dummy build/test
```

O teste confere as cores da tela em cada uma das 450 apresentações. Os tempos variam com o cache e a carga do computador. Não compile os testes com NDEBUG.

### Execução
#### PS4

O pacote de teste OpenOrbis usa o título IDLE02601, versão 01.00. Destina-se a um PS4 que aceite homebrew OpenOrbis. O pacote inclui somente a variante de 150 quadros. O contador começa ligado e um botão do controle alterna a exibição se o SDL2 detectar o controle na abertura. A primeira leitura completa aparece após um segundo e indica apresentações por segundo. O teste em hardware permanece pendente.

Para a avaliação, observe a estabilidade após alguns ciclos, o apoio dos pés e o movimento do manto quando a respiração recomeça. Verifique se o contador permanece próximo a 60 com a sobreposição ligada.

#### Windows

Depois da compilação, copie SDL2.dll da distribuição de desenvolvimento para junto de idle.exe e execute testar.cmd. F3 alterna o contador e Esc encerra. Na linha de comando, use idle.exe 30, idle.exe 60 ou idle.exe 150 e acrescente --fps para iniciar com o contador. O programa usa uma textura dinâmica ARGB8888 quando o SDL2 permite aceleração. Se o renderizador estiver indisponível, usa a superfície da janela. A tela de teste continua com 1920 × 1080.

#### Reconstrução

Use versões de 64 bits. Para recompilar no Windows com LLVM-MinGW e SDL2_DIR apontando para a pasta x86_64-w64-mingw32 da SDL2 2.32.4, execute

```bat
x86_64-w64-mingw32-clang++ -std=c++14 -O2 -static -I"%SDL2_DIR%\include" main.cpp -x c++ third_party/lz4.c -x none "%SDL2_DIR%\lib\libSDL2.dll.a" -o idle.exe
```

Para PS4 no Linux, defina OO_PS4_TOOLCHAIN como o diretório absoluto PS4Toolchain do OpenOrbis v0.5.4. Execute make com clang++ e ld.lld. Para gerar o PKG execute bash package.sh. O PkgTool.Core desta versão depende de libssl 1.1 e o script define o modo de globalização invariável.
