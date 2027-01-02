# Travessia 01.68 · Prólogo jogável

**Novo Jogo** abre a versão silenciosa de 12 segundos e entrega o controle no Limiar com uma dissolução de 0,42 s. Para pular, solte e depois segure **Espaço** ou **Cruz** durante a abertura. O comando usado para pular o vídeo precisa ser solto antes de voltar a saltar. A abertura anterior continua disponível em **Rever abertura**.

| Sala | Percurso |
|---|---|
| Limiar | O início conduz à fenda de treino, ao relevo e ao primeiro descanso. À esquerda, o golpe abre uma parede sólida e permite recolher 15 Marcas na alcova. |
| Passagem | Um vaso permite praticar o ataque antes dos Vigias. Os dois encontros são opcionais e há uma bolsa de 15 Marcas no caminho. |
| Terraço | O banco antecede o terceiro Vigia. O percurso passa pela bacia da cachoeira e apresenta a vista das Ruínas do Silêncio antes do arco da Nascente. |

As três salas pertencem a Ruínas do Silêncio, com IDs de sala estáveis e passagens 901–903. O LDtk conserva nove salas anteriores integralmente. Na Nascente, a chegada e a passagem de retorno usam uma abertura de 48×272 px na parede esquerda, com 51 células alteradas e o piso original preservado. O ponto da inscrição no Terraço foi movido 32 px à esquerda para respeitar a largura física do protagonista.

O jogo carrega os fundos e sprites separados em um banco de 21,4 MiB após descompressão. Foram integradas as 70 colocações, 12 poses do Vigia e os oito eventos ambientais. A água e os Vigias reutilizam sons existentes. A versão de menor custo reduz luzes e emissão de partículas. As dicas aparecem uma por vez e aprendizados persistem no save. **Baixo + Tab** no teclado ou **Baixo + R2** no controle permite reativá-las durante o prólogo.

## Validação

- [Limiar renderizado no executável Windows](limiar-windows.jpg) e [quadros do percurso](percurso.jpg).
- O executável Windows em Wine reproduziu 720 quadros em 12 segundos. O teste de pulo do vídeo manteve o botão pressionado após a transição e confirmou que um novo pressionamento voltou a saltar. Um save da etapa anterior continuou diretamente no Átrio.
- [Execução instrumentada da rota no motor](testes-rota.txt) com caminhada nas seis direções de passagem, salto, parede sólida, alcova, vaso, três Vigias, dano, morte, retorno ao checkpoint, bolsa, fauna, revelação interrompível e recarga do progresso. Um ensaio separado confirmou a derrota do Vigia com golpes comuns. O controle virtual SDL confirmou movimento, salto, ataque e interação.
- A amostra de desenho no Linux teve mediana de 4,51 ms e p95 de 6,43 ms em 432 quadros a 1920×1080, sem os custos de apresentação e de captura. É uma medição de renderização nesse ambiente.
- As regressões de corda, das lojas, dos encontros com NPCs e do save da 1.11 passaram. O PKG foi gerado e passou nas verificações de integridade do OpenOrbis. Desempenho e reprodução em PS4 físico aguardam teste.

## Reproduzir

O importador de arte verifica os hashes, dimensões e limites alfa dos arquivos fornecidos. O importador de mapa aplica a revisão a partir do LDtk anterior à etapa 1.12. As referências e as posições usadas pelo motor estão versionadas ao lado deste relatório.

```sh
python3 tools/prologue-art.py /caminho/para/prologo-extraido
python3 tools/prologue-map.py /caminho/para/Prologo_Candidato.ldtk
```
