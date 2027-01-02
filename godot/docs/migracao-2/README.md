# Migração 2 · Protagonista

Abra o laboratório com **F2** após a abertura da Nascente, **SHARE** no DualShock 4 ou **Treino** no toque. A opção `-- --lab` também permite iniciar diretamente no laboratório. **F3**, **R3** ou **Modo** alterna entre o conjunto de técnicas de teste e as permissões de uma campanha nova. O laboratório usa alvos e estados isolados.

| Ação | Teclado | DualShock 4 |
|---|---|---|
| Movimento e mira vertical | WASD ou setas | Direcional ou analógico esquerdo |
| Salto | Espaço | × |
| Ataque e carga | J ou X, segure para carregar | □ |
| Dash | K ou Shift | R1 |
| Esquiva | L | ○ |
| Corda, soltura e ajuste | F, com cima e baixo para ajustar | L1, com cima e baixo para ajustar |
| Cura | Segurar H | Segurar L2 |
| Reiniciar o laboratório | R | OPTIONS |

## Portabilidade e apresentação

O CharacterBody2D executa a movimentação a 120 Hz com os parâmetros da versão SDL2. O AnimationPlayer marca as poses dos cortes e o relógio de combate governa as janelas de contato, cancelamento e hitstop. As poses de corpo inteiro, os rastros e os sons vêm dos bancos existentes. Alguns golpes da cadeia reaproveitam poses-chave entre sequências. A corda usa as peças desenhadas do rig original, braço com cinemática inversa, manto com atraso próprio e restrição de comprimento com colisão nativa.

As técnicas do laboratório não são gravadas no save. Na Nascente, o fio da corrente continua sendo a descoberta de dash. A corda recebe os pontos de fixação da cena e expõe sinais para mecanismos e alvos compatíveis. A demonstração do contrapeso e da ponte fica no laboratório.

## Resultados

- 32 verificações passaram no laboratório, incluindo pulo curto e longo, coyote time, jump buffer, quina, parede, dash, cortes, combos, Pogo, esquiva perfeita, contra-ataque, dano, cura, balanço, regulagem, soltura, contrapeso e toque simultâneo.
- A regressão da Nascente exercitou a abertura, o diálogo com o Peregrino, o save, o combate com o Casco e a progressão do dash.
- Godot 4.7.2 Compatibility, Mesa llvmpipe e 1280 × 720. Em 160 quadros do laboratório, a mediana ficou em 5,56 ms e o p95 em 26,50 ms. A simulação rodou a 120 Hz. A cauda acima de 16,7 ms e a ausência de medições no i3-4160 e no POCO X7 Pro impedem confirmar 60 FPS estáveis.
- O EXE x64 tem PCK embutido. O APK ARM64 usa um pacote de teste separado, `com.travessia.movimento`, para poder coexistir com a primeira compilação. A inicialização em Windows nativo e no POCO X7 Pro segue pendente.

[Combo](02-combo.jpg) · [Corte superior](03-superior.jpg) · [Corda](04-corda.jpg) · [Toque](05-toque.jpg)
