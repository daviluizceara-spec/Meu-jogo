# UI/UX Pro Max no Travessia

Skill local do Codex em [`.agents/skills/ui-ux-pro-max/`](../.agents/skills/ui-ux-pro-max/). Instalada pelo CLI oficial `ui-ux-pro-max-cli@2.15.0` com `uipro init --ai codex --offline`. A versão vem da tag [v2.15.0](https://github.com/nextlevelbuilder/ui-ux-pro-max-skill/tree/v2.15.0), commit `a38d04c3d5c298c851dbe5e6ee1965ee3de42cb5`, licença MIT. Os arquivos da skill estão no Git. O instalador e as demais skills que ele gera ficaram em uma área temporária.

O catálogo e os scripts oficiais foram preservados. O ponto de entrada foi adaptado ao jogo e a instrução original ficou em [`references/upstream.md`](../.agents/skills/ui-ux-pro-max/references/upstream.md). O [guia nativo](../.agents/skills/ui-ux-pro-max/references/travessia.md) cobre navegação por DualShock 4 e teclado, foco, leitura em TV, HUD e medição de desempenho.

## Uso

Em uma nova sessão do Codex aberta neste repositório, invoque `$ui-ux-pro-max` ao revisar uma interface. As buscas usam Python 3 e sua biblioteca padrão. Node e npm servem apenas para repetir a instalação oficial. A skill não participa da compilação ou da execução do jogo.

```sh
python3 -B .agents/skills/ui-ux-pro-max/scripts/validate_data.py
python3 -B .agents/skills/ui-ux-pro-max/scripts/search.py "keyboard navigation visible focus predictable back" --domain ux --max-results 4
python3 -B .agents/skills/ui-ux-pro-max/scripts/search.py "dark fantasy high contrast muted teal amber" --domain color --max-results 3
python3 -B .agents/skills/ui-ux-pro-max/scripts/search.py "legible interface serif humanist sans subtitles" --domain typography --max-results 3
```

## Validação

- CLI 2.15.0 executado localmente em Node 24.22.3. Os scripts, dados e templates do pacote foram conferidos com a tag oficial antes da instalação.
- O Codex CLI listou a skill local habilitada pela chamada `skills/list`.
- Python 3.12.14 validou os 12 domínios, 22 conjuntos de referências técnicas e o catálogo de regras. As buscas `ux`, `color`, `typography` e `style` retornaram resultados.
