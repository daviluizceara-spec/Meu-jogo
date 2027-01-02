# Auditoria da migração

Base SDL2 01.70, commit `823c75a`. O inventário abrange as áreas rastreadas e suas dependências. A análise reutiliza os relatórios de evolução em `docs/` da base e verifica diretamente as fontes necessárias à Nascente.

| Área auditada | Fonte e destino |
|---|---|
| Engine e distribuição | `main.cpp`, `controls.h`, Makefile, Windows e OpenOrbis. A subpasta Godot usa cenas, InputMap e Compatibility. PS4 fica para outra etapa. |
| Mundo e saves | `ldtk.h`, `region.h`, `room_stream.h`, `journey.h` e `journal.h`. Importação offline da Nascente com IntGrid e marcadores originais. Save local separado, com migração entre formatos pendente. |
| Movimentação e combate | `motion.h`, `actor.h`, `attack.h`, `combat.h`, `survival.h`, `progression.h` e `rope.h`. CharacterBody2D para movimento, Area2D para acertos e AnimationPlayer para tempo de atividade. Corda e habilidades das outras salas ficam para a expansão. |
| Visual | `lua-art.bin`, `lua-fauna.bin`, `lua-npc.bin`, panoramas em `assets/regions/`, arte em `arte/`, `lua_art.h`, iluminação e Mundo Vivo. Extração de sprites e pivôs, terreno pintado em trechos, parallax e iluminação nativos. |
| Personagens e narrativa | Dados da fauna, Guardião e progresso, `npc/narrativa/` e bancos visuais. Casco e Peregrino na Nascente com seus papéis originais. As outras espécies, chefe, missões fora da sala e economia aguardam expansão. |
| Interface | V3 em `ui/`, fontes OFL, penas, Lume, logotipo e ornamentos. HUD e diálogo locais agora, menus de campanha depois. |
| Cinemática e áudio | `video/`, `cinema.h` e bancos de áudio. Apresentação curta com personagens animados em cena. A trilha definitiva e a integração da abertura da campanha ficam pendentes. |

O LDtk 1.5.3 contém 13 salas. A Nascente usa 3840×2880 unidades, terreno sólido e plataformas de mão única. Suas saídas, balsa, elevador e depósito ligados ao progresso externo ficam com os marcadores preservados para expansão. O índice Graphify da cópia antiga antecede a base 01.70. A auditoria usou a árvore atual e os relatórios anteriores, sem gerar um índice novo.
