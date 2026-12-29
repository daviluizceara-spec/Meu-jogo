# Development tools for Travessia

## Ponytail

The official Codex plugin was reviewed at commit
`c01848810e995f356b91dfcf5d1d24fa8c5dda67` (5.4.0). It needs Codex CLI,
Git and Node.js. The plugin lives in the local Codex profile. From a machine
with Codex CLI and Node.js installed:

```sh
codex plugin marketplace add DietrichGebert/ponytail
codex plugin add ponytail@ponytail
PONYTAIL_DEFAULT_MODE=lite PONYTAIL_MAP=0 codex
```

On PowerShell, use `$env:PONYTAIL_DEFAULT_MODE = "lite"` and
`$env:PONYTAIL_MAP = "0"` before starting `codex`. Review the Ponytail
hooks in `/hooks`, trust them if appropriate, then open a new thread.
`$ponytail:ponytail lite` selects Lite for a session.
`$ponytail:ponytail-review` reviews an existing diff. Lite favors reuse and
small changes. The project's [AGENTS.md](../../AGENTS.md) sets the quality,
stability and performance requirements. Graphify already provides a code map,
so this launch command skips Ponytail's optional startup map.

[Ponytail installation](https://github.com/DietrichGebert/ponytail/blob/c01848810e995f356b91dfcf5d1d24fa8c5dda67/INSTALL.md#codex)

## Graphify

The project skill and hook were generated using the official Codex installer
for Graphify 0.9.138. Install the CLI once on each machine. Use Python 3.11.5
or newer, within Graphify's supported range, and put uv's tool bin directory
on PATH.

```sh
uv tool install graphifyy==0.9.138
"$(uv tool dir)/graphifyy/bin/python" tools/graphify_local.py
graphify def Game
graphify query "Nascente, room connections, and lighting"
```

On PowerShell, build with
`& (Join-Path (uv tool dir) "graphifyy\Scripts\python.exe") tools/graphify_local.py`.
Open a new Codex thread and use `$graphify` to load the project skill. Use
the project builder for rebuilds. The upstream `graphify update` command
alone does not regenerate Travessia's supplemental LDtk and settings metadata.

The builder runs Graphify's local structural extraction on tracked C++,
headers, tools and Markdown. It adds top-level keys from selected JSON
configuration as well as LDtk
rooms, layers, point entities and directed passage links, plus line
references to gameplay presentation settings in the four root configuration
files. It indexes Markdown headings and structural links without interpreting
the prose through a model. Collision cell arrays, configuration values from
the root settings, binaries, media, credential patterns, vendored libraries
and generated outputs stay outside the graph. Graphify's own sensitive-file
filter and the project ignore rules apply to its file discovery. The builder
uses no API keys or hosted extraction. The generated index and cache live in
the ignored `graphify-out/` folder.

[Graphify installation and privacy](https://github.com/Graphify-Labs/graphify/tree/e235b99993c606bdf8af904784fb4562b80e2d79#install)

## Codex Cloud

Project files travel with Git. The Ponytail marketplace install and Graphify
CLI are local to the environment. In the current workspace, disk space
required installing Graphify under the volatile `/dev/shm/trav-devtools`
directory. In that workspace, set `UV_TOOL_DIR=/dev/shm/trav-devtools/uv-tools`
and prepend `/dev/shm/trav-devtools/bin` to PATH before running the commands
above. A replacement environment requires reinstalling the CLI. The local
builder and CLI queries work without hooks. Hosted Codex may not expose
plugin registration or interactive hook trust, and a running thread may
require a restart to discover newly installed skills.
