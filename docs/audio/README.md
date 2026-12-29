# Travessia 01.46 · Som das ruínas

Música, ambiente, combate, movimento, diálogo, cinema e interface têm barramentos com volume independente. Os três controles existentes continuam aplicando os grupos Geral, Música e Efeitos. Para ajustes mais finos, use os valores lineares em [audio.cfg](../../audio.cfg). No Windows, o arquivo é opcional e fica ao lado do executável. No PS4, ele acompanha o pacote. As preferências existentes e os textos das cenas permanecem compatíveis.

Os perfis dos cinco biomas controlam a densidade do ambiente, a cor da música, o piso padrão e os parâmetros acústicos. Zonas internas podem sobrepor reverberação com transição nas bordas. Fontes distantes perdem volume, mudam de lado no estéreo e perdem agudos se o terreno bloquear a linha até o jogador. O posicionamento dos ambientes usa as âncoras da região e coordenadas de áudio separadas da geometria jogável.

A música usa o master estéreo original de 48 kHz. Cada bioma tem uma seleção de frases e um balanço entre a camada de graves e o detalhe estéreo. Salas do mesmo bioma compartilham o relógio. A exploração deixa pausas de música, enquanto o Guardião tem uma seleção própria, com a segunda fase abrindo as duas camadas. Cada entrada aceita uma faixa dedicada em `audio/trilhas` sem mudar a engine. A versão entregue usa arranjos do material original nesta função.

O mixer limita as vozes, prioriza ataques e falas, esvazia transientes substituídos gradualmente e mantém margem contra clipping. Os loops de ambiente são unidos antes da reprodução. Ambos os leitores de música usam buffers fixos e uma thread SDL para preencher os blocos. O callback lê PCM já disponível e não toca no sistema de arquivos em tempo real. O EXE mapeia a faixa diretamente no próprio arquivo. O PS4 lê a faixa do pacote conforme necessário.

## Capturas e builds

- [Executável Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.46-build/docs/audio/Travessia-146.exe)
- [PKG de teste OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.46-build/docs/audio/Travessia-146.pkg)
- [Vídeo com o som do jogo](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.46-build/docs/audio/som-travessia.mp4)
- [Inventário e produção de novos áudios](manifesto.md)

## Ferramentas usadas

O catálogo Awesome GameDev Agent Skills orientou a separação de barramentos, a atenuação da trilha sob as vozes e o controle de intensidade musical. O Sound produziu vento, brasas, uma dobra de tecido e uma gota. A edição usou FFmpeg, disponível no ambiente. O Audacity pode abrir os WAV originais de edição no mesmo formato do projeto. [Audio Design](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/audio-design/) · [Performance Optimization](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/performance-optimization/)

O ACE-Step foi avaliado como ferramenta de produção offline. O ambiente tinha FFmpeg e SDL2, mas não o modelo, seus pesos ou GPU dedicada. A engine aceita seus futuros masters no mesmo formato PCM. As falas ficam preparadas para gravação futura em língua própria. A escolha de vozes depende do roteiro e da pronúncia aprovados. [ACE-Step](https://github.com/ace-step/ACE-Step)

## Validação e limites

- O teste automatizado comprovou as emendas dos quatro loops, o pan, a atenuação por distância, a oclusão, as zonas de eco, o sincronismo dos passos e ataques, os volumes, a margem do limitador e a atenuação sob a voz. O fluxo de música rodou em tempo real com SDL dummy durante a troca de bioma, sem esvaziamento do buffer.
- Três passagens de 800 blocos de 512 amostras em Linux x86-64, fixadas no mesmo núcleo. A mediana ficou em **0,038 ms** antes e depois. As medianas dos p95 foram **0,053 → 0,055 ms**, com orçamento de **10,67 ms** por bloco. O cache de efeitos e ambientes ficou com **12.090.240 bytes**. O estado do sistema, incluindo os buffers da trilha e os efeitos sintetizados que já existiam, soma **982.936 bytes** no teste. Excluindo o vídeo e o restante do jogo, o PCM e o estado de áudio caíram de cerca de 23,9 para 12,5 MiB.
- Na captura de gameplay, a rota Nascente–Canal mediu **−31,2 LUFS** e pico de **−10,3 dBTP**. A luta do Guardião mediu **−23,3 LUFS** e **−7,3 dBTP**. A exploração foi mantida mais silenciosa que o encontro. O teste de saturação ficou em **28.753/32.768** por amostra.
- O EXE abriu um save existente no Wine, reproduziu movimento e ataque, entrou na pausa, reviu a abertura com as legendas existentes e voltou à tela anterior. A saída estéreo foi capturada pelo driver SDL disk. O teste de barramentos da interface passou. A navegação em Relíquias tem uma asserção preexistente no teste completo, reproduzida também na referência 01.45.
- OpenOrbis compilou o jogo e validou o PKG em **28 verificações**. O áudio do pacote, a configuração e a abertura extraída foram comparados com as fontes. A sessão não tinha acesso a escuta física em fones e caixas ou a um PS4 físico. A mixagem foi avaliada por sinais e captura estéreo. Latência e FPS no console permanecem em aberto.

A produção do pacote usa `python3 tools/audio-bank.py`. Para reproduzir os testes de áudio, compile `tools/spring_audio_test.cpp` com SDL2 e execute o binário na raiz. Use um argumento para o teste do worker em tempo real e `SDL_AUDIODRIVER=dummy` para um dispositivo virtual. A captura usa o mesmo renderizador de gameplay por meio de `tools/encounter_review.cpp`.
