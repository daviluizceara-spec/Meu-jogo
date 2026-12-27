# Travessia 01.16 · Áudio da Nascente

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/audio-nascente/Travessia-116.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/audio-nascente/Travessia-116.pkg) · [Prévia estéreo de 56 s](Nascente-116.mp4) · [Testes](testes.txt) · [SHA-256](SHA256SUMS)

**No PC, basta abrir o EXE em uma pasta local vazia.** A build contém os 15 WAVs, o mapa e a arte. O progresso anterior continua válido. Volte à Nascente para ouvir a nova mixagem. Use fones de ouvido ou caixas estéreo.

## Percurso de escuta

- **0–7 s** · Compare os passos iniciais no calcário com o deque de madeira. O descanso aciona o som uma vez e reduz a música.
- **7–18 s** · A fonte de água passa da direita para a esquerda na travessia da concha.
- **18–36 s** · A música ganha presença após a introdução suave do próprio arquivo. Na descida, o som dos pés muda para xisto molhado e o dreno fica mais próximo.
- **37–56 s** · Um segundo salvamento de teste mostra o guincho liberado, a coleta da pluma e o retorno.

O vídeo conserva as imagens do percurso de 01.15. O jogo executou novamente o mesmo roteiro e produziu 800 amostras estéreo por quadro, totalizando 2.695.200 em 3.369 quadros. A prévia contém apenas a nova saída de áudio. O teste separado do EXE no Wine capturou a saída real do SDL durante ataques e movimentação.

## Integração

[15 originais](../../audio/nascente/) em PCM16 estéreo a 48 kHz, conferidos byte a byte. O [mixer](../../spring_audio.h) lê os WAVs antes de iniciar o dispositivo. A rotina de áudio usa até 16 vozes de efeitos e três faixas independentes. O laboratório mantém o volume geral. Os ganhos de música, caverna, água, passos, combate e objetos podem ser ajustados separadamente no código em `SpringAudio::Levels`.

A posição do protagonista orienta a intensidade e a distribuição estéreo da água junto à concha, ao dreno e ao reservatório. Os passos usam o início do apoio de cada pé. A aterrissagem usa a força registrada pela física, com um toque da superfície. O ataque acompanha o quarto instante da simulação do golpe. O mapa aprovado não tem criaturas na Nascente. Os dois efeitos correspondentes foram ligados aos eventos de criatura e testados com sinais simulados.

A água tem sobreposição de 60 ms e a caverna de 120 ms na emenda. A faixa musical toca no ritmo original, deixa a cauda decair e descansa por 18 s. Longe das fontes, o ambiente também recua por alguns segundos. Acentos de descanso e coleta abrem espaço na trilha. Caudas de passos são mais curtas na reprodução para evitar acúmulo.

## Evidência

- A passagem de 56,15 s em PCM teve volume integrado de −32,5 LUFS e pico verdadeiro de −9,0 dBTP no volume padrão. O teste de 86 s cobriu a emenda musical, quatro voltas da água, duas da caverna e uma pausa com 2,50 s de silêncio no ponto seco.
- Os 26 recursos do EXE foram conferidos com os arquivos locais. A execução sob Wine capturou 15,16 s de áudio estéreo. O pacote 01.16 para PS4 com suporte a homebrew passou nas 28 verificações do PkgTool. A execução em Windows nativo e PS4 físico segue pendente.
- O LDtk, as colisões, a progressão e as outras salas foram preservados. Não há cenas nem narrativa novas.

### Reproduzir os testes

Na raiz com as [dependências do projeto](../../README.md), o último comando grava o percurso em `build/nas/spring.pcm`. Ele usa dois slots exclusivos de teste em `build/nas/saves`.

```sh
bash tools/build-rig.sh
bash tools/test-advanced.sh
mkdir -p build/nas/saves
g++ -std=c++14 -O3 tools/calcario_test.cpp -lSDL2 -o build/nas/test
build/nas/test --audio
```
