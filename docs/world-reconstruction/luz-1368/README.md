# Ruínas do Silêncio · Luz e profundidade 13.6.8

**Build 01.53**, baseada no piloto artístico 01.52.

- **Nascente Mineral.** Azul frio no fundo, lâmpadas quentes como referência local e reflexos curtos no Canal e na Nascente. [Nascente e Canal](mineral.jpg)
- **Abismo de Xisto.** Sombras violetas e luz concentrada nos cristais da travessia superior e da ponte interna. [Abismo](xisto.jpg)
- **Jardim de Raízes.** Luz filtrada em verde e esporos espaçados sob a folhagem. [Jardim](raizes.jpg)
- **Arquitetura dos Ecos.** Fontes âmbar junto aos castiçais e feixes suaves na nave do Coro. [Coro](ecos.jpg)
- **Santuário Cerimonial.** Carmim nas sombras da Vigília e do Santuário, com marfim na luz dos vitrais e das pedras claras. [Vigília e Santuário](cerimonial.jpg)

A grade de luz guarda sombras, feixes e luzes fixas nas coordenadas da sala. A lâmpada móvel, o brilho do protagonista e a luz do chefe seguem atualizados durante o jogo. A névoa tinge os recortes afastados conforme o parallax e varia com profundidade e altura. O bloom continua restrito aos emissores localizados. Os reflexos usam somente as áreas de água definidas na configuração. A gradação entra na mesma composição final do cenário.

O pool nativo conserva o espaço reservado ao combate e reduz a frequência de névoa, respingos e partículas de emissores ambientais. Effekseer exige um backend gráfico compatível com sua renderização, enquanto Travessia compõe em superfícies SDL2 na CPU. O contador do teste usa o cronômetro existente. Tracy estava indisponível.

## Medição e validação

P95 do desenho por quadro, em ms, no Linux AMD EPYC 9V45. O ensaio alternou 01.52 e 01.53 no mesmo núcleo, com sete câmeras, 120 quadros por cena, resolução interna de 1920 × 1080 e deslocamentos idênticos. Inclui composição e desenho de personagens, com a apresentação à tela fora da amostra.

| Cena | 01.52 equilibrado | 01.53 equilibrado | 01.52 reduzido | 01.53 reduzido |
| --- | ---: | ---: | ---: | ---: |
| Nascente | 20,41 | 19,72 | 11,49 | 10,95 |
| Canal | 11,77 | 11,32 | 8,29 | 6,56 |
| Abismo | 8,91 | 9,59 | 6,31 | 6,80 |
| Jardim | 20,89 | 18,89 | 12,86 | 14,02 |
| Coro | 15,55 | 15,89 | 13,04 | 12,13 |
| Vigília | 11,14 | 11,63 | 8,63 | 8,94 |
| Santuário | 12,80 | 11,65 | 6,94 | 8,12 |

Canal, Abismo e Coro ficaram abaixo de 16,67 ms no P95 equilibrado. Nascente e Jardim passaram desse orçamento. O perfil reduzido da 01.53 teve P95 máximo de 14,02 ms, com um quadro de 17,36 ms no Jardim. O ensaio mede a CPU do host e o modo reduzido do motor. O desempenho em Windows nativo e no PS4 físico aguarda medição. O primeiro quadro por sala da 01.53 no modo equilibrado variou de 16,30 a 96,54 ms, incluindo a preparação dos recursos da cena.

Os testes isolaram sombras, penumbra, oclusão, feixes, névoa, bloom, reflexos, gradação e níveis de qualidade. Também passaram o descarte de luz fora da câmera, a animação dos reflexos, a saída em sala seca e as duas rotas de progressão até o Santuário em saves novos. O LDtk, progressão, combate e UI coincidem com a 01.52. O PKG passou nas 28 verificações do OpenOrbis. A comparação da extração confirmou o executável, a galeria, o terreno da Nascente e a abertura.

O ensaio usa [depth_bench.cpp](../../../tools/depth_bench.cpp). O ambiente `TRAV_LIGHT_QUALITY=1` seleciona o perfil reduzido. Um diretório como primeiro argumento grava as sete capturas do perfil selecionado.

## Descarregar

[Windows x64 portátil (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.53-luz-windows/docs/world-reconstruction/luz-1368/Travessia-153-luz.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.53-luz-ps4/docs/world-reconstruction/luz-1368/Travessia-153-luz.pkg)
