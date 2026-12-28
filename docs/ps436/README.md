# PS4 01.36 · Nascente

[Baixar PKG](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.36/docs/ps436/Travessia-136.pkg) · [SHA-256](SHA256.txt)

A etapa 08 passa a ler o terreno calculado durante a criação do pacote pelo mesmo algoritmo do PC. O console deixa de montar uma tela de 2560 × 1920, compactar as linhas e realocar o resultado. A camada 30, usada apenas nessa montagem, também sai do arquivo da Nascente. O novo leitor confere limites e leituras incompletas.

[Testes](terrain.txt) com o arquivo extraído do PKG em Linux. Todas as linhas e pixels coincidiram com a versão de referência, inclusive em 49 posições de câmera. Também foram rejeitados dois arquivos truncados. [Validação do pacote](pkg.txt).

O teste no PS4 continua pendente. A abertura automática permanece desativada nesta edição de diagnóstico. A reprodução pelo menu de pausa e a opção de confirmar com L1 para iniciar sem áudio continuam disponíveis. O último ponto de execução é gravado em /data/Travessia-136.log quando há permissão.
