# Etapa 10 · Combate e animação

Os cortes usam o rig e o atlas do protagonista com chaves dedicadas de quadril, tronco, cabeça, braço, pernas e três camadas de manto. O horizontal em corrida preserva a passagem do passo. No aéreo, uma perna recolhe antes da outra. O ascendente comprime o tronco na preparação e estende a silhueta no impacto. O descendente aéreo usa um arco vertical, encurta perto do piso e encerra o contato após um rebote. O corte baixo tem preparação e recuperação próprias.

Mão, espada, hitbox, rastro e fragmentos usam a projeção da mesma lâmina em coordenadas de mundo. O rastro pinta o deslocamento recente do gume com contorno, veladura e borda de pigmento. Horizontal, ascendente e descendente têm pigmentos separados. A janela ativa usa a silhueta de contato conhecida e a preparação e a recuperação usam maior liberdade no braço. Os recortes artísticos permanecem no atlas 320 × 354.

O botão é capturado no primeiro passo disponível. Seu sentido é registrado na pressão e permanece no buffer durante o hitstop. O próximo corte pode entrar na recuperação. Dash e dano interrompem a ação. Cada alvo aceita um impacto por golpe. Os objetos interativos consultam a mesma lâmina e mantêm os sons e os fragmentos por material. Véspera, Nácar e Guardião usam transientes e intensidade de câmera distintos. O tremor tem queda quadrática e os efeitos de Lume existentes seguem o ganho registrado.

## Teste e ajustes

- No teclado, use **J**, **W + J** e **S + J**. No controle, use **Quadrado** com o direcional ou o analógico. No Windows, **F4** alterna entre as salas do laboratório. No controle, o equivalente é **R3**.
- O rebote fica habilitado na sala dos gongos. Ele exige contato sob o protagonista durante um corte descendente e em queda. Cada golpe permite um rebote, com velocidade inicial de 570 unidades/s. A campanha conserva os cortes básicos. `pogoFlags` em [attack.h](../../attack.h) permite autorizar uma máscara de requisitos existente em uma etapa futura. A configuração entregue mantém o valor zero.
- [attack.h](../../attack.h) concentra o buffer de 17 ticks, abertura e encerramento de contato, ponto de encadeamento, duração, marca sonora, duração do rastro, multiplicadores de hitstop, tremor e rebote. Os ticks são de 1/120 s. O confronto com o Guardião mantém a duração total de 38 ticks. `Settings` no laboratório mantém os ajustes de hitstop, tremor e raio da hitbox.
- A auditoria da versão 01.41 encontrou três direções de corte, incluindo execução aérea. A espada e o braço eram um recorte único de 127 × 135 px e todas as ações reutilizavam a mesma máscara e as mesmas peças de tecido e perna. Os rastros vinham de contornos Bézier. Não havia spritesheets por golpe nem ataques especiais cadastrados. As poses desta versão usam os sete recortes aprovados. O desenho raster dedicado de corpo e efeitos segue especificado abaixo.

## Produção de arte

Use KRA sRGB de **640 × 640 px**, PNG RGBA transparente por quadro e pivô de mundo em **328, 628 px**, na direção direita. A máscara da arte aprovada é rígida. Corpo, mão livre, mão da espada, pernas e três planos do pano devem estar em camadas. Exporte as duas âncoras da espada e as duas das solas por quadro, relativas ao mesmo pivô. No atlas recortado, preserve a origem anterior ao corte e reserve extrusão de 2 px por borda.

| Arquivo fonte | Quadros | Duração por quadro em ticks | Contato | Referência visual |
|---|---:|---|---|---|
| `ataque_parado.kra` | 9 | 2, 2, 3, 4, 4, 2, 5, 6, 9 | 5–17 | Calcanhar dianteiro recebe o peso. A bota de trás, o broche e a fita definem a torção. |
| `ataque_corrida.kra` | 9 | 2, 2, 3, 4, 4, 2, 5, 6, 8 | 5–17 | Começar a partir do pé de apoio da passada. Desenhar versão com apoio alternado. |
| `ataque_aereo.kra` | 9 | 2, 2, 3, 4, 4, 2, 4, 6, 8 | 5–17 | Joelho dianteiro recolhe. A perna de trás cruza de modo legível. Cabo próximo ao tronco antes do corte. |
| `ataque_ascendente.kra` | 9 | 2, 2, 3, 4, 4, 2, 5, 6, 9 | 5–17 | Transferir peso dos joelhos à mão, com rosto levemente inclinado na recuperação. Fazer variante de apoio no ar. |
| `ataque_descendente.kra` | 10 | 2, 2, 3, 4, 3, 3, 5, 5, 5, 6 | 5–17 | Preparar com joelhos separados e desenhar a extensão vertical do braço antes de o manto cair. |
| `ataque_baixo.kra` | 9 | 2, 2, 3, 4, 4, 2, 5, 6, 9 | 5–17 | Flexão curta com solas plantadas e arrasto de tecido. |
| `rebote.kra` | 5 | 1, 3, 4, 5, 6 | Marcador no impacto | Joelhos sobem em fases diferentes, lâmina recolhe e a fita fica para trás. |

Para os rastros dedicados, produza `rastro_horizontal.kra`, `rastro_ascendente.kra` e `rastro_descendente.kra`, também a **640 × 640 px** com pivô **328, 628 px**, quatro PNGs por direção para entrada, gume definido, saída e fragmentos. Durações em ticks **2, 2, 2, 2** a partir da abertura do contato. Registre ponta e base do gume em cada quadro para manter o pigmento preso à ação. Separe veladura e borda clara em camadas para preservar legibilidade em fundos claros.

As ferramentas consultadas foram Game Feel e Performance Optimization. Foi reaproveitada a avaliação de OpenBone e Effekseer da etapa anterior. Krita, Context7 e Serena estavam indisponíveis no ambiente. [Awesome GameDev Agent Skills](https://gamedev-skills.github.io/awesome-gamedev-agent-skills/) · [Animação anterior](../animacao-heroi/README.md) · [Backends de VFX](../vfx/README.md)

## Reproduzir a captura

Com os assets preparados e SDL2 de desenvolvimento, compile `tools/attack_preview.cpp` com C++14. Rode sem argumentos para testar. Passe um caminho PCM para capturar BGRA 720 × 450 a 60 quadros/s na saída padrão, com som estéreo s16le a 48 kHz no arquivo indicado. Para o controle anterior, compile o mesmo roteiro com `PRE142` sobre os headers de 01.41.
