# 13.6.2A.1 · Identidade e registro do mundo

Travessia 01.49. A implementação mantém o mapa original das Ruínas, a física, o combate, a câmera, os dados narrativos e a UI V3. Graphify local identificou os consumidores de índices em `Journey`, `Journal`, LDtk, apresentação e mapa. Usei Ponytail Lite para reaproveitar importador, regras do jogo, bancos visuais e transições. Serena não estava disponível no ambiente.

## Como o mundo é carregado

[Registro](../../../region.h) · [Importador](../../../ldtk.h) · [Transições](../../../passage.h) · [Save](../../../journal.h)

- O registro guarda regiões, salas resolvidas, vizinhança das saídas e o ponto de partida. Uma sala pode cobrir várias telas com a câmera contínua atual. A abertura, o descanso e a retomada usam a sala inicial registrada e os pontos do LDtk.
- O formato é LDtk 1.5.3. Um projeto com `levels` na raiz usa a região `ruinas`. Em `worlds[]`, cada mundo LDtk é uma região, identificada pelo `iid` do mundo e com `identifier` como nome de exibição. Um projeto pode usar a raiz ou mundos. A colisão continua em `Collision`, com `Solid=1` e `Platform=2`. As chegadas e o descanso continuam na camada `Pontos`.
- A chave da sala vem do campo LDtk `SalaId`, quando definido, ou de seu `iid`. As Ruínas originais recebem um mapeamento explícito por nome completo para `ruinas.nascente` até `ruinas.santuario`. Os dez slots reservados são os vínculos dos sistemas autorais existentes e independem da ordem do JSON. Os slots das outras salas são internos e podem mudar quando o projeto é reordenado. Se um nível original for renomeado ou movido para `worlds[]`, declare seu `SalaId` canônico para preservar o vínculo. Um projeto tem um único `Inicio`, em sala com `Descanso`.
- Nas passagens novas, use o mesmo `PassagemId` estável nas duas pontas, com até 80 caracteres em ASCII alfanumérico, ponto, hífen ou sublinhado. A passagem original usa `ruinas.passagem.<número>` por padrão. `Chegada` aponta para o nível e a entidade de chegada. A saída é validada pelo destino resolvido, com conferência do mundo quando indicado em multiworld e do campo opcional `Destino` quando preenchido. Use `Ambos`, `SomenteSaida` ou `SomenteEntrada` para regras normais. Uma ponta marcada como somente entrada não tem destino de volta. A trava contra reentrada imediata usa a ponta resolvida no destino.
- Uma saída pode exigir `Estado`, concedido por uma `Alavanca` ou `Objetivo` com a mesma chave. O campo opcional `Habilidade` usa técnicas existentes (`dash`, `parede` ou `dash-duplo`). `Regra=Oculta` grava descoberta por ID de passagem em salas novas. Reserve o prefixo `descoberta.` para esses registros. As regras especiais das portas atuais continuam no adaptador da campanha.
- O campo opcional `Perfil` referencia a chave de uma sala original para reutilizar panorama, paleta, clima e efeitos. A composição detalhada da campanha permanece nas salas originais. As novas salas reutilizam os recortes, a pintura de terreno e as molduras de passagem do motor, com posicionamento a partir do LDtk. Perfis inéditos, encontros inéditos e NPCs inéditos ainda exigem autoria própria; acrescentar salas com o repertório existente não exige editar o motor.
- Limites de proteção do importador incluem 4096 salas, 32 MiB de arquivo externo, 8 milhões de tokens, 512 blocos e 64 pontos por sala. Os dados de colisão ficam residentes nesta etapa. Duplicatas, destino faltante e chegada inválida cancelam a importação inteira. Um registro em memória só é substituído depois da validação completa; a entrada normal, no boot, informa erro de mapa quando o arquivo presente falha.

## Save de novas campanhas

O formato de campanha usa `TRAVESSIA-WORLD 1`, revisão, verificação de integridade, checkpoint como chave de sala e listas separadas com chaves estáveis de salas visitadas, descobertas, estados, missões, habilidades e amuletos guardados. Cada sala tem um descanso nesta versão. A chegada usa sua âncora `Descanso`. Visitas e estados não dependem de deslocamentos de bits de sala. Inimigos derrotados até o próximo repouso continuam sendo estado de sessão por sala. As máscaras de combate, habilidades e das quatro missões já existentes continuam como projeções em memória de suas chaves conhecidas; não limitam o número de salas, visitas, travas ou eventos novos.

O jogo alterna `mundo-0.sav` e `mundo-1.sav`. Se uma gravação falhar ou um registro estiver truncado ou incompatível, a carga usa a revisão íntegra mais recente com checkpoint válido. Na ausência de uma revisão aceitável, a opção de continuar fica indisponível e uma campanha nova pode começar no início. O reinício guarda uma cópia do último registro válido em `antes-do-reinicio.mundo`. Os arquivos antigos `ruinas-*.sav` são ignorados e ficam intactos. Preferências da interface mantêm seu formato. Este build requer uma campanha nova para quem vinha da 01.48 ou anterior.

## Evidência de verificação

| Prova | Resultado |
|---|---|
| [Mundo isolado](../../../tools/world_fixture.py) e [ensaio](../../../tools/world_registry_test.cpp) | 36 salas em 3 regiões, 37 transições dirigidas pelo personagem, renderização das 36 salas, câmera em sala de duas larguras, ida e volta entre regiões, uso de alavanca e portão de habilidade. Após trocar a ordem de regiões/salas/pontos e renomear salas, o checkpoint, as 36 visitas e 82 eventos persistiram, assim como missão, técnicas e amuleto desativado. |
| Dados inválidos e save | Sala/mundo/chegada inexistentes ou inconsistentes e chave repetida foram rejeitados mantendo o registro anterior. Save de desenvolvimento incompatível, reinício, truncamento de slot, retomada da revisão íntegra, descanso e retorno por morte passaram. |
| Campanha 01.48 ↔ 01.49 | 20/20 imagens de navegação e vistas gerais das dez salas byte a byte iguais ao ensaio da auditoria. O arquivo LDtk e a arte estão intactos. |
| Rotas e sistemas existentes | 269 superfícies e 29 direções de travessia, nove verificações de trava/sentido único, duas rotas até o Guardião, atalhos, segredos e 108.240 estados de progressão no modelo anterior. Missões cobriram quatro NPCs, 44 nós e 176 combinações. Testes de UI cobriram controle virtual, menus e save; a suíte de áudio verificou volumes de música, efeitos e cinema. |
| Windows x64 | EXE portátil PE32+ compilado e vinculado com SDL2 e FFmpeg. Execução em Windows nativo não verificada nesta etapa. |
| PS4 | Compilação/vínculo OpenOrbis e PKG 01.49 com 28 verificações aprovadas. O `eboot.bin`, assets principais e a abertura extraídos coincidiram byte a byte com os arquivos de empacotamento. Instalação, execução e FPS em console físico permanecem pendentes. |

### Repetir o mundo de teste em Linux

Na raiz do repositório, com G++, Python 3 e as dependências SDL2 e de arte já usadas pelos ensaios atuais:

```sh
t=$(mktemp -d)
python3 tools/world_fixture.py "$t"
mkdir "$t/saves"
g++ -std=c++14 -O2 tools/world_registry_test.cpp $(sdl2-config --cflags --libs) -o "$t/world-test"
"$t/world-test" "$t"
```

O teste também foi executado com AddressSanitizer e UndefinedBehaviorSanitizer. Para a campanha, os ensaios [ruins](../../../tools/ruins_test.cpp), [transições](../../../tools/region_transitions.cpp), [habilidades](../../../tools/ability_test.cpp), [NPCs](../../../tools/npc_test.cpp) e [interface](../../../tools/interface_test.cpp) continuam separados. Use pastas temporárias de save para esses ensaios.

## Distribuição

- [Executável portátil Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.49-build/docs/world-reconstruction/architecture/Travessia-149.exe)
- [PKG OpenOrbis para PS4](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.49-build/docs/world-reconstruction/architecture/Travessia-149.pkg)
- [SHA-256](SHA256SUMS.txt)

O catálogo referencia os bancos residentes atuais. Streaming regional, expansão do mapa e novas salas jogáveis de campanha ficam sujeitos à próxima aprovação.
