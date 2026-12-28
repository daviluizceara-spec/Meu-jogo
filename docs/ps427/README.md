# Travessia 01.27 · Diagnóstico de inicialização no PS4

[Baixar PKG](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.27/docs/ps427/Travessia-127.pkg) · [SHA-256](SHA256.txt)

O relato de CE-34878 após a exibição do título delimita o momento da falha. O código de erro sozinho não identifica sua origem. Na 01.26 o menu compartilhava esse intervalo com uma thread de preparação da região e o dispositivo de áudio. A 01.27 isola essas operações, sem mudar o formato dos saves, o ID do jogo ou o fluxo do Windows.

1. Aguarde 30 segundos no menu sem tocar no controle.
2. Se houver uma partida, use Continuar. Não apague os saves. Na primeira partida, use Novo jogo.
3. Observe se a falha acontece no menu, em 01 (Nascente), em 02 (áudio), na abertura ou ao entrar no jogo. Os avisos de carregamento podem passar rapidamente.
4. Se o sistema permitir gravação em /data, o jogo registra a última tentativa em `/data/Travessia-127.log`. O log é opcional e não inclui dados do perfil.

A região é preparada na thread principal somente depois da escolha. O áudio inicia em seguida. Isso pode aumentar a espera após confirmar. Durante a navegação no menu o PS4 usa a espera nativa do sistema.

[Validação e comparação dos pacotes](pkg.txt) · [Teste SDL Linux](pad.log) · [Sequência do teste](Travessia-127.log)

O teste com TRAV_SERIAL_BOOT usa controle e dispositivos virtuais, aguarda 10 segundos no título, verifica que o áudio ainda está desligado, continua uma partida de teste e confirma região e áudio ativos. A média total inclui a espera deliberada. O teste não executa os drivers do PS4. O PKG foi compilado com OpenOrbis, validado e extraído. Ainda não há reprodução nem confirmação da correção no hardware.
