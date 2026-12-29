# Validação 01.41

A rota de teste atravessou os **19 estados**, registrou **290 amostras de apoio** com erro inferior a 0,001 px e comparou **168 passos de ataque** com igualdade de pixels. A mesma sequência de entradas passou duas vezes pela simulação com igualdade de posição, velocidade, câmera, vida, Lume, ponta da espada e contatos. Também passaram os testes existentes de movimento, combate, cura e progressão. O teste da região percorreu 29 transições direcionais, verificou 269 superfícies e recarregou saves legados.

O executável Windows abriu sob Wine, carregou um save anterior, respondeu ao teclado durante a movimentação e exibiu a pausa. O contador registrou 60 FPS na captura pontual em 1280 × 720. Os 29 recursos comprimidos do executável, o vídeo e as legendas foram conferidos com os originais. [Salto na Nascente](nascente-wine.jpg) · [Amostra de FPS](fps-wine.jpg)

## Desempenho na Nascente

Linux, C++14 com GCC `-O2`, 1920 × 1080, três lotes de 240 quadros. A tabela usa a mediana dos três lotes para cada métrica. Os tempos de desenho são de CPU e excluem a apresentação ao monitor.

| Métrica | 01.40 | 01.41 |
|---|---:|---:|
| Quadro em CPU, mediana | 10,914 ms | 11,167 ms |
| Quadro em CPU, percentil 95 | 12,117 ms | 13,312 ms |
| Passo de simulação, mediana | 2,854 µs | 3,796 µs |
| Pixels residentes do protagonista | 400.260 B | 453.120 B |

O atlas troca sete alocações permanentes de pixels por uma. A folga entre os recortes custa 52.860 B e o controlador ocupa 204 B. O custo mediano medido aumentou 0,253 ms por quadro completo e 0,942 µs por passo de atualização. O p95 do desenho ficou abaixo de 16,67 ms nesse ensaio. [Medições brutas](bench.txt)

## Pacotes e revisão visual

O OpenOrbis gerou o executável e o PKG passou 28 verificações estruturais. A extração confirmou a cópia do executável e dos recursos de movimento, terreno, personagens, região e cinematográfica. FPS, estabilidade e DualShock 4 no PS4 físico ainda exigem teste no console. A medição em Wine cobre teclado.

A prévia cobre o laboratório e a Nascente em 953 quadros gerados pelo jogo. O vídeo tem cerca de 16 segundos a 60 quadros/s e é silencioso. O apoio de mão na parede, o desenho das duas pernas e as dobras de tecido específicas de cura e derrota são itens do inventário artístico.
