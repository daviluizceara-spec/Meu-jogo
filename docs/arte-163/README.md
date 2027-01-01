# Travessia 01.63 · Revisão artística Lua

[Capturas das dez salas](salas.jpg) · [Interfaces V3](interfaces.jpg) · [Combate](combate.jpg) · [Capturas individuais](capturas/) · [Compilações e verificação](https://github.com/daviluizceara-spec/Meu-jogo/releases/tag/v01.63-arte)

A revisão usa 368 sprites do pacote e os oito fundos. O importador verificou dimensões, limites alfa, pivôs e SHA-256 de todos os 494 sprites e referências às 92 sequências. A versão usa recortes de sprites, camadas de cenário separadas e os pontos de contato do LDtk. A geometria, a progressão, as cinematográficas, o áudio e as fontes V3 permanecem iguais aos da 01.62.

- Nascente e Canal usam calcário, aquedutos e água animada. Átrio, Arquivo e Coro têm silhuetas distintas de sinos, estantes e vitrais. Ponte e Abismo usam xisto com fundações escuras. Jardim usa raízes e folhagem. Vigília e Santuário usam arquitetura cerimonial. O Colosso e os outros locais especiais mantêm seus elementos próprios.
- As fases do Guardião usam as novas poses e efeitos nos tempos existentes. O primeiro ataque horizontal, o ascendente e o mergulho usam as sequências do pacote. Variantes de combo, carga e contra-ataque sem quadros próprios conservam as poses articuladas 2D. Casco, Saltador e Esporídeo continuam no encontro isolado existente.
- Os quatro NPCs usam novos sprites e retratos. A interface V3 mantém tipografia, hierarquia e navegação, com novos fundos, ornamentos, ícones, HUD e barra do chefe. As variantes sem função no jogo atual ficam fora da build.

## Resultados

- Renderização real pelo compositor C++/SDL2 nas dez salas e passagem pelo pré-carregamento das 29 direções cadastradas. O ensaio de passagens testa o carregamento e a chegada a partir das coordenadas do LDtk. As rotas completas com entrada manual ficam para avaliação em jogo.
- Os testes de combos, dos três inimigos, das duas fases, da recompensa do Guardião, da V3 e das missões dos quatro NPCs passaram. A navegação de diálogo foi testada com controle SDL virtual. A auditoria de alcance identifica a mesma falha do Canal na 01.62 e na 01.63. A contagem antiga de objetos interativos também falha nas duas versões. A geometria e o inventário de entidades da campanha ficaram intactos. [Registro](testes.txt)
- Na máquina Linux de teste, o P95 nas sete cenas comparáveis ficou entre **6,96 e 11,62 ms**, conforme o roteiro. Nascente caiu de 11,07 para 8,86 ms e Jardim de 12,69 para 9,13 ms, enquanto Canal subiu de 6,18 para 8,66 ms. Coro teve dois quadros acima de 16,67 ms, com pico de 27,07 ms. O banco compartilhado Lua ocupa cerca de 40 MiB decodificado e o maior pacote regional observado cerca de 44,5 MiB. A chegada mais lenta no roteiro de transições levou 154 ms. [Comparativo](comparativo.txt) · [Medições por sala](renderizacao.txt)
- O EXE x64 abriu no Wine, carregou o save no Santuário e entrou no encontro. O PKG passou nas 28 verificações do OpenOrbis. FPS e estabilidade no PS4 físico ainda precisam ser medidos. [SHA-256](sha256.txt)

Para reproduzir a importação, execute `python3 tools/lua-art.py /caminho/Travessia_18_Exploracao_V2.zip` em um checkout com os bancos originais gerados conforme os scripts do projeto. Os bancos Lua usados pela build já estão no repositório. `tools/lua_review.cpp` registra as capturas de campanha e os tempos de pré-carregamento com o compositor do jogo.
