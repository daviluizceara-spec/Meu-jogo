"""Caderno de produção do cenário. Requer openpyxl apenas para republicar o XLSX."""

from fractions import Fraction

import arte
from openpyxl import Workbook, load_workbook
from openpyxl.styles import Alignment, Font, PatternFill
from openpyxl.utils import get_column_letter
from openpyxl.worksheet.hyperlink import Hyperlink
from openpyxl.worksheet.page import PageMargins

NAVY = "14283A"
TEAL = "14635F"
INK = "1C3442"
PAPER = "F0F5F5"
GOLD = "FFDC97"
COLORS = ["236667", "435873", "785532", "335E76", "526742", "714961"]
wb = Workbook()
wb.remove(wb.active)


def cell(ws, y, x, value, bg, fg=INK, size=10, bold=False, align="left"):
    c = ws.cell(y, x, value)
    c.fill = PatternFill("solid", fgColor=bg)
    c.font = Font(name="Calibri", size=size, bold=bold, color=fg)
    c.alignment = Alignment(
        horizontal=align, vertical="center", wrap_text=True, indent=int(align == "left")
    )
    return c


def title(ws, y, n, value, bg=NAVY, fg="FFFFFF", size=16):
    ws.merge_cells(start_row=y, end_row=y, start_column=1, end_column=n)
    cell(ws, y, 1, value, bg, fg, size, True)
    ws.row_dimensions[y].height = 34 if size > 12 else 26


def page(name, widths, title_text, sub, color):
    ws = wb.create_sheet(name)
    ws.sheet_view.showGridLines = False
    ws.sheet_view.zoomScale = 85
    ws.sheet_properties.pageSetUpPr.fitToPage = True
    ws.sheet_properties.tabColor = color
    ws.sheet_properties.outlinePr.summaryBelow = False
    ws.page_setup.orientation = "landscape"
    ws.page_setup.paperSize = ws.PAPERSIZE_A3
    ws.page_setup.fitToWidth = 1
    ws.page_setup.fitToHeight = 0
    ws.page_margins = PageMargins(left=0.28, right=0.28, top=0.45, bottom=0.45, header=0.2, footer=0.2)
    ws.oddFooter.left.text = "TRAVESSIA     /     REGIÃO 01     •     10.6"
    ws.oddFooter.right.text = "&A     /     &P"
    for i, w in enumerate(widths, 1):
        ws.column_dimensions[get_column_letter(i)].width = w
    title(ws, 1, min(len(widths), 7), title_text)
    title(ws, 2, min(len(widths), 7), sub, color, "FFFFFF", 11)
    return ws


def table(ws, headers, rows, freeze="B5", height=40, left=(1,)):
    for i, h in enumerate(headers, 1):
        cell(ws, 4, i, h, NAVY, GOLD, 10, True, "center")
    ws.row_dimensions[4].height = 34
    for y, row in enumerate(rows, 5):
        assert len(row) == len(headers)
        for x, v in enumerate(row, 1):
            cell(
                ws,
                y,
                x,
                v,
                PAPER if y % 2 else "FFFFFF",
                TEAL if x == 1 else INK,
                10,
                x == 1,
                "left" if x in left else "center",
            )
        ws.row_dimensions[y].height = height
    ws.freeze_panes = freeze
    ws.print_title_rows = "1:4"
    ws.auto_filter.ref = f"A4:{get_column_letter(len(headers))}{ws.max_row}"
    if ws.title != "Guia":
        link = cell(ws, 3, 1, "‹  Voltar ao guia", "E2ECEB", TEAL, 10, True)
        link.hyperlink = Hyperlink(ref=link.coordinate, location="'Guia'!A1")
        ws.row_dimensions[3].height = 20


def details(r):
    w, h = r["largura"], r["altura"]
    unit = arte.HERO * Fraction(r["px_por_u"])
    scale = f"{float(w / unit):.3f} × {float(h / unit):.3f}".replace(".", ",")
    animation = {"fixa": "Não", "evento": "Evento", "loop": "Ciclo"}[r["ciclo"]]
    if r["frames"] > 1:
        animation += f" · {r['frames']} q\n12 fps"
    return [
        f"{w} × {h}",
        "PNG " + r["formato"],
        "Sim" if r["formato"] == "RGBA8" else "Não",
        r["variacoes"],
        scale,
        str(r["camada"]) + " · " + arte.LAYERS[r["camada"]],
        animation,
        r["ponto"],
        r["uso"],
    ]


def name(r):
    n = next(arte.names(r))[0]
    return n.split("/")[1]


def main():
    rooms = arte.read_map()
    rows = arte.catalog(rooms)
    files = arte.files(rows)
    summary = page(
        "Guia",
        [28, 15, 16, 15, 20, 18, 43],
        "Ruínas do Silêncio     /     Inventário de arte",
        f"TRAVESSIA      10.6      •      {len(rooms)} salas      /      {len(rows)} famílias      /      {len(files)} arquivos de produção previstos",
        TEAL,
    )
    groups = []
    for key, group in arte.GROUPS.items():
        subset = [r for r in rows if r["grupo"] == key]
        groups.append(
            [
                group,
                len(subset),
                sum(r["variacoes"] for r in subset),
                len(arte.files(subset)),
                sum(r["frames"] > 1 for r in subset),
                len(set("".join(r["salas"] for r in subset))),
                key + "/",
            ]
        )
    table(
        summary,
        [
            "Abrir categoria",
            "Famílias",
            "Variações",
            "PNGs",
            "Famílias animadas",
            "Salas",
            "Pasta de entrega",
        ],
        groups,
        height=27,
        left=(1, 7),
    )
    summary.auto_filter.ref = None
    for i, g in enumerate(groups, 5):
        summary.cell(i, 1).hyperlink = Hyperlink(ref=f"A{i}", location=f"'{g[0]}'!A1")
    title(summary, 12, 7, "Navegação     /     selecione o nome da aba", TEAL, "FFFFFF", 11)
    for y, (k, desc) in enumerate(
        [
            ("Por sala", "Cada uso em uma sala, com medida de autoria, escala e propósito."),
            (
                "Arquivos",
                "Lista de entrega. O caminho inclui a pasta, a variação e o número de cada quadro.",
            ),
            (
                "Âncoras",
                "Posições locais do LDtk em unidades do mundo. Recursos indicados são candidatos de composição.",
            ),
        ],
        13,
    ):
        cell(summary, y, 1, k, PAPER, TEAL, 11, True).hyperlink = Hyperlink(
            ref=f"A{y}", location=f"'{k}'!A1"
        )
        summary.merge_cells(start_row=y, end_row=y, start_column=2, end_column=7)
        cell(summary, y, 2, desc, PAPER)
        summary.row_dimensions[y].height = 29
    title(summary, 17, 7, "Como ler as medidas", NAVY, GOLD, 11)
    for i, v in enumerate(
        [
            "L × A em H compara o retângulo inteiro à altura do herói em repouso. 1 H equivale a 304 u ou cerca de 203 px na saída 1080p.",
            "Cada categoria mostra o primeiro nome da série. O número de variações é independente dos quadros por animação.",
            "As camadas crescem do fundo para a frente. Atores ocupam a faixa 60. Os recortes de camada 70 ficam nas bordas.",
            "Krita em sRGB. Exporte PNG de 8 bits por canal. RGBA usa alfa reto, RGB é opaco e L8 é uma máscara de intensidade.",
            "O catálogo descreve encomendas de arte. Não inclui novos desenhos, personagens, inscrições ou cenas narrativas.",
        ],
        18,
    ):
        summary.merge_cells(start_row=i, end_row=i, start_column=1, end_column=7)
        cell(summary, i, 1, v, PAPER if i % 2 else "FFFFFF")
        summary.row_dimensions[i].height = 27
    summary.page_setup.fitToHeight = 1
    headers = [
        "Primeiro arquivo",
        "Salas",
        "L × A em px",
        "Formato",
        "Alfa",
        "Variações",
        "L × A em H",
        "Camada",
        "Animação",
        "Vínculo",
        "Aplicação",
    ]
    for i, (key, g) in enumerate(arte.GROUPS.items()):
        subset = [r for r in rows if r["grupo"] == key]
        ws = page(
            g,
            [40, 24, 17, 16, 9, 12, 20, 22, 17, 22, 53],
            f"{i + 1:02}     /     {g}",
            f"{len(subset)} famílias    •    {len(arte.files(subset))} PNGs    /    Pasta {key}/    /    Todos os nomes na aba Arquivos",
            COLORS[i],
        )
        table(
            ws,
            headers,
            [[name(r), ", ".join(arte.NAMES[t] for t in r["salas"]), *details(r)] for r in subset],
            height=58,
            left=(1, 2, 11),
        )
    ws = page(
        "Por sala",
        [23, 24, 38, 17, 16, 9, 12, 19, 21, 17, 19, 53],
        "Aplicações por sala",
        "Filtre a primeira coluna. Cada recurso compartilhado aparece nas salas que o utilizam.",
        TEAL,
    )
    table(
        ws,
        ["Sala", "Categoria", headers[0], *headers[2:]],
        [
            [key + " · " + n, arte.GROUPS[r["grupo"]], name(r), *details(r)]
            for key, n in arte.NAMES.items()
            for r in rows
            if key in r["salas"]
        ],
        "C5",
        58,
        (1, 2, 3, 12),
    )
    ws = page(
        "Arquivos",
        [49, 22, 24, 12, 12, 17, 9, 12, 11, 12, 16, 20, 21, 14, 17, 20],
        "Lista de entrega     /     uma linha por PNG",
        "Dimensões do original em px. Pivô X e Y medidos da borda superior esquerda do arquivo.",
        TEAL,
    )
    items = []
    for path, (r, v, f) in files.items():
        d = details(r)
        items.append(
            [
                path,
                arte.GROUPS[r["grupo"]],
                ", ".join(arte.NAMES[t] for t in r["salas"]),
                r["largura"],
                r["altura"],
                d[1],
                d[2],
                r["variacoes"],
                v,
                f,
                d[6],
                d[4],
                d[5],
                str(arte.speed(r)) + "%",
                f"{r['pivo_x']} × {r['pivo_y']}",
                r["ponto"],
            ]
        )
    table(
        ws,
        [
            "Caminho exato",
            "Categoria",
            "Salas",
            "Largura",
            "Altura",
            "Formato",
            "Alfa",
            "Variações",
            "Versão",
            "Quadro",
            "Animação",
            "L × A em H",
            "Camada",
            "Câmera",
            "Pivô X e Y",
            "Vínculo",
        ],
        items,
        height=38,
        left=(1, 2, 3),
    )
    ws = page(
        "Âncoras",
        [21, 24, 26, 12, 12, 12, 12, 59, 45],
        "Âncoras locais     /     LDtk 1.5.3",
        "X e Y em u. A origem vem do editor. O destino visual considera portas e alvos de espada.",
        TEAL,
    )
    points = []
    for t, room in rooms.items():
        for p in room["pontos"]:
            fallback = {
                "Reserva": "Espaço reservado",
                "Chegada": "Chegada sem desenho",
                "Inicio": "Herói existente",
            }.get(p["ponto"], "Personagem existente")
            points.append(
                [
                    t + " · " + room["sala"],
                    p["ponto"],
                    str(p["nome"]),
                    *p["origem"],
                    *p["ancora"],
                    ", ".join(p["recursos"]) or fallback,
                    p["iid"],
                ]
            )
    table(
        ws,
        [
            "Sala",
            "Ponto",
            "Nome",
            "Origem X",
            "Origem Y",
            "Âncora X",
            "Âncora Y",
            "Famílias ligadas ao ponto",
            "IID do LDtk",
        ],
        points,
        "B5",
        56,
        (1, 2, 3, 8),
    )
    path = arte.DOC / "Inventario.xlsx"
    wb.save(path)
    verify = load_workbook(path, read_only=True)
    assert verify["Arquivos"].max_row == len(files) + 4
    assert [row[0] for row in verify["Arquivos"].iter_rows(min_row=5, values_only=True)] == list(files)
    assert sum(verify[n].max_row - 4 for n in arte.GROUPS.values()) == len(rows)
    print(f"{len(wb.sheetnames)} abas, {len(items)} arquivos, {len(points)} pontos")
    verify.close()


if __name__ == "__main__":
    main()
