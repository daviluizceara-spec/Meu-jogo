# Manifesto de produção de áudio

Os originais da Nascente são a fonte do score e do material de campo. A ferramenta `tools/audio-bank.py` monta o banco de execução. A trilha original fica em PCM estéreo de 48 kHz. Os leitos ambientais e o tecido passam por conversão antialias para 24 kHz. Os efeitos originais são preservados em 48 kHz. Antes de exportar novos WAV de execução, use PCM16, estéreo, e a exportação deve omitir blocos de metadata. Para editar em Audacity ou uma DAW, guarde a sessão, a gravação a 48 kHz e a trilha isolada de cada fonte.

## Presente na build

| Fonte | Origem | Uso |
| --- | --- | --- |
| `audio/nascente/musica/nascente_tema_loop.wav` | Master original aprovado, 62 s | Frases para cinco biomas e Guardião. Camadas complementares coincidem em amostras |
| `caverna_loop.wav` e `agua_loop.wav` | Originais da Nascente | Leitos da caverna e fontes espaciais de água |
| `audio/originais/vento.wav` | Sound, edição de 20 s | Pilar exposto, xisto, raízes e passagem de vento em arquitetura |
| `audio/originais/brasas.wav` | Sound, edição de 20 s | Brasas próximas com propagação atenuada, Coro e Santuário |
| `audio/originais/manto.wav` | Sound, gesto recortado de 1,02 s | Dash e impulso da parede, com variação discreta de reprodução |
| `audio/originais/gota.wav` | Sound, gesto recortado de 1,46 s | Eventos a intervalos irregulares perto de água |
| `passo_calcario`, `passo_xisto_molhado`, `passo_madeira`, `aterrissagem` | Originais da Nascente | Contato de pé por superfície e aterrissagem |
| `ataque_ar`, `impacto`, `inimigo_pedra`, `inimigo_voador` | Originais da Nascente | Direção do corte, resposta por material e destruição |
| `balsa`, `guincho`, `descanso`, `coleta` | Originais da Nascente | Mecânica, descanso e Lume |
| Cues da Véspera, Nácar e Guardião | Assinaturas sonoras do projeto | Avisos, contatos, defesa, derrota e sino distante. Os gatilhos seguem os eventos atuais de combate |
| `video/Abertura_final.mp4` | Cinematográfica aprovada | Mesmo arquivo, barramento de cinema independente |

## Próximas gravações dedicadas

Para trilhas, publicar mix estéreo em PCM16 de 48 kHz, preservar a primeira amostra de cada stem e entregar também os stems de edição com o mesmo comprimento, BPM, motivo, marca de início de loop e região de saída. Os seis caminhos abaixo já entram no banco ao executar a preparação. Na build atual, a intensidade é obtida por bandas complementares do master. Os stems de instrumentação são material de produção futura.

| Arquivo em `audio/trilhas/` | Proposta para a gravação | Extensão sugerida |
| --- | --- | --- |
| `nascente.wav` | Vidro soprado e cordas abafadas, motivo da água em intervalos amplos | 60–72 s, área para silêncio depois da frase |
| `xisto.wav` | Fricção de pedra, madeira grave e tensão suspensa | 42–55 s, passagem mais vazia no meio |
| `raizes.wav` | Madeira oca, membrana e tema orgânico respirado | 50–64 s, frase sob a vegetação |
| `ecos.wav` | Bordas de bronze tocado com arco, sem competir com o sino real | 44–60 s, finais espaçados |
| `santuario.wav` | Textura leve de resina e cordas com afinação baixa | 35–48 s, abertura longa para a chegada |
| `guardiao.wav` | Motivo próprio de três gestos, bronze frio e ataque seco na segunda fase | 48–72 s, marcações de entrada, fase dois e derrota |

Produzir passos distintos em calcário, xisto úmido, madeira de ponte e solo de raízes. Entregar quatro tomadas de 0,10 a 0,28 s por material, com contato nos primeiros 18 ms. Entregar três aterrissagens por material, de 0,19 a 0,62 s. Gravar o manto em três intensidades para corrida, arrancada e salto de parede, com tomada de 0,18 a 0,55 s cada. Guardar pelo menos quatro variantes de cascalho e lascas, entre 0,25 e 0,76 s, para deslizamento em parede, vegetação cortada e barreiras.

Para os inimigos, gravar `vespera_preparo`, `vespera_rasante` e `vespera_asas_quebra` com membrana, tecido e pequenos estalos. Para Nácar, usar sucção, jato curto e quebra perolada. O Guardião pede um toque de entrada, fricção de cada golpe, impacto de salto, fissura de fase e colapso de armadura. Entregar de duas a quatro variações por contato, preservando o primeiro transiente na janela ativa. O sino real da interação e o sino distante terão tomadas distintas.

Para a língua original, exportar a visão seca da voz como `audio/vozes/<npc>_<chave_do_nó>_<página>.wav`. IDs atuais 0 a 3 seguem a ordem de `Tale::people`. Páginas começam em 1. O nome `0_first_1.wav` identifica a primeira página do nó `first` do primeiro NPC. Em produção, preservar ataques de sílabas entre 15 e 30 ms, deixar 80 a 120 ms de cauda e pedir aprovação da pronúncia antes da gravação. Os NPCs usam filtros vocais independentes e a música recua enquanto há fala. A pesquisa de vozes no ElevenLabs cabe após a aprovação de casting. Materiais de Freesound exigem licença compatível identificada, URL da fonte, nome do autor e os créditos correspondentes.
