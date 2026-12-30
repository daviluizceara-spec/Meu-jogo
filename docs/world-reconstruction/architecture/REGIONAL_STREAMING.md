# Travessia 01.50 · Streaming regional

A etapa 13.6.2A.2 usa o registro de salas da 01.49. O Graphify local indicou os caminhos de carregamento de `Game`, `Room`, `Gallery`, `Nascente` e `NpcArt`. A revisão em Ponytail Lite reaproveitou os bancos, os leitores e a temporização de travessia já existentes.

## Residência e troca de sala

- Protagonista, inimigos comuns, elementos compartilhados de cenário, fragmentos, efeitos e interface continuam residentes. A geração de `spring-props.bin` copia quatro recursos comuns do NAS2 para uso em toda a campanha.
- `RoomStream` mantém um conjunto ativo, um candidato e até um panorama anterior para retornos rápidos. O compartilhamento de referências evita decodificar o mesmo recurso enquanto ele estiver em um desses conjuntos. Os panoramas RUI2 são indexados por deslocamento. A Nascente, o Guardião e os retratos são expandidos quando necessários.
- A proximidade de uma passagem ou a solicitação explícita de viagem agenda a carga em um worker SDL. Ele só produz dados de CPU. A jogabilidade e o renderizador recebem os novos recursos na mesma passagem de simulação, no ponto opaco da transição existente. Saves e descobertas usam a sala de destino somente depois da admissão.
- Em caso de leitura inválida, falta de memória ou dois segundos de espera na fronteira, a jogabilidade volta à sala de origem pelo fade já existente. Uma carga pendente descartada pode terminar no worker, mas seu resultado é liberado. A admissão reserva memória para a sala ativa, o candidato e a decodificação, com teto de 176 MiB para o gerenciador. Essa reserva é uma estimativa conservadora dos bancos gerenciados. Texturas e buffers compartilhados, áudio, vídeo, a pilha do worker e o processo como um todo têm limites próprios.
- Uma sala LDtk pode definir o campo de texto `Panorama` com uma chave de até 96 caracteres alfanuméricos, pontos, hífens ou sublinhados. Salas podem compartilhar a chave em qualquer região. Forneça `assets/regions/<chave>.jpg` no empacotamento. O arquivo deve ter de 1920 × 1080 a 2600 × 1600 e até 4.000.000 bytes. Com o campo vazio, o perfil existente seleciona o panorama RUI2. O empacotador Windows incorpora o banco e os panoramas opcionais em formato de acesso direto. O PS4 lê esses arquivos de `/app0`.

## Desempenho medido

Benchmark de CPU no host Linux AMD EPYC 9V45, com SDL2, GCC otimizado e buffer de 1920 × 1080, usando 180 quadros por sala. O tempo de desenho exclui apresentação, sincronização do display e áudio. A medição de RSS inclui o processo inteiro.

| Métrica | 01.49 | 01.50 |
| --- | ---: | ---: |
| Inicialização do mapa e dos bancos residentes | 212,71 ms | 183,80 ms |
| Pico de RSS na sequência das dez salas | 172.892 KiB | 149.300 KiB |
| Seleção fria da Nascente, após a inicialização | já incluída | 74,41 ms |
| P95 de desenho da Nascente | 16,69 ms | 17,35 ms |
| P95 de desenho do Jardim | 29,18 ms | 16,20 ms |
| P95 de desenho do Coro | 30,24 ms | 24,00 ms |

O pico de RSS caiu 13,6%. A primeira Nascente passa a ser carregada sob demanda. Se as duas etapas forem somadas em série, mapa e primeira sala levaram 258,21 ms na 01.50. A comparação mede um percurso em software com variabilidade do host. O ganho confirmado é de residência e desacoplamento da leitura durante travessias. Ainda houve quadros acima de 16,67 ms. Foi usado o benchmark existente, sem dependência de Tracy.

## Validação

- Mundo isolado de 36 salas e três regiões. O teste percorreu 218 travessias, 18 entre regiões, com três voltas em cada direção. Exercitou cancelamento e pedidos concorrentes, deduplicação, repetição, carregamento frio e quente e preservação da sala de origem com panorama ausente, arquivo corrompido ou orçamento insuficiente.
- Nesse mundo, a carga fria teve P50 de 21,16 ms e P95 de 33,76 ms. A reutilização teve P95 de 0,001 ms. A travessia fria sem pré-carga esperou 31,56 ms no ponto opaco. O pico dos bancos regionais foi de 22,97 MiB. A RSS na volta ao início foi de 126,77 MiB nas três voltas, arredondada a duas casas. O desenho medido em 665 quadros teve P50 de 9,07 ms e P95 de 14,67 ms.
- Campanha original. As 20 capturas JPEG de comparação, uma vista de jogo e uma vista completa por sala, coincidiram byte a byte com a 01.49. Foram verificadas 29 direções autorizadas e 9 bloqueios, com saltos, quedas e dash. Os testes de registro, saves, interface com controle SDL virtual e os quatro NPCs também passaram. O teste histórico de calcário falha no mesmo limite de cobertura da borda (`first <= 5`) na 01.49 e na 01.50.
- Windows. Executável portátil compilado e inspecionado como PE32+ x86-64. Em um teste inicial sem janela no Wine, o processo ficou ativo até o limite de nove segundos. A execução no Windows nativo está pendente.
- PS4. O OpenOrbis compilou e vinculou o jogo. O `pkg_validate` aprovou 28 verificações e os 41 arquivos de entrada do pacote coincidiram byte a byte com a extração. Instalação, execução e desempenho no console físico estão pendentes.

### Reproduzir no host

Com os bancos de desenvolvimento já preparados e SDL2 disponível, a partir da raiz do repositório:

```sh
fixture=$(mktemp -d)
python3 tools/world_fixture.py "$fixture" --streaming
c++ -std=c++14 -O3 tools/regional_streaming_test.cpp $(sdl2-config --cflags --libs) -o "$fixture/stream"
(cd "$fixture" && ./stream "$fixture")
c++ -std=c++14 -O3 tools/design_bench.cpp $(sdl2-config --cflags --libs) -o "$fixture/bench"
"$fixture/bench"
```

A fixture usa ligações simbólicas para os bancos existentes e copia um panorama para exercitar o campo LDtk. Os saves de teste ficam no diretório temporário.

## Builds

- [Windows x64 · Travessia-150.exe](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.50-build/docs/world-reconstruction/architecture/Travessia-150.exe) · SHA-256 `d3899e4b30ef5d692df8d14147cd3d2617e5ee0bc4093cce9c2cd1bf75f62487`
- [PS4 OpenOrbis · Travessia-150.pkg](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.50-build/docs/world-reconstruction/architecture/Travessia-150.pkg) · SHA-256 `2303ee816ff85ee62de9003b43c3ef4c646026662d1e8cc018b67aa9c3ad6228`
