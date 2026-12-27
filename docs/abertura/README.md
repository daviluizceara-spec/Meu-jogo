# Travessia 01.17 · Abertura

[Baixar o executável Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/abertura/Travessia-117.exe) · 59.735.040 bytes. Basta o EXE. É possível manter os saves. Para testar com o mapa original embutido, abra em uma pasta sem LDtk externo.

| Ação | Teclado | DualShock 4 previsto |
|---|---|---|
| Pausar ou continuar | P | Touchpad |
| Rever a abertura na pausa | Espaço | Cruz |
| Pular durante a abertura | Segurar Espaço por 0,8 s | Segurar Cruz |
| Legendas na pausa ou no vídeo | L | Triângulo |

As legendas iniciam ligadas e a opção vale até sair do aplicativo. O jogo inicia a abertura quando não há registro válido nos dois slots. Sair antes de salvar no primeiro descanso inicia outra partida nova na próxima execução. A revisão pelo menu congela a partida e retorna à sala de origem.

## Avaliação

- O arquivo enviado foi renomeado sem transcodificação. SHA-256 do MP4 `ef1e1622c5cb15ed56597751e159e3f243a773a837003397f4eb19e9ee410a2b`. Localizado integralmente no EXE no deslocamento 33796081. SHA-256 do EXE `c3676140908210b54db600cd1014a9b65cb69dc6926e4a2daed022682ef78be3`.
- [Registros](testes.txt) da execução Windows x64 pelo Wine 10 com Xvfb, SDL disk e saída virtual. O vídeo apresentou 842/842 quadros, 35,10 s no relógio de áudio e 35,47 s de tempo externo. Nenhum esvaziamento do buffer. Pico RSS observado do processo de 246,6 MiB, incluindo a região. O [contador na Nascente](after.png) marcou 60 FPS em repouso. Não é uma garantia de desempenho em todas as máquinas.
- O teste de áudio compara janelas estéreo de um segundo com a faixa extraída via FFmpeg em PCM S16LE. As colunas após as três reproduções são segundo, deslocamento em amostras na gravação, correlação e erro máximo em unidades PCM. Inclui cerca de 80 ms de silêncio antes do início do vídeo na captura. Variação de uma amostra entre as janelas. Não mede latência de alto-falantes físicos.
- Legendas marcadas por escuta, com fade antes do ataque vocal e margem de leitura. [Aethor](first.png) 2,02–5,23 s, [Lumea](second.png) 6,10–9,30 s e [Ne narei](third.png) 19,75–21,86 s. Máscaras independentes em DejaVu Serif, regeneráveis com Pillow e `python3 tools/legendas.py`.
- Testados início sem save, toque curto, botão mantido, pausa, alternância, replay e [save válido no Átrio](save.png) sem abertura automática. SHA-256 do save inalterado após replay. Exercitados controle virtual SDL, áudio regional, 278 superfícies, 32.960 estados e recuperação de registro truncado.
- OpenOrbis com Clang 19 e LLD passou por compilação e verificação de ligação com saída descartada, incluindo SDL2 e as três bibliotecas de mídia. Nenhum PKG gerado. Faltam instalação, inicialização, desempenho H.264 por software, DS4 físico, sincronismo e transição em console. A falha de inicialização relatada anteriormente continua sem reprodução em hardware. Também falta teste em Windows nativo.

## Reprodução da compilação

O decodificador FFmpeg 7.1.1 é LGPL 2.1 ou posterior. Consulte [licença](../../video/COPYING.LGPLv2.1) e [fonte exata](https://ffmpeg.org/releases/ffmpeg-7.1.1.tar.xz) com SHA-256 `733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1`. Somente MOV, H.264 e AAC, sem rede. Para substituir as bibliotecas e religar o jogo com o código deste repositório, use o diretório extraído como FF_SRC. Prepare os assets usuais do projeto. Com LLVM-MinGW, SDL2 2.32.4 e as ferramentas LLVM no PATH, execute na raiz.

```sh
export FF_SRC=/caminho/ffmpeg-7.1.1
export SDL2_DIR=/caminho/SDL2-2.32.4/x86_64-w64-mingw32
mkdir -p build/ffmpeg/windows
(cd build/ffmpeg/windows && bash ../../../tools/ffmpeg.sh windows)
bash tools/windows.sh
```

Para OpenOrbis defina OO_PS4_TOOLCHAIN e CC para o Clang com suporte FreeBSD. Use o mesmo processo com ps4 no lugar de windows para compilar as bibliotecas e o Makefile para verificar a ligação. FFMPEG_DIR permite apontar para outro prefixo install. Para os testes Linux com main.cpp, instale os cabeçalhos FFmpeg 7.1 e indique CXXFLAGS e FFMPEG_LIBS se necessário.

O Windows mapeia a seção de dados do executável sob demanda. No PS4 o empacotamento referencia /app0/video/Abertura_final.mp4. Cada faixa lê blocos de 64 KiB. A fila de som tem 0,5 s e o vídeo usa o PTS com o relógio de amostras. A conversão preserva a resolução 1920×1080 e BT.709. A Nascente é preparada em thread separada, com fallback síncrono. O ponto Start do LDtk foi preservado. A dissolução aproxima enquadramentos distintos, com o protagonista à esquerda voltado para a direita. Use TRAVESSIA_TRACE=1 para registrar abertura.log em uma pasta gravável.
