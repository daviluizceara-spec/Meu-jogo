# Travessia 01.25 · Interface

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.25/docs/ui/Travessia-125.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.25/docs/ui/Travessia-125.pkg) · [SHA-256](SHA256.txt)

No PC, abra o EXE em uma pasta própria. O mapa, a abertura, a interface e o áudio estão incluídos. Uma cópia externa de `Ruinas-do-Silencio.ldtk` ao lado do EXE tem prioridade para edição.

![Título dentro do executável](titulo.jpg)

## Avaliação

| Ação | Teclado | DualShock 4 |
|---|---|---|
| Selecionar e ajustar | Setas | Direcional ou analógico esquerdo |
| Confirmar e voltar | Enter e Esc | Cruz e Círculo |
| Pausar | P ou Esc | Touchpad |
| Mapa | M ou Pausa → Mapa | Pausa → Mapa |
| Diário | Tab | R2 |
| Conversar | E | Cima |
| Rever a abertura | Pausa → Rever abertura | Pausa → Rever abertura |

**Continuar** retoma a sessão ou o último descanso salvo ao reabrir. Voltar ao título mantém a sessão em memória. Descanse antes de fechar. **Novo jogo** pede confirmação se há um save válido e guarda o último registro em `antes-do-reinicio.sav`. Se a gravação falhar, a partida anterior continua disponível.

O formato 15 registra as salas visitadas nos dois slots alternados de 20 bytes. Os formatos 11 a 14 preservam descanso, recompensas e missões disponíveis em cada versão. Como esses saves não registravam visitas, o mapa começa pelo descanso e se revela nas próximas visitas. Versões anteriores do jogo não leem o novo formato. Faça uma cópia dos saves se quiser voltar à 01.24.

Os ajustes de volume geral, música da Nascente, efeitos e legendas ficam separados da partida. O volume geral inclui a abertura, que tem sua própria mixagem fechada. Tela cheia aparece somente no Windows. Controles mostra os comandos existentes.

## Capturas do executável Windows no Wine

[HUD](hud.jpg) · [Pausa](pausa.jpg) · [Opções](opcoes.jpg) · [Controles](controles.jpg) · [Confirmação](confirmar.jpg) · [Legendas](legendas.jpg)

![Nascente no mapa](mapa.jpg)
![Missão aceita](diario.jpg)

## Cenas reproduzidas pelo teste do motor

Os testes usam estados controlados para conferir o mapa todo, as páginas e as duas fases sem alterar uma partida real.

[Mapa revelado](map.jpg) · [HUD completo](full.jpg) · [Derrota](death.jpg) · [Guardião](chefe.jpg) · [Segunda fase](fase2.jpg) · [Vitória](vitoria.jpg)

[Peregrino](meet-0.jpg) · [Arquivista](meet-1.jpg) · [Jardineira](meet-2.jpg) · [Barqueiro](meet-3.jpg) · [Recompensa](reward-3.jpg)

## Evidências e limites

- O [importador](../../tools/interface.py) verifica os hashes dos 15 PNGs e dos seis atlas TRF1. Os ornamentos recebem alfa pré-multiplicado e o fundo é convertido uma vez para 1920 × 1080 em JPEG de qualidade 97. O motor reutiliza os recursos e evita redesenhar menus parados. [Fontes](fontes.txt) · [Manifesto e licenças](../../ui/)
- [Interface e áudio](interface_test.log) · [Sobrevivência](survival_test.log) · [Guardião e inimigos comuns](boss_test.log) · [Áudio da Nascente](spring_audio_test.log). A barra de vida de inimigo aparece apenas no chefe.
- [Quatro NPCs](npc_test.log) com 176 combinações de regras e 75 páginas. [Exploração e saves](ruins_test.log) com 32.960 estados e 278 superfícies. [Transições](region_transitions.log) com 29 chegadas nas 15 conexões.
- [Medição isolada](solo.log) no Linux em 1.015 quadros das dez salas. O percentil 95 do desenho por sala ficou entre 7,23 e 16,40 ms. Com [outras tarefas simultâneas](region_views.log), chegou a 37,22 ms. O [teste de jogo com controle virtual](pad_warm.log) mediu 58,66 FPS incluindo a entrada pelo título e 59,99 FPS após 30 quadros iniciais com vídeo SDL simulado. Essas medições não garantem 60 FPS no hardware de destino.
- [EXE](windows.txt) com 28 recursos conferidos, além de filme e legendas. [Reprodução no Wine](abertura.log) com 842 quadros exibidos e sem esvaziamento do buffer de áudio. [PKG](ps4.txt) compilado com OpenOrbis, extraído e verificado. Faltam testes em Windows nativo, PS4 e DualShock 4 físico.
