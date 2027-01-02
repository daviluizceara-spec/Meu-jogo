# Travessia 01.70 · Animações 1.12.1

O protagonista volta a usar o rig existente em todos os estados. A interpolação monotônica mantém a pose de saída, o apoio segue o passo físico e o manto e a fita respondem ao golpe com atraso. A arma e o braço continuam seguindo a trajetória do combate. O balanço da corda mantém sua solução de mão, tensão e IK. Os seis habitantes conservam corpos e retratos da campanha com deformação fracionária do tecido e a base fixa.

## Seleção de poses

| Grupo | Uso no jogo |
|---|---|
| Casco, Saltador e Esporídeo | Repouso, deslocamento, dano e derrota do pacote. Ataques ficam com as poses originais para conservar a leitura de preparação, contato e recuperação. |
| Vigia de Pedra | Os mesmos quatro estados e o ataque, amostrado separadamente sobre preparação, atividade e recuperação do relógio existente. O desenho do Vigia aponta para o lado do golpe. |
| Guardião | Repouso, caminhada e dano nas duas fases, com pivô fixo no chão. A entrada, a transição, os ataques e a derrota usam os clips originais. A implementação atual do chefe usa sprites completos. |
| Fauna e despertar | Lagarto, ave e mariposa do prólogo, mariposa da campanha e despertar no fallback em tempo real. A abertura em vídeo conserva o arquivo anterior. |

O importador verificou os 52 PNGs de referência e preparou **31 dos 87 clips** com alfa premultiplicado e pivôs individuais. Os restantes ficam como referência. Isso inclui os atlases de herói e NPC, que duplicariam a animação contínua aplicada no motor, as variantes sem estado correspondente e os movimentos cujo recorte não é usado para sincronizar o contato. O pacote de inimigos ocupa 18,79 MiB decodificado, o de fauna e despertar ocupa 4,24 MiB e o do Guardião ocupa 14,58 MiB durante sua residência na arena. Nenhum atlas é decodificado durante o desenho.

## Evidências

- [Capturas de encontros e chefe](capturas.jpg) e [captura do Windows em Wine](limiar.jpg).
- [Resultados dos testes](testes.txt). O replay comparou posição, velocidade, câmera, estados, pontos da lâmina, contatos, dano e congelamento quadro a quadro. Exercitou os 22 estados do herói, 257 ticks com ataque e 297 apoios. Os testes de combate direcional, corda, três espécies, Vigia, seis conversas e Guardião nas duas fases passaram separadamente. A prévia combina trechos instrumentados desenhados pelo jogo.
- Na mesma rota do prólogo, o desenho CPU no Linux passou de p50/p95 **3,35/4,41 ms** na 01.69 para **4,65/5,49 ms** na 01.70. Foram 447 e 431 quadros medidos, respectivamente. A medição exclui apresentação e sincronização com a tela.
- A build Windows abriu e executou o salto no prólogo via Wine. O PKG OpenOrbis passou na verificação estrutural. Fluidez e desempenho no PS4 físico continuam pendentes de avaliação.

Para regenerar os três bancos, execute `python3 tools/animation-pack.py /caminho/para/pacote-extraido` com Pillow disponível.
