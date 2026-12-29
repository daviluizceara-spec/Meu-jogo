# Travessia 01.47 · Interface V3

A tela de título, HUD, barras de chefe, pausa, inventário, mapa, habilidades, diário, seleção de save, configurações, diálogos, derrota, vitória e avisos de região são compostos no motor SDL2 em 1920×1080. O pacote forneceu os PNGs originais, o manifesto com dimensões e hashes, os conjuntos de glifos Cormorant Garamond e Lora e as referências de composição. As prévias JPEG foram usadas para revisão. O jogo monta cada tela ao vivo.

O inventário acompanha amuletos e melhorias reais. Habilidades e pré-requisitos vêm do registro da Etapa 11. O mapa usa as salas visitadas e as passagens liberadas do LDtk, com segredos ocultos até a descoberta. O diário usa os pedidos e objetivos registrados e permite abrir os detalhes. O menu de save mostra o único registro jogável suportado, com confirmação antes da substituição. A abertura pode ser revista em **Pausa → Configurações → Rever abertura**. Nenhum inimigo comum recebeu barra de vida.

O importador valida os **28 PNGs** e as **seis fontes**, prepara sprites no tamanho lógico e armazena um cache de fundos. O PC guarda os fundos em resolução lógica integral. O PS4 usa a fotografia do mesmo fundo em 960×540, já alinhada à redução de fundos do motor. Texto, ícones e coordenadas continuam no espaço lógico. As transições e o foco usam o Tweeny existente, com a opção de movimento reduzido.

O MCP confirmou a página Travessia · UI V3. O limite do plano Starter impediu a leitura das camadas restantes. A revisão visual usa o manifesto e as 14 imagens exportadas no pacote. A comparação detalhada com todos os nós do Figma permanece em aberto.

## Verificação

- O teste com controle virtual percorreu título, pausa, mapa, inventário, habilidades, diário, opções, replay da abertura e carregamento. Também confirmou a supressão dos comandos de gameplay durante os menus e a preservação do backup ao reiniciar.
- Os testes de animação e mouse passaram. O SDL escalou a interface para 720p, 1080p e 1600×1000 com letterbox. As capturas das 14 telas usam o renderizador do jogo com estados de teste para apresentar HP, saves, descobertas e fases.
- O teste do Guardião validou as duas fases e confirmou que o HUD dos inimigos comuns não aparece durante gameplay. O teste de campanha verificou saves, as duas rotas, 269 superfícies e 29 transferências direcionais.
- A compilação Windows foi executada pelo Wine em 720p e 1080p com um save existente. Título, mapa, inventário e habilidades foram capturados em execução. O PKG foi compilado com OpenOrbis, passou em 28 verificações e teve seu conteúdo conferido por extração. Instalação, navegação com DualShock 4 físico e FPS do PS4 ainda precisam de teste no console.

- No teste nativo Linux com SDL virtual, a Nascente manteve **59,78 FPS** após aquecimento. A composição do título levou em média **0,72 ms** e o HUD, **0,12 ms**. Os dois fundos em cache ocupam **15,82 MiB** no PC e **3,96 MiB** no perfil do PS4. Esses números medem o ambiente de teste.

## Downloads

- [Executável Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.47-build/docs/ui/v3/Travessia-147.exe)
- [PKG de teste OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.47-build/docs/ui/v3/Travessia-147.pkg)
- [Capturas da implementação](telas.jpg) · [Captura Windows](windows.jpg)
- [Manifesto dos PNGs](../../../ui/v3/manifesto.json) · [Layout de referência](../../../ui/v3/integracao/layout.json)
