# Travessia 01.22 · Quatro encontros nas Ruínas do Silêncio

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.22/docs/npcs/Travessia-122.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.22/docs/npcs/Travessia-122.pkg) · [SHA-256](SHA256.txt)

Entre no GitHub com a conta que tem acesso ao repositório. No Windows, abra o EXE em uma pasta sem cópia externa do LDtk. O vídeo, o mapa e os novos recursos já estão incluídos. É possível jogar com um save anterior. Os quatro pedidos são opcionais.

![Os quatro encontros, com a segunda página de cada primeira conversa](encontros.jpg)

| Personagem e local | Missão | Onde investigar | Recompensa |
|---|---|---|---|
| [Peregrino Velado](meet-0.jpg) · Nascente, ao lado do banco | Ecos do Passado | Registro no Arquivo | Fragmento de memória |
| [O Arquivista](meet-1.jpg) · Arquivo, entre as estantes | Registros Perdidos | Átrio do Sino, Ponte e Coro | Amuleto da Memória |
| [Jardineira do Silêncio](meet-2.jpg) · Jardim, junto às flores | Sementes Esquecidas | Nascente, Canal e Jardim | Frasco Florido |
| [Barqueiro Sem Nome](meet-3.jpg) · Vigília, à esquerda do embarque | A Travessia | Ponte e Canal | Mapa das Correntes |

## Como jogar

| Ação | Teclado | DualShock 4 |
|---|---|---|
| Conversar ou examinar junto do alvo | E ou ↑ | ↑ |
| Avançar e confirmar | E ou Espaço | Cruz |
| Escolher ou folhear | ↑ e ↓ ou W e S | Direcional ou analógico esquerdo |
| Fechar sem confirmar | Esc | Círculo |
| Abrir ou fechar o diário | Tab | R2 ou Triângulo durante uma conversa |

Aproxime-se com os pés no chão e fora de perigo. As interações do cenário têm prioridade. Ao retomar no banco da Nascente, ande um pouco para a esquerda até aparecer **Conversar**. A aventura fica pausada durante a leitura. Perder o foco ou sair da conversa cancela a ação pendente. Fora da conversa, Triângulo continua abrindo o laboratório.

É possível examinar os nove objetivos antes de aceitar pedidos. Volte ao personagem e confirme o encerramento da conversa para receber o item. O [diário](diario.jpg) registra o progresso e as recompensas. O mapa revela uma passagem existente do Abismo para a Vigília. Os outros três itens são lembranças colecionáveis. Os atributos, o combate e os requisitos de progressão permanecem iguais.

## Dados e salvamento

O [importador](../../tools/npc.py) lê o [manifesto](../../npc/manifesto.json), o [roteiro](../../npc/narrativa/dialogos_pt_BR.json) e as imagens. Gera o cabeçalho e os bancos compactados com quatro atlas de seis poses, doze retratos, oito ícones e glifos. As poses seguem o [temporizador fornecido](../../npc/integracao/npc_animacao.h). Apenas o banco do personagem da sala fica expandido, além dos ícones e caracteres compartilhados. Sem dublagem. Os [pontos de interação](../../story.h) são referências sem colisão sobre superfícies do mapa original.

Os dois registros de 20 bytes continuam alternados. O leitor aceita os formatos 11, 12 e 13. O formato 14 reserva 17 bits para nove objetivos, quatro aceites e quatro conclusões. A conclusão é a própria posse do item. Se a gravação falhar, o jogador pode confirmar novamente. As versões antigas do jogo não leem o novo formato. Preserve uma cópia dos saves antes de voltar à versão anterior.

## Evidências e limites

- [Pacote](pacote.txt) com 48 PNGs verificados, incluindo as poses avulsas de referência. Os testes do temporizador cobriram 45.003 amostras.
- [Teste do motor](missoes.txt) com 44 nós, 75 páginas, 176 combinações narrativas e 13 pontos de interação. Inclui coletas antecipadas, cancelamento, mudança de sala, vitória do Guardião, migração, falha simulada de gravação, nova tentativa, releitura e controle virtual SDL. O teste posiciona o protagonista nas superfícies verificadas.
- [Regressão](regressao.txt) com 278 superfícies, 32.960 estados de exploração, 15 conexões, 29 travessias direcionais, dois caminhos até a arena, balsa, atalhos, descansos e desafios. Geometria e roteiro da abertura intactos.
- [EXE](windows.txt) com 28 arquivos comparados após descompressão, vídeo e legendas conferidos. No Wine com áudio virtual, a abertura exibiu 842 quadros. Confira [escolha pelo teclado](windows.jpg), [aceite](aceite.jpg), [retomada após reinício](retomada.jpg) e [redução visual a 720p](720p.jpg). A última revisão da interface oculta os avisos de cenário durante a leitura.
- Em Linux, a média de renderização em CPU por conversa variou de 6,32 a 9,84 ms em 60 quadros por encontro a 1080p. A expansão de um banco levou de 2,90 a 6,32 ms. Os dados gráficos dos NPCs em memória ocuparam até 4.844.005 bytes, incluindo bancos compactados. Essas medidas excluem a apresentação na tela e o restante do jogo. O contador registrou 60 FPS no diário pelo Wine.
- [PKG](ps4.txt) compilado com OpenOrbis e extraído após 28 verificações. Comparação dos recursos com os arquivos de origem. O fluxo NAS2 omite sete registros de fundos antigos substituídos na versão 01.21. Os 24.118.216 bytes usados pela região, incluindo a grade, coincidiram após descompressão. Faltam testes em Windows nativo, controle físico e console PS4, inclusive de desempenho e armazenamento.

## Reproduzir o teste de missões

Use o ambiente de [compilação da região](../ruinas/01.21/) com Python, Pillow, DejaVu Serif, SDL2 e os recursos de execução já gerados. O teste usa um diretório temporário exclusivo para seus saves e capturas.

```bash
python3 -B tools/npc.py
d=$(mktemp -d)
mkdir "$d/saves"
ln -s "$PWD/assets" "$d/assets"
g++ -O3 -std=c++14 tools/npc_test.cpp $(sdl2-config --cflags --libs) -o "$d/test"
(cd "$d" && SDL_VIDEODRIVER=dummy ./test)
```
