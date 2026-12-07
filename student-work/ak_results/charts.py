from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.ticker import FuncFormatter, LogLocator


OUT = Path("/home/droidbot3/Documents/Codex/2026-11-14/co/output/pdf/locally/presentation_assets")
OUT.mkdir(parents=True, exist_ok=True)

N_LABELS = ["1", "50", "500", "5,000"]
OPS = ["Addition", "Multiplication", "MAC"]

DATA = {
    "Version 3": {
        "software": {
            "Addition": [50, 939, 11122, 109256],
            "Multiplication": [162, 7919, 82124, 820445],
            "MAC": [314, 14195, 141623, 1424107],
        },
        "rocc": {
            "Addition": [22, 899, 10536, 104267],
            "Multiplication": [20, 894, 12151, 120591],
            "MAC": [72, 570, 5184, 58961],
        },
        "colors": ("#2563EB", "#16A34A"),
        "filename": "10_version3_combined_cycles",
        "note": "Version 3 uses wrapped add and multiply results; lower cycle count is better.",
    },
    "Version 4": {
        "software": {
            "Addition": [18, 1260, 14914, 154872],
            "Multiplication": [32, 14583, 147449, 1486614],
            "MAC": [419, 14437, 142904, 1429754],
        },
        "rocc": {
            "Addition": [25, 893, 11434, 119173],
            "Multiplication": [93, 1573, 16234, 168874],
            "MAC": [139, 1040, 8969, 84585],
        },
        "colors": ("#2563EB", "#16A34A"),
        "filename": "11_version4_combined_cycles",
        "note": "Version 4 preserves full-precision add and multiply results. N=1 uses embedded scalar timing regions.",
    },
}


def comma(value, _position=None):
    if value < 1:
        return ""
    return f"{int(value):,}"


def add_bar_labels(axis, bars):
    for bar in bars:
        value = bar.get_height()
        axis.annotate(
            f"{int(value):,}",
            xy=(bar.get_x() + bar.get_width() / 2, value),
            xytext=(0, 5),
            textcoords="offset points",
            ha="center",
            va="bottom",
            fontsize=8.5,
            color="#2A3038",
        )


def create_chart(version, cfg):
    software_color, rocc_color = cfg["colors"]
    fig = plt.figure(figsize=(16, 10), facecolor="white")
    grid = fig.add_gridspec(2, 3, height_ratios=[1.65, 1.0], hspace=0.43, wspace=0.24)
    x = np.arange(len(N_LABELS))
    width = 0.35

    # fig.suptitle(
    #     f"{version}: software v.s. RoCC performance across workload sizes",
    #     fontsize=24,
    #     fontweight="bold",
    #     color="#183759",
    #     y=0.975,
    # )
    # fig.text(
    #     0.5,
    #     0.935,
    #     "Measured cycles use a logarithmic scale so N=1 and N=5,000 remain visible in the same figure",
    #     ha="center",
    #     fontsize=12,
    #     color="#5D6670",
    # )

    for index, operation in enumerate(OPS):
        axis = fig.add_subplot(grid[0, index])
        software = np.array(cfg["software"][operation], dtype=float)
        rocc = np.array(cfg["rocc"][operation], dtype=float)
        software_bars = axis.bar(x - width / 2, software, width, label="C software", color=software_color)
        rocc_bars = axis.bar(x + width / 2, rocc, width, label="RoCC", color=rocc_color)
        axis.set_yscale("log")
        axis.set_title(operation, fontsize=16, fontweight="bold", color="#183759", pad=12)
        axis.set_xticks(x, N_LABELS)
        axis.set_xlabel("N complex elements", fontsize=10.5, color="#5D6670")
        axis.yaxis.set_major_locator(LogLocator(base=10, numticks=7))
        axis.yaxis.set_major_formatter(FuncFormatter(comma))
        axis.grid(axis="y", which="major", color="#D7DDE3", linewidth=0.9)
        axis.set_axisbelow(True)
        axis.spines[["top", "right"]].set_visible(False)
        axis.spines["left"].set_color("#183759")
        axis.spines["bottom"].set_color("#183759")
        axis.tick_params(axis="both", labelsize=9.5, colors="#2A3038")
        if index == 0:
            axis.set_ylabel("Measured cycles (log scale)", fontsize=11, color="#183759", fontweight="bold")
        add_bar_labels(axis, software_bars)
        add_bar_labels(axis, rocc_bars)
        if index == 2:
            axis.legend(
                loc="upper left",
                frameon=False,
                fontsize=10,
                ncols=2,
                bbox_to_anchor=(-0.02, 1.02),
            )

    speed_axis = fig.add_subplot(grid[1, :])
    markers = ["o", "s", "D"]
    line_colors = ["#2D65A6", "#DB6F2C", rocc_color]
    for operation, marker, color in zip(OPS, markers, line_colors):
        software = np.array(cfg["software"][operation], dtype=float)
        rocc = np.array(cfg["rocc"][operation], dtype=float)
        speedup = software / rocc
        speed_axis.plot(
            x,
            speedup,
            marker=marker,
            markersize=7,
            linewidth=2.5,
            color=color,
            label=operation,
        )
        for px, value in zip(x, speedup):
            speed_axis.annotate(
                f"{value:.2f}x",
                (px, value),
                xytext=(0, 8),
                textcoords="offset points",
                ha="center",
                fontsize=9,
                color=color,
                fontweight="bold",
            )
    speed_axis.axhline(1, color="#7A838D", linewidth=1.2)
    speed_axis.text(3.03, 1.0, "1x break-even", va="center", fontsize=9, color="#5D6670")
    speed_axis.set_title("Software-to-RoCC speedup", fontsize=16, fontweight="bold", color="#183759", pad=12)
    speed_axis.set_xticks(x, N_LABELS)
    speed_axis.set_xlabel("N complex elements", fontsize=10.5, color="#5D6670")
    speed_axis.set_ylabel("Speedup", fontsize=11, color="#183759", fontweight="bold")
    speed_axis.set_ylim(0, max(30, speed_axis.get_ylim()[1] * 1.08))
    speed_axis.grid(axis="y", color="#D7DDE3", linewidth=0.9)
    speed_axis.set_axisbelow(True)
    speed_axis.spines[["top", "right"]].set_visible(False)
    speed_axis.spines["left"].set_color("#183759")
    speed_axis.spines["bottom"].set_color("#183759")
    speed_axis.tick_params(axis="both", labelsize=9.5, colors="#2A3038")
    speed_axis.legend(loc="upper left", frameon=False, fontsize=10, ncols=3)

    fig.text(0.055, 0.025, cfg["note"], fontsize=9.5, color="#5D6670", style="italic")
    # fig.text(0.945, 0.025, "Source: measured benchmark results", fontsize=9.5, color="#5D6670", ha="right")
    fig.subplots_adjust(left=0.06, right=0.96, top=0.88, bottom=0.09)

    png_path = OUT / f"{cfg['filename']}.png"
    svg_path = OUT / f"{cfg['filename']}.svg"
    fig.savefig(png_path, dpi=220, facecolor="white")
    fig.savefig(svg_path, facecolor="white")
    plt.close(fig)
    return png_path, svg_path


for name, config in DATA.items():
    paths = create_chart(name, config)
    print(*paths)

