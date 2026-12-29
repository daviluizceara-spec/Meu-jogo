# Travessia

## Ponytail

Use Ponytail in Lite mode when available. Check for existing C++/SDL2 helpers,
systems and assets before adding another implementation. Keep abstractions
proportional to the task and remove duplication where behavior and ownership
match. Preserve the approved artwork, input responsiveness, Windows and PS4
support, and measured performance. Keep validation, error handling and platform
fallbacks where they protect behavior. Apply these project rules even in
sessions where the plugin hooks are unavailable.

## Graphify

Use the local graph for cross-system questions when `graphify-out/graph.json`
exists. Start with `graphify query "<question>"` or a focused lookup such as
`graphify def <symbol>`. Verify important findings in the source. Use
`$graphify` for the supported skill, following the local workflow below for
project indexing.

Build or refresh with `tools/graphify_local.py` after relevant code, documentation,
map or config changes. This builder covers inputs omitted by a plain
`graphify update`. Keep generated results out of Git. Do not enable a remote
backend or send the corpus to a hosted service as part of routine analysis.

See [development tools](docs/development/development-tools.md) for setup and commands.
