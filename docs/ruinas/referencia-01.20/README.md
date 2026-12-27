# Ruínas do Silêncio · referência anterior à integração

A versão f12a251 usa o cenário da Nascente 01.20 e nove salas com gráficos provisórios. Estas medições servem para comparar versões. A arte do novo pacote ainda não participa destes testes.

- [Salas e destinos LDtk](layout.log) com 15 conexões e 29 sentidos transitáveis.
- [Rotas](routes.log) com as duas aproximações ao Guardião, 278 superfícies, progressão, caminhos opcionais, salvamento e retornos.
- [Renderização por sala](before.log) em 1920 × 1080. Tempos de CPU em Linux, sem apresentação na tela. A cobertura opaca detecta pixels sem preenchimento e precisa ser complementada por inspeção visual das emendas.

A imagem segue a ordem A–J do LDtk, da esquerda para a direita. Cada quadro usa o oitavo arquivo de sua sala em ordem alfabética com sufixo `-0000.ppm`.

![Referência da versão 01.20](salas.jpg)

## Reprodução

Na raiz do projeto com os recursos de execução preparados, compile com C++14 e otimização `-O3`. O teste de rotas escreve apenas em uma pasta de teste isolada neste exemplo.

```sh
out=$(mktemp -d)
mkdir -p "$out/build/test-save" "$out/views"
ln -s "$PWD/assets" "$PWD/ldtk" "$out/"
for name in ruins_layout ruins_test region_views; do
    g++ -O3 -std=c++14 "tools/$name.cpp" -o "$out/$name" || exit 1
done
(cd "$out" && ./ruins_layout && ./ruins_test && ./region_views views)
```

O argumento `views` é opcional. Sem ele, o teste mede a renderização sem gravar as miniaturas. As coordenadas são pontos de inspeção estáticos, incluindo os estados inicial e completo de progresso nos pontos de interesse. A simulação independente em `ruins_test` verifica os percursos reais.
