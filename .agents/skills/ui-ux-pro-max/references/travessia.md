# Guia nativo do Travessia

| Área | Aplicação no jogo | Como verificar |
| --- | --- | --- |
| Menus e opções | Reaproveite os fluxos de `menus.h` e o kit de `interface.h`. Mantenha foco visível e dê retorno a cada ação disponível. Mostre as legendas do dispositivo ativo. | Percorra a tela por direcional e teclado. Confirme, volte para a tela anterior e confira onde o foco reaparece. Verifique que o símbolo exibido corresponde ao comando real. |
| Controle | Tome `controls.h` como referência para a confirmação, o cancelamento e os estados de entrada. Limite a repetição ao contexto que a exige. | Teste toques, botão mantido, reconexão do DualShock 4 e alternância para teclado no PC. Verifique que o mesmo toque não confirma duas telas. |
| HUD e legibilidade em TV | Preserve a composição do HUD e a regra de barras de vida apenas para chefes. Teste contraste sobre fundos claros e escuros. Combine cor com sinais distintos, como contorno, forma ou texto. | Revise a partir de 1080p e 720p, na distância de jogo. Confira área segura, escala de leitura e ausência de cortes e sobreposições. |
| Diálogos, mapa e diário | Mantenha a hierarquia entre conteúdo, opções e instruções. Teste os acentos do português e textos longos com o kit de fontes existente. | Leia a maior fala, percorra todas as escolhas e confira entradas com estados vazios e preenchidos. |
| Animação e rendimento | Use transições que preservem a leitura e a resposta imediata da entrada. Reaproveite atlas, glifos, superfícies e comportamento de redesenho do motor. | Compare o tempo de desenho antes e depois. A meta de 60 FPS corresponde a 16,67 ms por quadro. Confira no PS4 real e registre a diferença em relação ao PC. |

Os números e padrões do catálogo são referências. Decida tamanhos, espaçamentos e comportamento usando o enquadramento e os controles reais do jogo.
