---
name: ui-ux-pro-max
description: Consultoria de UI e UX para Travessia, metroidvania nativo em C++/SDL2. Use ao planejar ou revisar menus, HUD, opções, diálogos, mapa, diário, navegação por controle, acessibilidade e legibilidade em TV no PS4 e Windows.
---

# UI/UX Pro Max no Travessia

Use o catálogo local para pesquisar princípios de design e transformar os resultados em critérios verificáveis no jogo. Leia [o guia nativo](references/travessia.md). A [referência oficial](references/upstream.md) documenta o catálogo universal. Para este projeto, siga o fluxo nativo abaixo.

1. Identifique a tela, a ação que o jogador precisa completar e o dispositivo de entrada. Separe propostas de alterações autorizadas.
2. Consulte os domínios `ux`, `style`, `color` e `typography` conforme a necessidade. Execute a busca em texto, da raiz do repositório:

   ```sh
   python3 -B .agents/skills/ui-ux-pro-max/scripts/search.py "keyboard navigation visible focus predictable back" --domain ux --max-results 4
   ```

3. Traduza resultados aplicáveis para o kit SDL2 em uso, como foco visível, ordem de navegação, contraste, agrupamento visual, hierarquia tipográfica e resposta a ações.
4. Preserve a identidade visual aprovada e use os recursos existentes. Verifique o efeito em tela cheia, com controle e à distância típica de uma TV.

Use C++/SDL2 e os recursos de interface do Travessia para qualquer implementação autorizada. Evite HTML, CSS, React, exportações web, dependências de interface externas e recomendações de stacks do catálogo. A pesquisa fica no ambiente de desenvolvimento. Consulte o guia para critérios de validação em Windows e PS4.
