# Crta grafikone iz rezultati.csv. Pokretanje: python results/grafikoni.py
import csv, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

os.chdir(os.path.dirname(os.path.abspath(__file__)))
enc = "utf-8-sig"
with open("rezultati.csv", "rb") as f:
    if f.read(2) == b"\xff\xfe":  # PowerShell ">" pise UTF-16
        enc = "utf-16"
rows = list(csv.DictReader(open("rezultati.csv", encoding=enc)))
names = ["RB join", "std::set", "AVL", "BST", "Sortirani niz"]
marks = dict(zip(names, "osD^x"))

def plot(column, ylabel, filename, skip=()):
    fig, axes = plt.subplots(1, 2, figsize=(10, 4), sharey=True)
    for ax, order, title in zip(axes, ["nasumicno", "rastuce"],
                                ["Nasumičan redoslijed", "Rastući redoslijed"]):
        for name in names:
            if name in skip:
                continue
            d = [r for r in rows if r["struktura"] == name and r["redoslijed"] == order]
            ax.plot([int(r["n"]) for r in d], [float(r[column]) for r in d],
                    marker=marks[name], label=name)
        ax.set(xscale="log", yscale="log", title=title, xlabel="broj takmičara n")
        ax.grid(alpha=.3)
    axes[0].set_ylabel(ylabel)
    axes[1].legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(filename, dpi=180)
    plt.close(fig)

plot("umetanje_ms", "vrijeme [ms]", "umetanje.png")
plot("azuriranje_ms", "vrijeme za 10.000 izmjena [ms]", "azuriranje.png")
plot("topn_ms", "vrijeme za 10.000 upita [ms]", "topn.png")
plot("visina", "visina stabla", "visina.png", skip=("std::set", "Sortirani niz"))
