"""SVG picture of pads and pairs for eyeballing."""

COLORS = {"F.Cu": "#c83434", "B.Cu": "#3465c8"}


def svg(pads, traces, path, box=(-3.5, -2.5, 62, 41), scale=26):
    x0, y0, x1, y1 = box
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{(x1-x0)*scale}" height="{(y1-y0)*scale}" viewBox="{x0} {y0} {x1-x0} {y1-y0}">',
         f'<rect x="{x0}" y="{y0}" width="100%" height="100%" fill="white"/>']
    for p in pads:
        pts = " ".join(f"{x},{y}" for x, y in p["pts"])
        o.append(f'<polygon points="{pts}" fill="{"#f0b0b0" if p["layer"]=="F.Cu" else "#b0c4f0"}" fill-opacity=".8"/>')
    for layer in ("B.Cu", "F.Cu"):
        for net, t in traces.items():
            for lay, pts in t.runs:
                if lay == layer:
                    o.append(f'<polyline points="{" ".join(f"{x},{y}" for x, y in pts)}" fill="none" stroke="{COLORS[layer]}" stroke-width=".13"/>')
    for net, t in traces.items():
        for x, y in t.vias:
            o.append(f'<circle cx="{x}" cy="{y}" r=".2" fill="#333"/>')
    for ref in {p["ref"] for p in pads}:
        ps = [p["pos"] for p in pads if p["ref"] == ref]
        x, y = sum(a for a, _ in ps) / len(ps), sum(b for _, b in ps) / len(ps)
        o.append(f'<text x="{x}" y="{y}" font-size=".8" text-anchor="middle" fill="#060">{ref}</text>')
    open(path, "w").write("\n".join(o) + "</svg>")
