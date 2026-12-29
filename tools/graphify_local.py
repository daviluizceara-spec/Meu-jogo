"""Build the Travessia development graph without a semantic backend."""

import json
import subprocess
from pathlib import Path

from graphify.build import build
from graphify.cluster import cluster
from graphify.detect import detect
from graphify.export import to_json
from graphify.extract import extract

SETTINGS_FILES = ("audio.cfg", "grading.cfg", "lighting.cfg", "vfx.cfg")
JSON_CONFIGS = (
    "arte/biomas/integracao/composicao_salas.json",
    "arte/interativos/integracao/interacoes.json",
    "arte/interativos/posicoes.json",
    "arte/regiao/composicao.json",
    "ui/v3/integracao/layout.json",
)


def project_data(root, tracked):
    nodes = []
    edges = []

    def node(identifier, label, source, kind, **details):
        nodes.append(dict(id=identifier, label=label, source_file=source,
                          file_type="code", kind=kind, **details))
        return identifier

    def edge(source, target, relation, source_file):
        edges.append(dict(source=source, target=target, relation=relation,
                          confidence="EXTRACTED", confidence_score=1.0, source_file=source_file))

    for source in sorted(tracked):
        if not source.startswith("ldtk/") or not source.endswith(".ldtk"):
            continue
        project = json.loads((root / source).read_text(encoding="utf-8"))
        levels = project["levels"] + [
            level for world in project["worlds"] for level in world["levels"]
        ]
        node(source, Path(source).name, source, "ldtk_project")
        for level in levels:
            room = node(f"{source}:{level['iid']}", level["identifier"], source,
                        "ldtk_room", width=level["pxWid"], height=level["pxHei"])
            edge(source, room, "contains", source)
            for layer in level["layerInstances"]:
                layer_id = node(f"{source}:{layer['iid']}",
                                f"{level['identifier']} / {layer['__identifier']}",
                                source, "ldtk_layer")
                edge(room, layer_id, "contains", source)
                for entity in layer["entityInstances"]:
                    fields = {field["__identifier"]: field["__value"]
                              for field in entity["fieldInstances"]}
                    marker = node(f"{source}:{entity['iid']}",
                                  f"{level['identifier']} / {fields.get('Nome') or entity['__identifier']}",
                                  source, "ldtk_entity", position=entity["px"])
                    edge(layer_id, marker, "contains", source)
                    arrival = fields.get("Chegada")
                    if arrival:
                        edge(marker, f"{source}:{arrival['levelIid']}", "leads_to", source)

    for source in SETTINGS_FILES:
        if source not in tracked:
            continue
        node(source, source, source, "game_config")
        lines = (root / source).read_text(encoding="utf-8").splitlines()
        for line_number, line in enumerate(lines, 1):
            fields = line.partition("#")[0].split()
            if fields:
                directive = node(f"{source}:{line_number}", f"{source} / {fields[0]}",
                                 source, "config_directive", source_location=f"L{line_number}")
                edge(source, directive, "contains", source)
    for source in JSON_CONFIGS:
        if source not in tracked:
            continue
        config = json.loads((root / source).read_text(encoding="utf-8"))
        node(source, source, source, "game_config")
        for key in config:
            section = node(f"{source}:{key}", f"{source} / {key}", source,
                           "config_section")
            edge(source, section, "contains", source)

    return {"nodes": nodes, "edges": edges}


def main():
    root = Path(__file__).resolve().parents[1]
    tracked = set(subprocess.check_output(
        ["git", "ls-files", "-z"], cwd=root
    ).decode().rstrip("\0").split("\0"))
    output = root / "graphify-out"
    output.mkdir(exist_ok=True)
    detected = detect(root, follow_symlinks=False, cache_root=root)["files"]
    paths = [
        path for category in ("code", "document")
        for name in detected.get(category, [])
        if (path := root / name).relative_to(root).as_posix() in tracked
        and (category == "code" or path.suffix.lower() == ".md")
    ]

    structural = extract(paths, root=root, cache_root=root, max_workers=2)
    graph = build([structural, project_data(root, tracked)], directed=True,
                  dedup=False, root=root)
    to_json(graph, cluster(graph, cache_dir=output),
            str(output / "graph.json"), force=True)
    print(f"{len(paths)} source and Markdown files, "
          f"{graph.number_of_nodes()} nodes, {graph.number_of_edges()} edges")


if __name__ == "__main__":
    main()
