# Travessia 01.39 · Etapa 8

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.39/docs/interativos/Travessia-139.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/tags/v01.39/docs/interativos/Travessia-139.pkg)

## Interface

A [vida do protagonista](hud.jpg), a [barra do Guardião](guardiao.jpg) e o [menu de pausa](pausa.jpg) recuperam o visual da 01.37. O menu mantém a entrada para Relíquias. Os outros componentes continuam com a identidade visual da 01.38.

## Integração

- Os 48 PNGs do pacote foram conferidos por hash, dimensões, canal alfa e caixa visível. Os nove PNGs reaproveitados são idênticos aos arquivos já presentes em `arte/regiao`. O conversor valida o manifesto, mantém o pivot entre poses e empacota o banco INT8, incluindo três recortes de fragmentos da parede de calcário. O renderizador ajusta o tom dessa parede ao Arquivo sem editar os arquivos fornecidos.
- Quatorze objetos e plantas usam superfícies do LDtk em seis salas. A vegetação dobra ao contato e perde a folhagem sob golpes válidos. Urnas, caixas e rochas têm resistência, recoil, pose de dano e ruptura com fragmentos. Objetos e plantas voltam ao estado inicial quando a sala é recarregada.
- A passagem secreta 13 usa [calcário pelo Arquivo](parede-arquivo.jpg) e [raízes pelo Jardim](parede-jardim.jpg). A colisão temporária sai na ruptura. A descoberta reaproveita o sinal `Discovered` e abre os dois lados, inclusive ao carregar saves anteriores. A malha do LDtk e a topologia das salas permanecem iguais.
- Os sinos respondem ao desafio existente, as trepadeiras usam o pivô superior e a luminária do Arquivo acompanha a luz. Água e poeira reaproveitam os sistemas existentes. A estante permanece decorativa.
- Os golpes seguem a lâmina de combate. Cada alvo recebe um impacto por ataque, sem conceder Lume. Os fragmentos usam o pool nativo e só desenham dentro da tela. O Effekseer não foi integrado. O pacote não inclui efeitos desse formato e o renderizador segue com SDL2 na CPU.

A parede de xisto está validada e no atlas, mas espera uma abertura compatível. A região atual possui uma única passagem secreta, com dois acessos.

## Evidências

- Nascente [intacta](nascente-intacto.jpg), [danificada](nascente-danificado.jpg) e [com fragmentos](nascente-ruptura.jpg).
- Vegetação [dobrada](grama-dobrada.jpg) e [cortada](grama-cortada.jpg).
- Rupturas no [Arquivo](arquivo-ruptura.jpg) e no [Jardim](jardim-ruptura.jpg).
- [Interações e persistência](teste.txt), [regressão de rotas e saves](regressao.txt), [recursos do EXE](windows.txt) e [validação estrutural do PKG](ps4.txt).
- As capturas foram produzidas pelo renderizador SDL2 a partir de situações controladas. A versão PS4 ainda precisa de teste de desempenho e estabilidade em hardware.

As fontes artísticas e o manifesto estão em [`arte/interativos`](../../arte/interativos/). Para ajustar as posições editáveis sem reconstruir as salas, altere [`posicoes.json`](../../arte/interativos/posicoes.json) e execute `python3 tools/interativos.py`.
- [Partida em Windows via Wine](windows139.jpg) e [pausa restaurada na mesma build](windows-pausa139.jpg), a 720p.
