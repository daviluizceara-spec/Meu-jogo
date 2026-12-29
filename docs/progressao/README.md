# Etapa 11 · Progressão e descobertas

Uma jornada nova começa com o salto, o corte horizontal, a cura, cinco penas e quatro espaços de Lume. Até encontrar os cortes direcionais, segurar cima ou baixo durante o ataque produz o corte horizontal. Os comandos descobertos usam a mesma física e a mesma temporização da versão anterior.

| Descoberta | Onde encontrar | Efeito |
|---|---|---|
| Passo da Corrente | Marco depois dos primeiros saltos da Nascente. O pedestal do Impulso é uma segunda oportunidade. | Dash no chão e no ar. Libera a travessia curta do Abismo para a Vigília. |
| Cortes da Presilha | Presilha do Arquivo ou marca do calcário no Abismo inferior. | Ataques para cima e para baixo. O corte ascendente alcança o Ressonador. |
| Âncora do Sino | Desafio dos três sinos no Átrio. | Deslizar e saltar de paredes. O mesmo desafio aumenta a reserva de Lume de quatro para seis e enche a reserva nos descansos. |
| Retorno do Eco | Ressonador sob a Ponte, atingido com um corte ascendente. | Rebote em um alvo abaixo durante a queda. A descoberta também concede o amuleto Eco. |
| Selo do Guardião | Vitória no Santuário. | Segundo dash aéreo e acesso ao elevador da Nascente. |

A travessia curta do Abismo exige o dash na ida. A volta pela Vigília continua aberta. Arquivo e Coro podem liberar o Santuário por caminhos diferentes. Os desenhos de terreno e os links do LDtk foram reaproveitados.

Vento da Fenda, Vidro Ressonante e Eco da Ponte entram equipados quando encontrados. Eles podem ser guardados e reequipados em **Pausa → Relíquias**. Vento recarrega o dash mais cedo, Vidro acelera a cura e Eco devolve Lume ao derrotar inimigos comuns. As duas penas opcionais aumentam a vida máxima com os valores de `abilities.h`. A capacidade e os amuletos formam a base para futuras técnicas de Lume.

## Arquitetura

[Registro de habilidades](../../abilities.h) concentra identificação, dependências, categoria, descrição e configuração de vida e Lume. [Descobertas, concessões e portões](../../progression.h) ligam esse registro aos pontos existentes. O combate e a física consultam a mesma máscara. O laboratório tem a opção **Técnicas** para habilitar temporariamente os movimentos em testes. Essa opção fica fora do salvamento. A descoberta usa ícone próprio, animação do cartão e partículas nativas no renderizador CPU. [Avaliação dos backends de VFX](../vfx/README.md)

O formato 16 mantém dois registros alternados de 20 bytes, com checksum, sala de descanso, salas visitadas, 13 flags da região e 17 bits narrativos. A versão grava a descoberta e o estado de equipamento no campo de formato. Registros antigos preservam dash, parede, cortes direcionais e seis espaços de Lume. A migração é gravada no próximo salvamento bem-sucedido. O reinício explícito cria a campanha com as técnicas bloqueadas.

## Verificação

- As duas rotas foram percorridas com saves novos até a vitória. Uma verificação de dependências encontrou **108.240 estados alcançáveis**, com caminho de retorno à Nascente, ao Santuário, ao reservatório e à coleta dos prêmios. A geometria foi verificada em **269 superfícies** e as **29 transições direcionais** passaram. As rotas físicas foram testadas separadamente da verificação do grafo.
- O ensaio de habilidades validou a chegada à primeira descoberta usando só movimento básico, o primeiro dash, a persistência, a passagem selada, o salto na parede, o rebote único, os amuletos, o modo de depuração e a migração de saves. Passaram também os testes de NPCs, destruição, interface e combate.
- A build Windows incorporou 29 recursos, abertura e legendas conferidos. O PKG passou na inspeção estrutural do OpenOrbis. FPS, áudio e execução seguem pendentes no PS4 físico.

[Captura da descoberta na Nascente](descoberta.jpg)

O executável final abriu uma jornada nova sob Wine, reproduziu a abertura e entrou na Nascente após o comando de pular. O inventário começa vazio e mostra apenas as técnicas encontradas. O mouse da 01.43 abriu as relíquias a partir da pausa. [Nascente no executável Windows](windows.jpg) · [Relíquias de um save novo](reliquias.jpg)
