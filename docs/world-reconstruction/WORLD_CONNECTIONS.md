# Conexões, atalhos e progressão

As letras são os IDs efetivos no importador e nos registros atuais. O diagrama representa alcance e condições, independentemente das posições aparentes no mapa. A [planta atual de colisão](evidence/intgrid-atual.png) localiza as bocas de passagem.

```mermaid
flowchart LR
  A["A · Nascente"] <-->|01| B["B · Átrio"]
  A <-->|02| F["F · Canal"]
  B <-->|03| E["E · Arquivo"]
  E <-->|04| C["C · Ponte"]
  B -->|05| D["D · Abismo"]
  F <-->|06| D
  C <-->|07| D
  D <-->|08| H["H · Coro"]
  H <-->|09| I["I · Vigília"]
  D -->|10 · dash| I
  I -->|10 · livre| D
  C <-->|11 · Presilha ou Coro| J["J · Santuário"]
  I <-->|12 · Presilha ou Coro| J
  E <-->|13 · parede secreta| G["G · Jardim"]
  B <-->|14 · alavanca em C| C
  G <-->|15 · alavanca em G| C
  A <-.->|Balsa · ativar em I| I
```

| ID | Extremidades no LDtk | Sentido e condição em jogo |
|---:|---|---|
| 01 | A direita ↔ B esquerda | Livre, horizontal |
| 02 | A baixo ↔ F alto | Livre. Queda na ida; saída por cima na volta |
| 03 | B alto ↔ E baixo | Livre |
| 04 | E baixo ↔ C alto | Livre |
| 05 | B direita → D esquerda | Somente saída em B; chegada em D sem retorno pelo mesmo recorte |
| 06 | F direita ↔ D esquerda | Livre |
| 07 | C baixo ↔ D alto | Livre. Permite trocar de rota nas duas direções |
| 08 | D direita ↔ H esquerda | Livre |
| 09 | H alto ↔ I baixo | Livre |
| 10 | D direita ↔ I esquerda | **Dash só D → I**. No LDtk aparece livre; a exigência vem de `Progression::gates` |
| 11 | C direita ↔ J esquerda | Presilha em E, dupla do Coro vencida ou flag Vitória já gravada |
| 12 | I alto ↔ J baixo | Mesma condição de 11 |
| 13 | E direita ↔ G esquerda | Entrada oculta. Barreira destrutível; um único flag registra a abertura e remove a barreira dos dois lados |
| 14 | B direita ↔ C esquerda | Escada liberada pela alavanca em C |
| 15 | C alto ↔ G baixo | Raízes liberadas pela alavanca no fundo de G |

**15 passagens, 29 direções.** A balsa I ↔ A é um terceiro atalho desbloqueável. No cais de I, a primeira interação habilita o serviço e a seguinte atravessa. O guincho/retorno atravessa setores da própria Nascente e depende da Vitória para subir. O limiar de J inicia uma variante local da arena; a derrota do chefe retorna ao platô em J. Nenhum deles é passagem adicional no LDtk.

## Sequências reais e pontos de decisão

- **Alta · A → B → E → C → J.** Presilha em E. O foco é ascensão, exploração em estantes e travessia da Ponte. Véspera está em C; a vitória sobre inimigos comuns é dispensável para abrir J.
- **Baixa · A → F → D → H → I → J.** O aqueduto e a fenda conduzem ao encontro duplo. Vencer Véspera e Nácar em H ativa seu contrapeso e abre J. A Vigília é a pausa antes do chefe.
- **Mistas.** 05 permite cair da rota alta para D; 07 devolve a C. Depois de habilitar qualquer entrada de J, 10 dá acesso curto ao lado de I e a 12. Depois de 14 e 15 é possível abandonar as escadas longas da primeira visita. A topologia tem ciclos e caminhos de retorno. A sensação de linearidade é maior dentro das salas e no trecho obrigatório F–D para quem escolhe a rota baixa. Investigar legibilidade e opções locais antes de adicionar ligações.
- **Pontos de atenção.** A chegada unidirecional 05 precisa apontar para uma saída alternativa legível. A entrada 10 deve comunicar a exigência na ida e o retorno livre. Alavancas 14 e 15 precisam parecer mecanismos conectados ao lado que abrem. No Coro, manter a leitura do estado dos dois inimigos como condição de entrada. A sala I precisa continuar funcionando como descanso e cruzamento.

## Segredos, técnicas e recompensas

| Local | Condição e benefício |
|---|---|
| A · Fio da corrente | Inspeção revela o Dash terrestre e aéreo. A nova partida começa com movimento, salto, corte horizontal, cura, cinco penas e quatro espaços de Lume. |
| B · Carrilhão | Três pousos na ordem em 16 s. Libera deslizar/saltar na parede, amplia o Lume de 4 a 6 e enche a reserva ao descansar. Opcional. |
| C · Eco | Descer abaixo da Ponte e atingir o ressonador com corte ascendente. Libera pogo e o amuleto Eco. Com Eco ativo, inimigos comuns vencidos rendem duas unidades extras de Lume. |
| D · Fenda | O pedestal oferece segunda chance de aprender Dash e é a partida da prova. Pousar no alvo em até 4 s com dash aéreo durante o salto concede o amuleto Vento, que reduz a recarga. A marca de calcário em D é a alternativa à Presilha para aprender cortes direcionais, sem abrir J por si só. |
| E · Presilha e seda | A Presilha abre J e concede cortes direcionais. A seda disfarça a passagem 13. A parede que bloqueia 13 é interativa e o estado aberto persiste. |
| F · Vidro e fonte | Fonte repõe Lume. Acertar o cristal no extremo oeste concede Vidro, que reduz o tempo de cura enquanto equipado. Não é necessário para alcançar D. |
| G · Pena e raízes | O segredo do Jardim dá uma pena de vida máxima e acesso à alavanca 15. Nenhum é exigido pelo Guardião. |
| J → A · Reservatório | Vitória concede segundo dash aéreo e destrava o guincho da Nascente. A varanda alta contém a segunda pena. A coleta pode ocorrer antes ou depois da pena do Jardim. |

Os quatro segredos de exploração são Jardim/pena, Vidro, Eco e reservatório/pluma. Os dois desafios de movimento são Carrilhão e Voo da Fenda. Vento, Vidro e Eco pertencem ao sistema de equipamentos existente. Descansos ficam em **A, B e I**; recarregam a vida e salvam. O jogo grava progresso também em concessões, descoberta e eventos persistentes. Morte normal retorna ao descanso; durante duelo usa o limiar do Santuário.

## Missões e pontos fora do LDtk

| NPC | Sala e missão | Outros pontos a preservar |
|---|---|---|
| Peregrino Velado | A · Ecos do Passado | Registro em E. Fragmento de memória |
| Arquivista | E · Registros Perdidos | Registros em B, C e H. Amuleto da Memória |
| Jardineira do Silêncio | G · Sementes Esquecidas | Sementes em A, F e G. Frasco Florido |
| Barqueiro Sem Nome | I · A Travessia | Marcas de corrente em C e F. Mapa das Correntes |

Todos usam coordenadas em [story.h](../../story.h), com diálogos e condições em [npc_data.h](../../npc_data.h). Os pontos `Reserva` do editor são marcações de produção. Não há missão ou cone de diálogo conectado automaticamente a esses pontos. O mapa do usuário e as visitas persistentes dependem da identidade das salas.

## Evidência de validação

- O [ensaio de transições atual](evidence/transitions-linux.txt) percorreu as **29 direções**, verificou nove bloqueios/sentidos únicos e mostrou manutenção de contexto durante queda, salto e dash nas variantes cobertas. Nas variantes abertas o teste habilita os flags; ele não equivale a uma campanha nova.
- Os [testes de habilidades](evidence/abilities-linux.txt) cobriram a primeira descoberta com movimento básico, o portão de habilidade, pogo e migração. Veja a [progressão de campanha](../progressao/README.md) para o histórico da suíte e o [ensaio atual de rotas](evidence/routes-linux.txt) para a reexecução desta etapa.
- O importador exige `Collision` e `Pontos`, valida referências de chegada e compacta o IntGrid sem converter plataformas em sólidos. Câmera, transição e progresso são responsabilidades separadas. [Importador](../../ldtk.h) · [Transição](../../passage.h) · [Progresso](../../journey.h) · [Habilidades](../../progression.h) · [Save](../../journal.h)
