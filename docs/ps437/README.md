# Travessia 01.37 · Desempenho no PS4

[Baixar PKG](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.37/docs/ps437/Travessia-137.pkg) · [SHA-256](SHA256.txt)

A edição de console mantém o quadro em 1920 × 1080. Ela usa iluminação em uma malha mais grossa, remove a gradação que percorria o quadro inteiro e mantém a tonalidade das camadas. Também dispensa reflexos, sombras dinâmicas, brilho e algumas camadas de névoa sobrepostas. A conversão direta de cores para a superfície SDL é usada quando o formato e as dimensões são compatíveis. O Windows continua com seu perfil gráfico.

O painel vem ativo. Options alterna sua visibilidade. CPU mede entrada, simulação e áudio, Cena mede desenho e TV mede cópia e espera pela apresentação. Para comparar com os 8 FPS da 01.36, aguarde alguns segundos dentro da Nascente e anote os quatro valores. A edição mantém a abertura automática desativada, com reprodução pelo menu de pausa.

O teste em Linux comparou a conversão com SDL e mediu a cena em 90 quadros por ensaio na Nascente, no Canal e no Coro. Na primeira comparação da Nascente, a mediana caiu de 10,30 para 8,02 ms. Os tempos de desenho excluem a apresentação. Consulte as [medições](benchmark.txt), a [validação do pacote](pkg.txt) e a [comparação do terreno extraído](terrain.txt). O desempenho no console ainda precisa ser medido.
