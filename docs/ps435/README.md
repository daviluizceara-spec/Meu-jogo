# PS4 01.35 · Diagnóstico

[PKG de teste](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.35/docs/ps435/Travessia-135.pkg) · [SHA-256](SHA256.txt)

Teste Continuar se houver uma partida. Não apague seus saves. Na primeira partida, escolha Novo jogo. Esta edição entra direto na sala e mantém a abertura no menu de pausa. A opção de diagnóstico para iniciar sem áudio é segurar L1 ao confirmar no título.

O menu dispensa a animação de escurecimento e redesenha conforme a entrada. Ao sair do título, a imagem é liberada e o fundo antigo do laboratório do Guardião não é carregado. Isso evita duas imagens de 1920 × 1080 × 4 bytes na memória da partida. O PS4 usa o nível reduzido dos efeitos.

Se fechar, informe a última etapa de 01 a 10 ou se a sala chegou a aparecer. Onde houver acesso de escrita, o registro fica em /data/Travessia-135.log e reinicia ao abrir o aplicativo.

[Partida nova](new.txt) e [save de teste](continue.txt) foram exercitados em Linux com SDL e controle virtual. A média geral inclui dez segundos parados no título. [Validação do PKG](pkg.txt) e [leitura dos recursos extraídos](streams.txt) não medem o desempenho nem confirmam a correção do CE-34878 no console.
