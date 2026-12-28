# Travessia 01.29 · Gradação de cor

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.29/docs/grading/Travessia-129.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.29/docs/grading/Travessia-129.pkg) · [SHA-256](SHA256.txt)

## Comparação

![As mesmas cinco cenas com e sem gradação](comparacao.jpg)

A coluna esquerda usa a iluminação da 01.28. A direita acrescenta a gradação da 01.29. Câmera, pose e instante coincidem. No EXE, F7 alterna a gradação durante a partida. Confira a captura em modo [original](wine-off.jpg) e [com gradação](wine-on.jpg) via Wine.

## Perfis

- **Nascente Mineral** usa turquesa e azul mineral nas rochas, com marfim junto à fonte e calor concentrado nas lanternas.
- **Abismo de Xisto** usa cinza-ardósia e azul profundo com violeta dessaturado.
- **Jardim de Raízes** usa verde-musgo, terra e âmbar.
- **Arquitetura dos Ecos** reduz a saturação da pedra e aquece a luz cerimonial.
- **Santuário Cerimonial** combina marfim envelhecido e vinho com ouro discreto.

As dez salas apontam para esses cinco perfis. O motor suaviza a troca de curvas durante o fade entre salas. O panorama tem cor e névoa próprias, o primeiro plano recebe ajuste separado e os personagens recebem uma correção leve de cor. Efeitos de combate, HUD e diálogos são compostos após a correção do cenário. A filtragem dos preenchimentos de rocha e alvenaria suaviza a textura repetida de maior contraste. Os padrões continuam perceptíveis nas áreas com maior repetição.

A tabela de luminância calcula exposição, contraste, saturação, temperatura, matiz, gama e resposta individual de sombras, meios-tons e altas luzes. O cálculo da tabela acontece no carregamento. O motor usa SSE2 e alternativa escalar. A aplicação divide a mesma leitura e gravação do framebuffer da Etapa 2. Com o passe de iluminação desligado, a gradação usa uma passagem independente.

## Ajustes

Baixe [grading.cfg](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.29/grading.cfg), coloque ao lado do EXE e reinicie. O PKG lê opcionalmente `/data/Travessia-grading.cfg` se o ambiente do console disponibilizar esse caminho. Ambos incluem os perfis padrão.

- `enabled 0` desativa a gradação. `enabled 1` ativa.
- A linha `profile` define nome, exposição em EV, contraste, saturação, temperatura, matiz e gama. Após esses valores vêm os três ajustes tonais em RGB hexadecimal, com `808080` como neutro.
- Os três fatores RGB seguintes ajustam panorama, primeiro plano e personagens. `ffffff` é neutro. Os últimos valores controlam névoa distante e suavização de material de 0 a 1.
- `room <índice> <perfil>` associa a sala a um perfil já declarado no arquivo. A configuração externa inválida mantém os padrões incorporados.

## Validação

120 quadros por configuração em cada vista no Linux x86-64, renderização SDL por software a 1920 × 1080. Mesma sequência com câmera parada e pan, com alternância da ordem dos testes. Tempos de desenho em ms.

| Vista | Sem gradação p50 | Com gradação p50 | Com gradação p95 |
|---|---:|---:|---:|
| Nascente | 8,78 | 10,41 | 11,55 |
| Abismo | 5,40 | 6,91 | 7,82 |
| Jardim | 6,21 | 7,67 | 8,79 |
| Arquivo | 5,83 | 7,26 | 8,33 |
| Santuário | 4,86 | 6,12 | 7,14 |

Dois dos 600 quadros com gradação excederam 16,67 ms de desenho. O teste mede somente o desenho. A Nascente indicou 60 FPS no EXE pelo Wine. OpenOrbis compilou e o PKG passou pela extração e validação. Desempenho e inicialização em PS4 físico, inclusive o CE-34878, seguem pendentes. O Windows nativo também precisa de teste.

- [Verificação da Etapa 2](stage2.log) e [assinaturas da referência com a gradação desligada](equality.log). As cinco cenas coincidiram com a versão anterior ao desligar o efeito.
- [Controles de cor, tabela escalar e SSE2, interpolação e benchmark](bench.log) · [1.015 cenas](region.log) · [29 chegadas](portals.log).
- [Conteúdo do EXE](windows.txt) · [Pacote OpenOrbis](ps4.txt).
