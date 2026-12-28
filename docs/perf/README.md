# Travessia 01.26 · Auditoria da renderização

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.26/docs/perf/Travessia-126.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.26/docs/perf/Travessia-126.pkg) · [SHA-256](SHA256.txt)

## O que mudou

O motor compõe na CPU em ARGB8888 a 1920 × 1080. Cada superfície ocupa 7,91 MiB. A apresentação SDL ainda copia ou redimensiona a imagem. O [perfil gprof](profile.txt) atribuiu 38,68% das amostras a Gallery::put, com 105.064 chamadas, incluindo as descartadas. A otimização atua na mistura das camadas translúcidas, preservando ordem, âncoras, amostragem e arredondamento.

- Em x86-64, SSE2 mistura quatro pixels por vez, pula grupos vazios e deixa a sobra para a rotina escalar. Sem novos buffers ou bibliotecas. TRAV_SCALAR permite comparar com a versão original.
- No Windows, só as barras externas são limpas antes da cópia. A 1440 × 960, isso evita sobrescrever 1.166.400 pixels por quadro. Não há ganho desta mudança em 16:9. O teste de desenho abaixo exclui a apresentação.
- Mantidos o passo de simulação, combate, entradas e conteúdo. Os panoramas JPEG continuam compactados, com até dois expandidos na transição. Os 116 recortes compartilhados ficam decodificados. A espera da thread de pré-carga e a escala da janela continuam candidatas a investigação no hardware com quedas. Não há medição que as isole como causa no PC do jogador.

## Medição

Linux x86-64, g++ -O3 C++14, tools/region_views.cpp. Cada rodada mede Room::explore em 1.015 cenas das dez salas, sem limitador, áudio ou apresentação. O percentil 95 indica o tempo abaixo do qual ficaram cerca de 95% das amostras. A meta de 16,67 ms inclui também simulação e apresentação.

[Rodada 1 antes](before.log) · [depois](after.log) · [Rodada 2 depois](after2.log) · [antes](before2.log). A segunda rodada inverteu a ordem e rodou isolada. Tempos dessa rodada em ms.

| Sala | Mediana antes | Depois | P95 antes | Depois |
|---|---:|---:|---:|---:|
| NASCENTE | 8,65 | 6,37 | 9,58 | 9,41 |
| ATRIO | 8,43 | 4,32 | 10,42 | 5,50 |
| PONTE | 9,87 | 6,48 | 12,42 | 8,55 |
| ABISMO | 7,42 | 3,97 | 8,53 | 4,54 |
| ARQUIVO | 6,19 | 3,55 | 8,26 | 4,26 |
| CANAL | 8,89 | 4,29 | 10,04 | 4,91 |
| JARDIM | 8,79 | 4,37 | 10,56 | 6,84 |
| CORO | 8,67 | 4,52 | 11,15 | 10,42 |
| VIGILIA | 6,44 | 3,22 | 10,64 | 3,80 |
| SANTUARIO | 7,50 | 3,62 | 16,79 | 12,26 |

O [pico de memória residente](rss.txt) do teste ficou praticamente estável em 152 MiB. Na primeira rodada as [assinaturas dos quadros](frames.txt) coincidiram nas 1.015 cenas. Para reproduzir, compile o teste com e sem -DTRAV_SCALAR, defina TRAV_FRAME_CHECK=1 e compare os dois arquivos de stderr. O cálculo das assinaturas ocorre fora do cronômetro.

[Exploração e saves](ruins_test.log) · [15 conexões](region_transitions.log) · [Combate](boss_test.log) · [Cura e dano](survival_test.log) · [NPCs](npc_test.log) · [Interface](interface_test.log)

[EXE](windows.txt) conferido e aberto via Wine, com barras pretas verificadas em 1440 × 960. [Captura da Nascente](wine.jpg). [PKG](ps4.txt) validado e extraído, com mapa gráfico da região, NPCs e filme comparados aos originais. Não houve teste em Windows nativo ou PS4 físico.

## Preparação gráfica

| Recurso futuro | Ponto de integração e custo a controlar |
|---|---|
| Luz dinâmica e luminárias do cenário | Registrar emissores nas âncoras das lâmpadas existentes. Cortar pelo raio e acumular só luzes visíveis em 480 × 270, cerca de 506 KiB RGBA. Compor antes da interface. |
| Sombras suaves | Extrair contornos dos sólidos por sala, separar plataformas e objetos decorativos. Guardar máscaras estáticas e atualizar só a vizinhança de luzes móveis. |
| Volumetria e ruído procedural | Máscaras de feixes em baixa resolução, com ruído pré-calculado em coordenadas do mundo. Limitar sobreposição e medir cintilação em movimento. |
| Reflexos seletivos | Usar máscaras de água, recorte da camada refletida e distorção local. Excluir HUD e evitar redesenhar a sala inteira. |
| Color grading | Aplicar tabelas por canal no carregamento dos fundos. Reservar LUT dinâmica para uma etapa acelerada, preservando alfa, legendas e legibilidade dos ataques. |
| Distribuição de instâncias e descarte fora da câmera | Gerar decoração por sala com semente fixa, excluindo portas, NPCs e áreas de leitura. Agrupar por células e camada, respeitando parallax e balanço. Manter o recorte atual por sprite e linha. |
| Partículas e Effekseer | Limitar emissores e partículas em pools por sala. Avaliar Effekseer apenas após demonstrar um backend gráfico compatível com o framebuffer e OpenOrbis. Sem integração nesta versão. |
| Destruição | Separar fragmentos visuais de alterações de colisão. Exigir IDs persistentes e testes de rotas, saves e atalhos antes de tornar qualquer bloco destrutível. |

O próximo diagnóstico deve separar simulação, composição, espera de panorama, escala e apresentação por quadro. [Tracy](https://github.com/wolfpld/tracy) é candidato para zonas de CPU e threads em um build de desenvolvimento Windows. [Dear ImGui](https://github.com/ocornut/imgui) só se justifica se o laboratório precisar de inspetores interativos. O caminho atual usa superfícies SDL e exigiria uma ponte de desenho. Nenhuma dependência foi adicionada. O suporte de ambos em OpenOrbis não foi validado.

## Referências revisadas

No [catálogo solicitado](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/), apliquei Performance Optimization à comparação por orçamento e Game Feel à preservação da resposta dos controles. Game Visuals e Shader Programming orientaram a separação entre cenário e interface e o planejamento de máscaras. Consultei a descrição de Ebitengine Game e as orientações de PixiJS Rendering e Godot Shaders. APIs de Go, JavaScript e Godot não se aplicam diretamente ao renderizador de superfícies C++/SDL2. Nenhum shader ou efeito novo foi ativado.
