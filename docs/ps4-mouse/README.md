# Travessia 01.43 · PS4 e mouse no PC

## PS4

A apresentação em 1920 × 1080 agora usa três superfícies VideoOut com no máximo uma apresentação pendente. O jogo converte o quadro diretamente no próximo buffer enquanto a TV conclui o anterior. O caminho SDL permanece disponível se o VideoOut direto recusar a inicialização ou uma apresentação.

A composição de transparências da Nascente passa a processar quatro pixels por operação SSE2. A resolução, os assets e o perfil gráfico do console são os da 01.42. O contador continua disponível em **Options**. Seus campos separam simulação e áudio em **CPU**, renderização em **Cena**, e conversão e espera por apresentação em **TV**. O primeiro resumo após a entrada na sala fica em `/data/Travessia-143.log`.

| Cena com perfil PS4 | Mediana 01.42 | Mediana 01.43 |
|---|---:|---:|
| Nascente | 8,88 ms | 8,49 ms |
| Canal | 8,30 ms | 8,32 ms |
| Coro | 9,69 ms | 9,42 ms |

Teste de desenho em CPU no Linux, usando o perfil gráfico do PS4 e sem contar a apresentação. Os hashes coincidiram em **1.620 quadros** a 1080p, somando três ensaios com o perfil do console e o perfil completo. A conversão de pixels também coincidiu com a referência SDL. O PKG passou por 28 verificações do OpenOrbis, com conferência do executável, abertura e assets extraídos. O desempenho do novo caminho na TV e a confirmação sobre os 15 FPS ainda dependem de teste no PS4 físico.

## PC

Passe o ponteiro para selecionar. Clique esquerdo confirma e botão direito volta. Arraste as barras para ajustar o volume. No mapa, a roda muda o zoom e o arraste desloca a vista. Teclado e controle continuam disponíveis.

O teste automatizado cobre cliques em áreas com barras pretas, escala de tela, opções bloqueadas, ativação na mesma linha, volume, mapa e relíquias. O executável Windows foi usado sob Wine com mouse no menu principal, opções, carga de save, pausa e retorno à partida. [Ajuste de volume](volume.jpg) · [Zoom e arraste do mapa](atlas-drag.jpg)
