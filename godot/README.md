# Travessia no Godot · Nascente e laboratório

Abra `godot/project.godot` no Godot 4.7.2 estável e pressione F5. O projeto usa GDScript e o renderizador Compatibility. Para jogar, use as compilações da [release do protótipo](https://github.com/daviluizceara-spec/Meu-jogo/releases/tag/godot-migracao-02).

| Ação | Teclado | DualShock 4 |
|---|---|---|
| Mover | A/D ou setas | Analógico esquerdo ou direcional |
| Pular | Espaço | × |
| Atacar | J ou X | □ |
| Usar ou conversar | E ou Enter | △ |
| Dash após descoberta | K ou Shift | R1 |
| Curar | Segurar H | Segurar L2 |

No Android, use os botões sobrepostos. A abertura é reproduzida no primeiro acesso e pode ser pulada com E, △ ou toque. O descanso registra o ponto de retorno. A campanha SDL2 conserva seus próprios saves.

Após a abertura, pressione **F2**, **SHARE** ou **Treino** para abrir o [laboratório do protagonista](docs/migracao-2/README.md).

A Nascente reutiliza terreno e marcadores do LDtk, animações do protagonista e do Casco de Vertente, diálogos e retratos do Peregrino, cenários pintados e elementos da Interface V3. As cenas são editáveis. Depois de alterações na fonte LDtk, `python godot/tools/import_room.py` regenera a cena a partir da raiz do repositório. O importador requer Pillow e sobrescreve a cena gerada, por isso alterações manuais nela devem ser guardadas antes de regenerar.

[Auditoria](docs/AUDITORIA.md) · [Validação e capturas](docs/VALIDACAO.md)
