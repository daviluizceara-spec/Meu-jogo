# Ruínas do Silêncio · Exploração e progressão 01.13

[Windows x64](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/10.5/Travessia-113b.exe) · [PS4 OpenOrbis](https://github.com/daviluizceara-spec/Meu-jogo/raw/refs/heads/main/docs/10.5/Travessia-113.pkg) · [Vídeo com soluções](Travessia-113.mp4) · [LDtk 1.5.3](../../ldtk/) · [Testes](testes.txt) · [SHA-256](SHA256SUMS)

**Windows 01.13b** · O EXE portátil tem 3.630.080 bytes e inclui o LDtk, o áudio, a arte e a SDL2. A versão anterior continua disponível [aqui](Travessia-113.exe). A revisão compacta os dados sem perdas e reserva 8 MiB de pilha. O conteúdo e o formato do salvamento continuam iguais. O PKG permanece na versão 01.13.

Se o Windows mostrar `0xc0000006`, baixe o novo EXE em uma pasta local vazia no disco C, aguarde a conclusão do download e abra-o ali. A mensagem indica falha de leitura de uma página de memória. O código sozinho não identifica o arquivo afetado. A falha relatada não foi reproduzida no Wine.

[Captura da 01.13b no Wine](113b-wine.png) · [Comparação dos oito recursos e testes de percurso](113b-testes.txt)

Para repetir a comparação no Linux, após compilar o EXE na raiz do projeto, execute

```sh
mkdir -p build/test-save
g++ -std=c++14 -O2 -DPORTABLE -Ibuild tools/ruins_test.cpp -o build/113portable
build/113portable
```

Se tiver uma cópia da etapa 10.4 chamada `Ruinas-do-Silencio.ldtk` ao lado do EXE, renomeie-a para carregar a região nova embutida. Para testar edições, copie o [projeto atualizado](../../ldtk/Ruinas-do-Silencio.ldtk) para essa pasta e reinicie o jogo.

**A e D** movem, **Espaço** salta, **K** faz dash, **J** ataca, **W/S** orientam o golpe e **Q** mantido cura. No controle, use direcional ou analógico, Cruz, R1, Quadrado e L2. Pressione **E** ou **cima** no chão perto de uma passagem ou objeto. **F3** ou **Options** mostra os FPS.

![Cais da Nascente antes de ligar a balsa. EXE sob Wine.](windows.png)

O jogo continua o salvamento da 01.12 em `%APPDATA%\Travessia\Greybox` ou no contêiner PS4 `RUINASGB`. Os novos registros são da versão 01.13. Para alternar versões no PC, guarde uma cópia dos dois arquivos de progresso antes de jogar. Uma vitória já registrada concede o benefício do chefe ao carregar.

## Como avaliar a região

No alto, observe as prateleiras e procure a presilha. É possível chegar ao chefe sem vencer inimigos comuns. Por baixo, a descida leva a um confronto com as duas espécies. Dá para recuar e trocar de rota. Basta cumprir um dos dois objetivos. Os desafios, segredos e atalhos são opcionais.

<details>
<summary>Auditoria por sala e soluções dos desvios</summary>

| Sala | Problema observado na 01.12 | Mudança e função no percurso |
| --- | --- | --- |
| A · Nascente | Depois da bifurcação, faltava motivo para voltar. | O cais inativo antecipa uma ligação distante. O guincho selado dá acesso ao reservatório elevado depois da vitória. |
| B · Átrio | A subida repetia saltos sobre prateleiras. | O carrilhão oferece uma linha de precisão ao lado do caminho normal. O banco serve de ponto de partida para repetir a tentativa. |
| C · Ponte | A patrulha concentrava a atenção no piso superior. | O arco marca a travessia. Abaixo do lado leste, um ressonador recompensa quem desce para investigar. A escada oeste encurta o retorno ao Átrio. |
| D · Abismo | Era fácil perder a orientação nos patamares sucessivos. | O vão alto tem duas margens marcadas e um desafio de voo com apoio de recuperação abaixo. A queda 05 continua em sentido único. |
| E · Arquivo | A presilha e a saída escondida competiam pela atenção. | As estantes marcam a subida até o objetivo. O brilho discreto na parede leste aponta para o Jardim. Ao soltar a presilha, a abertura do Santuário é confirmada. |
| F · Canal | A fonte perdia utilidade com o Lume cheio. | O vidro além da fonte oferece uma melhoria permanente. Três novos apoios elevados deixam escolher por onde cruzar o espaço de Nácar. |
| G · Jardim | A visita costumava acabar após pegar a pena. | As raízes assinalam a descida ao mecanismo independente. A passagem para a Ponte serve de retorno à região alta mesmo após a vitória. |
| H · Coro | A saída repetia a escada do Átrio. | Tubos marcam o espaço da dupla. A subida de saída conduz a saltos laterais mais longos. A vitória confirma a abertura do Santuário. |
| I · Vigília | A sala funcionava sobretudo como banco antes do chefe. | A lanterna identifica o descanso. No patamar oeste, a balsa transforma a sala em um acesso direto à Nascente. |
| J · Santuário | Vencer apenas reabria o piso. | A vitória concede um segundo dash no ar e destrava o guincho da Nascente. As duas saídas voltam a funcionar. |

![Planta dos novos percursos](../../ldtk/Planta.png)

### Quatro segredos

1. **Jardim.** Investigue a seda na parede leste do Arquivo. A pena no alto aumenta a vida máxima em uma unidade.
2. **Veio de vidro.** Siga para oeste no Canal, passe pela cascata e corte o cristal além da fonte. A duração da cura cai de 0,70 para 0,50 segundo, com o mesmo custo.
3. **Eco.** Desça ao vão leste sob a Ponte. Acerte o ressonador com um golpe ascendente. A derrota de cada inimigo comum passa a conceder duas unidades adicionais de Lume, até o limite do medidor.
4. **Reservatório.** Depois do Guardião, volte ao guincho a leste da Nascente. Suba e alcance a varanda à esquerda. A pluma de pedra acrescenta uma unidade de vida. As duas penas podem ser coletadas em qualquer ordem.

### Três atalhos e dois desafios

- Acione a escada **14** na Ponte, as raízes **15** no fundo do Jardim e a **balsa** na Vigília. A primeira interação no cais ativa o serviço. A segunda faz a travessia. Os três caminhos funcionam nos dois sentidos e permanecem abertos.
- **Carrilhão.** Ative o badalo perto do banco do Átrio e pouse nos três sinos na ordem indicada pelos pontos em até 16 segundos. O círculo marca o próximo alvo. A partir daí, descansar enche todo o Lume.
- **Voo da fenda.** Ative a marca na margem oeste do vão alto do Abismo e chegue à outra margem em um único salto com dash aéreo. A recarga do dash cai de 39 para 29 passos de simulação, de 325 para cerca de 242 ms.

</details>

## Validação

- Os [testes de percurso](../../tools/ruins_test.cpp) usaram a física do jogo em 278 patamares. Verificaram separadamente a câmara isolada, as 29 travessias direcionadas, as nove tentativas bloqueadas ou de sentido único e a balsa. As [partidas por comandos](../../tools/ruins_route.h) venceram pelas duas rotas, repetiram os desafios após falha, inverteram a ordem das penas e concluíram o objetivo restante depois da vitória.
- O grafo de progressão inclui o setor do reservatório e os 13 indicadores persistentes. Dos 32.960 estados alcançáveis, todos permitem voltar à Nascente, chegar ao Santuário e obter todas as melhorias. A análise do grafo considera os objetivos locais executáveis. Os testes físicos e as partidas por comandos verificam essa premissa separadamente.
- A suíte Linux com SDL2 passou nos 12 programas. A vida dos inimigos comuns não muda a imagem do jogo. Só o Guardião tem barra. O EXE abriu no Wine com o perfil antigo. O PKG MOVE02601 teve 28 verificações de integridade e assinatura aprovadas.
- Meta de 60 FPS e simulação a 120 Hz. No teste de três segundos com controle virtual, o programa registrou 55,66 FPS durante a geração do vídeo e 59,90 FPS em execução isolada. Na medição isolada do desenho em 1080p, o maior p95 por sala foi 8,88 ms e o pico foi 15,75 ms. A amostragem cobre um quadro a cada 12 fora das transições e exclui apresentação, lógica e áudio. Há contenção de CPU ao gravar e testar simultaneamente. Faltam medições no Windows nativo e no PS4 físico.
- O vídeo reúne trechos da partida automatizada com os desvios. A avaliação de conforto, legibilidade e dificuldade continua aberta. Os cenários são provisórios. Os pontos **Reserva** do LDtk ficam invisíveis e sem ações.

Para reproduzir, siga [Compilar e testar](../../README.md#compilar-e-testar). Execute `bash tools/ruins-preview.sh bench` isoladamente para medir o desenho.
