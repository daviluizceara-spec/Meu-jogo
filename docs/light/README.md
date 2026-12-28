# Travessia 01.28 · Iluminação 2D

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.28/docs/light/Travessia-128.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.28/docs/light/Travessia-128.pkg) · [SHA-256](SHA256.txt)

No Windows, o EXE já inclui as configurações e os recursos. Para ajustar a luz, baixe [lighting.cfg](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.28/lighting.cfg), mantenha o nome, coloque ao lado do EXE e reinicie o jogo. Para restaurar os padrões, retire o arquivo da pasta. O PKG usa a cópia incorporada na compilação.

## Comparação visual

| Sem o novo sistema | Com iluminação equilibrada |
|---|---|
| ![Nascente original](off-0.jpg) | ![Lanterna, arcos e fonte](new-0.jpg) |
| ![Câmara inferior original](off-1.jpg) | ![Braseiro e água](new-1.jpg) |
| ![Coro original](off-4.jpg) | ![Coro iluminado](new-4.jpg) |

Capturas do motor no mesmo instante e câmera, reduzidas de 1920 × 1080 para 1280 × 720. As imagens do executável Windows no Wine foram obtidas em sessões separadas, [sem luz adicional](win-off.jpg) e [com luz](win-on.jpg).

## Ajustes e limites

- **quality** aceita 0 (original), 1 (leve), 2 (equilibrado, padrão) ou 3 (alto). As grades têm respectivamente 96 × 54, 160 × 90 e 240 × 135 células nos três níveis ativos, com uma borda adicional de amostras. O modo leve desativa reflexos, halo seletivo e rastreamento local de obstáculos. A arte permanece em 1080p.
- **room** usa o índice do mapa de 0 a 9. Os quatro valores hexadecimais RGB ajustam panorama, cenário jogável, primeiro plano e névoa. A composição do cenário acontece antes de NPCs, personagens, combate e HUD. A luz móvel acompanha o protagonista, preservando a pintura da máscara. A luz varia com o fade já existente das salas.
- **point** define posição no mundo, raio, cor, potência, expoente da atenuação e halo. Os pontos fixos acompanham as coordenadas de composição das lanternas, chamas e fonte. Se mover a arte, mova também o ponto. Os cristais, ressonadores, bancos e lanternas de passagem seguem os dados e estados do LDtk. **bounce** controla a luz do protagonista.
- **effects** ajusta a largura da penumbra em unidades do mundo (4 a 240), seguida de sete coeficientes de 0 a 1 para sombra, oclusão de contato, névoa, feixes, halo, reflexo e flutuação. **block** adiciona oclusores visuais sem alterar colisões. A geometria estática fica em cache por sala. A obstrução de luzes próximas usa seis amostras bilineares por raio na grade. Obstáculos muito finos podem deixar passar luz.
- **beam** posiciona feixes simulados sob aberturas. A dispersão utiliza gradientes, ruído suave e máscaras. O brilho é restrito às fontes marcadas. **water** delimita cada superfície refletora. O reflexo distorce o cenário já composto antes de desenhar o terreno e os personagens. Fica desativado fora das áreas cadastradas e durante o chefe.
- O código mantém o caminho SDL de superfícies, usa SSE2 na composição, oferece alternativa escalar e descarta luzes fora da câmera. Não foram incluídos Tracy ou Dear ImGui. O projeto não possui essas integrações. As medições usam relógio monotônico no teste do motor. A comparação de câmera, tempo e orçamento seguiu [Game Visuals](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/game-visuals/) e [Performance Optimization](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/disciplines/performance-optimization/).

## Medições

[Teste](../../tools/light_test.cpp) Linux x86-64, g++ -O2 C++14. Cada vista usa um quadro de aquecimento e 120 quadros medidos, metade em câmera parada e metade em deslocamento. Tempo de desenho de Room::explore em ms. As colunas comparam a versão anterior, a versão nova desligada e o padrão.

| Vista | Anterior p50 | Desligada p50 | Ativa p50 | Ativa p95 | Máximo ativo |
|---|---:|---:|---:|---:|---:|
| Nascente · entrada | 6,97 | 6,91 | 9,35 | 11,95 | 15,98 |
| Nascente · água | 8,48 | 8,35 | 10,90 | 13,08 | 21,65 |
| Nascente · braseiro | 8,35 | 8,24 | 10,77 | 12,60 | 13,95 |
| Canal | 4,40 | 4,22 | 5,64 | 6,86 | 7,74 |
| Coro | 6,76 | 6,28 | 8,20 | 9,63 | 10,91 |
| Ponte | 6,68 | 6,77 | 8,20 | 9,72 | 11,99 |

[Anterior](baseline.log) · [Desligada](off.log) · [Ativa](on.log) · [Igualdade dos seis quadros com o original](equality.log)

O desenho excedeu 16,67 ms em 2 de 720 amostras no padrão. Esse teste exclui a apresentação da janela, o áudio e a simulação. O contador no Wine marcou 60 FPS na entrada. Não há garantia de 60 FPS sustentados. Faltam testes em Windows nativo e PS4 físico, inclusive a confirmação do CE-34878 da etapa anterior.

[Testes isolados](effects.log) · [Caminho escalar](scalar.log) · [1.015 cenas nas dez salas](region.log) · [Transições](transitions.log) · [Conteúdo do EXE](windows.txt) · [Validação do PKG](ps4.txt)

Para reproduzir, compile tools/light_test.cpp e tools/light_effects.cpp separadamente com os mesmos parâmetros dos testes de região e execute a partir da raiz com os bancos já preparados. TRAV_LIGHT_QUALITY seleciona o preset no benchmark. O primeiro argumento opcional define o prefixo das capturas BGRA. O teste de efeitos compara cada alteração isolada com o quadro de referência e verifica cobertura opaca, repetibilidade, descarte, transição e ausência de reflexos em sala seca.
