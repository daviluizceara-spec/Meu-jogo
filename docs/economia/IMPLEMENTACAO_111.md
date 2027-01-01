# Travessia 01.67 · Economia e habitantes

## Onde testar

| Sala | Habitante | Interação |
|---|---|---|
| Nascente | Peregrino Velado | A conversa e a missão retomam o estado do save. |
| Arquivo | Arquivista | Durante uma fala sem respostas, Cima abre a oferta de mapa. |
| Jardim | Jardineira | Durante uma fala sem respostas, Cima abre as ofertas de relíquias. |
| Vigília | Barqueiro | Mantém suas falas, registros e vínculos com a balsa. |
| Átrio do Sino | Téo | Banca à esquerda do descanso, sobre o piso da chegada. |
| Canal | Mara | Oficina à esquerda da fonte, no piso inferior. |

Use **E** ou **Cima** no direcional para conversar. Na loja, use setas ou direcional, **Enter** ou **Cruz** para selecionar e confirmar, e **Esc** ou **Círculo** para voltar. Relíquias compradas podem ocupar dois encaixes. As ofertas e seus preços vêm de [catalogo.json](catalogo.json).

Os quatro moradores receberam novos corpos e retratos nas instâncias existentes. A preparação iguala a escala entre poses, alinha os pés e comprime os bancos por residente. A respiração flexiona discretamente as linhas intermediárias do corpo. As poses de fala, atividade e recuperação entram conforme o estado. Os comerciantes usam as ilustrações de banca e oficina do pacote.

## Recompensas e persistência

Inimigos da campanha soltam Marcas coletáveis. As Marcas de combate entram no próximo salvamento. Tesouros e compras registram saldo e estado no mesmo save. Cancelar, falhar ao salvar, comprar uma oferta esgotada ou tentar equipar sem encaixe livre mantém o saldo. O Catavento custa 45 Marcas. Os depósitos da Nascente e do Canal rendem 25 e 45, respectivamente, além da recompensa já existente.

Os fragmentos são associados a descobertas existentes. As recompensas registradas em saves anteriores contam uma vez, sem gerar Marcas retroativas. Os três aprimoramentos de Mara exigem progresso de campanha. O carretel acelera o recolhimento da corda e mantém seu alcance. O mapa acrescenta marcos nas áreas visitadas. Os retratos novos reutilizam a interface V3 e os falantes antigos mantêm os dados de narrativa e áudio. Téo e Mara usam texto.

## Evidências e validação

- [Seis moradores nas salas da campanha](npcs-campanha.jpg) e [compra registrada no executável Windows em Wine](loja-windows.jpg).
- O teste de economia exercita os seis encontros, controles SDL virtuais, estoque, confirmação, cancelamento, saldo insuficiente, limite de encaixes, rollback, carregamento, fragmentos e moeda física.
- O teste de diálogos cobriu 176 combinações, 44 nós, 75 páginas e 13 pontos de interação. O teste de corda chegou ao Átrio pelo mapa normal e percorreu as rotas físicas dos dois depósitos. A recarga preservou 70 Marcas, os depósitos e o atalho.
- Renderização CPU nativa no ambiente Linux, 1920×1080, sete cenas, 120 quadros medidos por cena. O intervalo de p95 por cena passou de **9,14–10,54 ms** na 01.66 para **8,44–11,47 ms** com a integração. Ambas tiveram **4 de 840 quadros** acima de 16,67 ms. O RSS de pico passou de **197,1 MiB** para **199,8 MiB**. A amostra mede o desenho de cena e inclui variação do ambiente. Os tempos de carregamento e quadros mais lentos estão nos [resultados 01.66](render-01.66.txt) e [resultados 01.67](render-01.67.txt).
- O PKG foi compilado pelo OpenOrbis e passou pela verificação estrutural. Teste em PS4 físico, desempenho no console e DualShock 4 físico aguardam validação.

## Reproduzir

Com Pillow disponível e o diretório `economia` extraído do ZIP original:

```sh
git show 360c8bd:assets/lua-npc.bin > /tmp/travessia-npc2.bin
python3 tools/economy-assets.py /caminho/para/economia /tmp/travessia-npc2.bin
```

O importador verifica SHA-256, dimensões e limites alfa dos 64 PNGs contra o manifesto. O executável Windows inclui os bancos de recursos. O relatório mede a etapa 1.11 dentro das salas existentes.
