# Travessia 01.57 · Movimentação

[Windows x64 (.exe)](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.57-movimento-windows/docs/movimento-157/Travessia-157-movimento.exe) · [PS4 OpenOrbis (.pkg)](https://media.githubusercontent.com/media/daviluizceara-spec/Meu-jogo/v01.57-movimento-ps4/docs/movimento-157/Travessia-157-movimento.pkg)

Abra **Pista de movimento** no menu principal. A pista tem piso plano, bloco baixo, teto para testar quinas, plataforma de sentido único e vãos de diferentes larguras. A queda ao fundo retorna ao início do trecho. Cada visita começa com a movimentação básica e os parâmetros padrão da campanha. Os ajustes valem até voltar ao menu.

| Ação | Teclado | Controle |
| --- | --- | --- |
| Mover e saltar | A/D ou setas e Espaço | Direcional ou analógico e Cruz |
| Reiniciar trecho / restaurar ajustes | R | L3 |
| Trocar trecho | F4 | R3 |
| Abrir ajustes | Tab | R2 |
| Voltar ao título | Esc | Touchpad ou Voltar |

Os 18 ajustes cobrem aceleração, freio, reversão no chão e no ar, salto, gravidade, coyote time, buffer, correção de quina e câmera. As janelas são dadas em ticks de 120 Hz. Os valores padrão de coyote e buffer são 12 e 14 ticks. A correção de quina desloca o protagonista até 22 unidades ao bater de raspão no teto, com teste de colisão nos dois eixos. As animações usam os frames e o controlador existentes.

| Medida em piso plano | 01.56 | 01.57 |
| --- | ---: | ---: |
| Arranque até a velocidade máxima | 116,7 ms | 83,3 ms |
| Freio da velocidade máxima até parar | 100,0 ms | 66,7 ms |
| Reversão completa no ar | 183,3 ms | 141,7 ms |
| Altura de salto curto / sustentado | 61,1 / 289,6 u | 59,0 / 295,3 u |

## Validação

- A simulação e a câmera produziram o mesmo estado após 480 ticks em cadências de 30, 60 e 144 FPS. Os testes cobriram o salto variável, as janelas de entrada, o teto nas duas direções, uma emenda bloqueada e 120.000 ticks de colisão com entradas variadas.
- Passaram as 29 direções da campanha, as duas rotas até o Santuário, as travas de habilidade, os testes de combate e os testes de animação. O roteiro automatizado do Coro usou cura normal antes do combate. A campanha conserva o mapa e seus assets da 01.56.
- Abri a pista no executável Windows via Wine e testei salto, troca de trecho, ajuste de aceleração, restauração de parâmetros e retorno ao título. Um controle virtual SDL confirmou o analógico e as bordas de pressionar e soltar. O PKG passou nas 28 verificações do OpenOrbis. PS4 e DualShock 4 físicos aguardam teste.
- A asserção antiga de pixels do HUD no teste de enquadramento falhou no mesmo ponto nas duas versões. Essa checagem fica fora da validação de movimentação.

[Pista e salto](pista.jpg) · [Ajustes](ajustes.jpg) · [Física](fisica.log) · [Campanha](campanha.log) · [Passagens](passagens.log) · [Controle virtual](controle.log)

As quatro estações se conectam com salto básico. [Teste da pista](pista.log) · [Regressões de habilidades, combate e animação](regressao.log)
