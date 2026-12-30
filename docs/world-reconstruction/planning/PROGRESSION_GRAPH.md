# Grafo de progressão e prevenção de bloqueios

Esta proposta mantém as concessões e os efeitos existentes. A lista abaixo separa a estrutura testada na auditoria das extensões que ainda precisam de protótipo físico. [Base jogável e testes](../WORLD_CONNECTIONS.md)

## Dependências atuais preservadas

```mermaid
flowchart TD
    START["A · controle básico"] --> DASH["Fio em A ou pedestal em D · Dash"]
    START --> HIGH["Rota alta · B → E → C"]
    START --> LOW["Rota baixa · F → D → H → I"]
    HIGH --> PIN["Presilha em E"]
    LOW --> PAIR["Vencer a dupla no Coro"]
    PIN --> OPEN["Presilha ou Coro abre 11/12"]
    PAIR --> OPEN
    OPEN --> J["Santuário · Guardião"]
    J --> WIN["Vitória persistente"]
    PIN --> DIR["Cortes direcionais"]
    LOW -->|"marca de calcário em D"| DIR
    DIR -->|"atingir ressonador em C"| ECHO["Pogo e Eco"]
    START -->|"Carrilhão em B"| WALL["Técnica de parede e reserva de Lume"]
    DASH -->|"Voo da Fenda em D"| WIND["Amuleto Vento"]
    WIN --> DOUBLE["Segundo dash aéreo e guincho em A"]
    WIN -.-> K["Proposta · fronteira K → Delta"]
    WIN -.-> M["Proposta · fronteira M → Bosque"]
```

- **Entrada.** Movimento, salto, corte horizontal, cura, cinco penas e quatro espaços de Lume. O Fio em A é a primeira oportunidade de Dash, o pedestal em D a redundância. A abertura por Presilha e a abertura por Coro continuam dois caminhos independentes. Vitória gravada também mantém abertas 11/12 em saves existentes.
- **Corte e movimento.** A Presilha abre as duas entradas do Santuário e concede cortes direcionais. A marca de calcário em D concede os cortes, sem abrir 11/12. Com corte ascendente em C o ressonador libera pogo e Eco. B concede deslize/salto de parede e reserva de Lume via Carrilhão, sem requisito para a rota normal. D concede Vento via Voo da Fenda com Dash. Em 10, D → I exige Dash, com retorno livre. 05 continua apenas B → D.
- **Saúde, equipamento e segredos.** Vidro em F conserva sua cura acelerada enquanto ativo, pena de G conserva sua vida máxima adicional, reservatório de A conserva a segunda pena e a ordem de coleta livre. Eco entrega Lume conforme seu efeito existente. Nenhum dos quatro segredos ou dos dois desafios é exigido para abrir J.
- **Travessia e descanso.** Escada 14 abre em C, raízes 15 em G, balsa abre em I, guincho de A libera após Vitória. Descansos A, B e I persistem. Morrer em campo retorna ao descanso conforme a regra atual; morrer na arena retorna ao limiar. Encerrar, salvar ou voltar de outro território não altera as flags de desbloqueio.

## Proposta de fronteiras e atalhos

| Ação ou aresta | Condição prevista | Prova de retorno que o protótipo deve demonstrar |
|---|---|---|
| 16 / 18 / 20 / 22 / 23 | Livre em ambos os lados, uma vez no ponto de origem | K, L, M, N e O sempre têm sua entrada livre como retorno. Cada acesso usa terreno normal. |
| 17 em D, 19 em D, 24 em K | Trava individual acionada do lado indicado, persistente e bilateral | D tem 06/07 e o corredor de H; K tem 16. Nenhuma trava precisa de si mesma para ser acionada. |
| 21 · J ↔ M | Vitória nos dois lados | J recupera 11/12 e M mantém 20. Visitar M antes não dá acesso a J ou a um novo bioma. |
| T01/T02 | Vitória persistente, acesso bilateral | K/M voltam a F/I. Os primeiros pátios do Delta/Bosque deixam a boca de volta visível e oferecem uma posição segura e descanso. |
| T03/T04 | Dash simples, já concedido pela Vitória para quem chega legalmente com um save da campanha | A mesma faixa transitável permite ida e volta, mais uma saída por outro bioma. Projetar sem depender de segundo Dash, pogo ou salto de parede. |
| T05 | Alavanca na crista do Bosque, persistente | Bosque e Delta já são alcançáveis pelas duas fronteiras; o conduto direto reduz o tempo de retorno. |

**Degraus de habilidade.** Movimento básico basta para alcançar a primeira fonte de Dash e as áreas de retorno. Desenhar as duas rotas normais para o conjunto de partida mais Dash conhecido, disponível em ambas, sem exigir parede, pogo, Vida adicional ou amuletos. O teste de abertura deve incluir o jogador que passa pelo Fio em A: o pedestal continua acessível sem Dash a partir de 06 e antes de qualquer novo salto obrigatório da rota baixa. Na rota alta, tudo antes de um eventual requisito de Dash deve permitir recuar a A. Trechos opcionais podem usar corte ascendente, pogo, parede ou segundo Dash para uma vista, bifurcação ou encurtamento. Distribuir usos com valor em mais de um bioma antes de propor outra técnica. T03/T04 e as rotas centrais futuras não exigem habilidades inéditas.

## Invariantes de projeto

1. **Alcance da Vitória.** A rota alta mantém Presilha sem precisar da dupla. A baixa mantém a dupla sem precisar da Presilha. Passeios entre as duas por 05 ou 07 não podem forçar abandono do progresso já feito. A entrada pela 12 exige o mesmo predicado da 11.
2. **Volta de cada escolha.** Em estado inicial A/B/E/C/D/F/H/I fazem parte de uma malha regressável. B → D tem retorno indireto por F → A. G/N voltam por 13/22 após a flag já necessária à entrada. Descer por um local cuja saída exige técnica só depois de vê-la adquirida ou com patamar que permita recuar.
3. **Mudanças monotônicas.** Alavancas, abertura do segredo, Vitória e descoberta técnica não alternam para fechar durante navegação. Equipar ou remover amuletos muda bônus, sem perder os poderes que garantem retorno. Evitar em portas de retorno requisitos consumíveis, temporizadores, participação numa missão ou derrotar um inimigo mais de uma vez.
4. **Estados excepcionalmente perigosos.** Morte/troca de save durante fade; salvação com checkpoint removido; carregamento defeituoso após Vitória; cancelamento de transição; chegada no lado errado de 10; sala de combate com piso ativo fora do duelo. Testar retorno seguro antes e depois de cada mudança, sem gravar uma travessia não confirmada como concluída.
5. **Prova em duas escalas.** No grafo abstrato, enumerar estados alcançáveis com portas, habilidades e flags, e conferir acesso a um descanso, retorno às Ruínas e ambos os lados de cada fronteira quando aplicável. Depois reproduzir com física e câmera: início limpo, rotas alta e baixa, atalhos abertos e fechados, 05 sem volta direta, Dash ausente em 10, quebra de 13, balsa, pós-chefe, salvamentos A/B/I e falha de carga. O alcance modelado presume suportes e largura suficientes; essa parte continua por provar no protótipo.

**Checagem do plano nesta etapa.** A partir das 29 direções extraídas do LDtk atual, modelei as travas existentes, as propostas, balsa e as fronteiras. A busca visitou **20.800 estados abstratos**. Todos mantiveram rota até A. As duas vitórias sem depender do outro requisito de abertura foram alcançáveis, nenhum bioma externo foi atingido antes da Vitória e os três ficaram acessíveis sem T05. O modelo representa cada bioma externo por um nó e supõe que seus percursos internos e as ações locais planejadas são executáveis. Ele não valida física, combate, saves ou tempo de quadro das áreas propostas.
