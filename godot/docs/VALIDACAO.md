# Validação do protótipo

A suíte rodou na janela do Godot 4.7.2 com Compatibility em 1280 × 720. Verificou a abertura e a devolução dos controles, o diálogo ramificado, o descanso, a altura variável do pulo (84 e 295 unidades), os comandos injetados de teclado, controle e toque, o dash bloqueado no início, a descoberta da habilidade, o acerto da espada, o dano do Casco, a cura e a releitura do checkpoint e dos dados de progresso.

O teste usou Mesa llvmpipe, com renderização por software. A leitura no fim da suíte foi de 18 FPS, com simulação configurada para 120 Hz. O pico de RSS do processo foi de 323 MiB. Essa leitura inclui uma execução de teste com captura de imagens. O desempenho no i3-4160 e no POCO X7 Pro continua pendente de medição.

Para repetir, use `godot --path godot -- --verify --touch` com um diretório de dados novo. `TRAVESSIA_EVIDENCE` define o diretório de saída das capturas.

## Capturas em execução

[Abertura](capturas/01-abertura.jpg) · [Nascente](capturas/02-nascente.jpg) · [Peregrino](capturas/03-peregrino.jpg) · [Controles de toque](capturas/04-toque.jpg) · [Combate](capturas/05-combate.jpg)

## Limites do protótipo

A abertura em cena serve ao protótipo. A abertura da campanha e o áudio definitivo ficam para integração posterior. As poses pintadas existentes usam SpriteFrames e o AnimationPlayer controla eventos de combate e a abertura. AnimationTree e Skeleton2D ficam para quando houver animações que se beneficiem de mistura ou rig. As saídas, a balsa e o guincho preservam seus marcadores para a futura migração da campanha. O save local usa um formato próprio e a progressão das outras salas permanece na versão SDL2.

## Compilações

O executável Windows x64 contém o PCK embutido. O Godot carregou o pacote distribuído a partir de um diretório vazio. A inicialização do executável pelo Wine não pôde ser confirmada neste ambiente. O APK ARM64 foi alinhado e teve as assinaturas v2 e v3 verificadas por `apksigner`. A instalação e a execução no POCO X7 Pro ainda precisam de teste físico.
