#!/usr/bin/env python3
"""Plot the speedup of the parallel sorts over std::sort, by thread count and by array size.

The top row uses the median runtimes, the bottom row the mean runtimes.
"""

import math

import matplotlib.pyplot as plt
import pandas as pd
import seaborn as sns

RESULTS_CSV = "min_max_quicksort_results.csv"
# PDF for LaTeX, SVG for Markdown (renders inline on GitHub and in the VS Code preview)
OUTPUT_FILES = ("scaling.pdf", "scaling.svg")
FIGSIZE = (6.8, 4.4)  # full text width of a two-column template (figure* in LaTeX)

# matplotlib hides legend labels starting with "_", so "__gnu_parallel::sort" is swapped in
# only after the legend is built
GNU_PLACEHOLDER = "gnu_parallel::sort"
GNU_LABEL = "__gnu_parallel::sort"

# csv column prefix -> label in the plot
METHODS = {
    "min_max_quicksort": "min_max_quicksort",
    "gnu_parallel_sort": GNU_PLACEHOLDER,
}
# csv column suffixes, one row of subplots each
STATISTICS = ("median", "mean")

LINE_STYLE = dict(
    y="speedup", hue="method", style="method", markers=True, dashes=False, palette="colorblind",
)


def load_speedups(path: str) -> pd.DataFrame:
    """Read the benchmark csv in long format, one row per (statistic, size, threads, method).

    The speedup is the std::sort time divided by the method's time, both measured on the same
    array size and summarized with the same statistic (median or mean).
    """
    df = pd.read_csv(path)
    frames = []
    for statistic in STATISTICS:
        columns = {f"{prefix}_{statistic}": label for prefix, label in METHODS.items()}
        reference = f"std_sort_{statistic}"
        long = df.melt(
            id_vars=["size", "threads", reference], value_vars=list(columns),
            var_name="method", value_name="time_s",
        )
        long["method"] = long["method"].map(columns)
        long["speedup"] = long[reference] / long["time_s"]
        long["statistic"] = statistic
        frames.append(long.drop(columns=reference))
    return pd.concat(frames, ignore_index=True)


def size_label(size: int) -> str:
    """Format an array size as 10^k if it is a power of ten."""
    exponent = math.log10(size)
    return f"$n = 10^{{{exponent:.0f}}}$" if exponent.is_integer() else f"$n = {size}$"


def thread_ticks(max_threads: int) -> list[int]:
    """Powers of two up to max_threads, plus max_threads itself."""
    powers = {2**i for i in range(max_threads.bit_length()) if 2**i <= max_threads}
    return sorted(powers | {max_threads})


def plot_thread_scaling(ax: plt.Axes, df: pd.DataFrame, size: int, title: str) -> None:
    """Speedup over the number of threads, for one array size."""
    sns.lineplot(data=df[df["size"] == size], x="threads", ax=ax, **LINE_STYLE)
    ax.set_xlabel("Threads")
    ax.set_xscale("log", base=2)
    ax.set_xticks(thread_ticks(int(df["threads"].max())))
    ax.xaxis.set_major_formatter(plt.ScalarFormatter())
    ax.set_ylim(bottom=0)
    ax.set_title(title)


def plot_size_scaling(ax: plt.Axes, df: pd.DataFrame, threads: int, title: str) -> None:
    """Speedup over the array size, for one thread count."""
    sns.lineplot(data=df[df["threads"] == threads], x="size", ax=ax, **LINE_STYLE)
    ax.set_xlabel("Array size $n$")
    ax.set_xscale("log", base=10)
    # log scale, since small arrays are orders of magnitude slower than std::sort
    ax.set_yscale("log")
    ax.yaxis.set_major_formatter(plt.FuncFormatter(lambda y, _: f"{y:g}"))
    ax.set_title(title)


def add_reference_line(ax: plt.Axes) -> plt.Line2D:
    """Dashed line at speedup 1, i.e. as fast as std::sort."""
    ax.set_ylabel("Speedup over std::sort")
    return ax.axhline(1, color="grey", linestyle="--", linewidth=0.8)


def add_legend(ax: plt.Axes, ref_line: plt.Line2D) -> None:
    """Extend seaborn's legend on ax by the std::sort reference line."""
    seaborn_legend = ax.get_legend()
    handles = [*seaborn_legend.legend_handles, ref_line]
    labels = [*(text.get_text() for text in seaborn_legend.get_texts()), "std::sort"]
    legend = ax.legend(handles, labels, title=None, frameon=False)
    for text in legend.get_texts():
        text.set_text(text.get_text().replace(GNU_PLACEHOLDER, GNU_LABEL))


def main() -> None:
    sns.set_theme(context="paper", style="ticks", font_scale=1.0)

    df = load_speedups(RESULTS_CSV)
    max_size = int(df["size"].max())
    max_threads = int(df["threads"].max())
    if max_size < 10**7:
        print(f"warning: largest array size is {max_size}, less than 10^7")

    # rows: statistic, columns: thread scaling and size scaling; shared axes per column make the
    # median and mean plots directly comparable
    fig, axes = plt.subplots(2, 2, figsize=FIGSIZE, sharex="col", sharey="col")
    panel_letters = iter("abcd")
    for (ax_threads, ax_size), statistic in zip(axes, STATISTICS):
        data = df[df["statistic"] == statistic]
        plot_thread_scaling(
            ax_threads, data, size=max_size,
            title=f"({next(panel_letters)}) {statistic}, {size_label(max_size)}",
        )
        plot_size_scaling(
            ax_size, data, threads=max_threads,
            title=f"({next(panel_letters)}) {statistic}, {max_threads} threads",
        )
        ref_line = add_reference_line(ax_threads)
        add_reference_line(ax_size)

    # one legend is enough for all subplots
    add_legend(axes[0, 0], ref_line)
    for ax in axes.flat[1:]:
        ax.get_legend().remove()

    # the x-axes are shared per column, so only the bottom row needs labels
    for ax in axes[0]:
        ax.set_xlabel("")

    sns.despine(fig)  # remove top and right spines
    fig.tight_layout()
    for path in OUTPUT_FILES:
        fig.savefig(path, bbox_inches="tight")


if __name__ == "__main__":
    main()
