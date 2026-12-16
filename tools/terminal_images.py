#!/usr/bin/env python3
import subprocess
import sys
import textwrap
from html import escape
from pathlib import Path

EXAMPLE = "examples/morning-run.fit"
SCENES = {
    "summary": [
        f"jolteon summary {EXAMPLE} --max-hr 190 --rest-hr 50",
        f"jolteon splits {EXAMPLE}",
    ],
    "decoder": [
        f"jolteon dump {EXAMPLE} --message 20 --limit 1",
        f"jolteon dump {EXAMPLE} --message 20 --limit 1 --canonical",
        f"head -c 2000 {EXAMPLE} > build/truncated.fit",
        "jolteon check build/truncated.fit",
    ],
    "training": [
        f"jolteon zones {EXAMPLE} --max-hr 190",
        f"jolteon best {EXAMPLE}",
        "jolteon log examples/ --max-hr 190 --rest-hr 50",
    ],
}
SHELL = 'jolteon() { ./build/dev/apps/jolteon/jolteon "$@"; }'

COLUMNS = 96
CHARACTER_WIDTH = 8.4
LINE_HEIGHT = 20
PADDING = 20
TITLE_BAR = 36
FONT = "ui-monospace, SFMono-Regular, Menlo, Consolas, 'DejaVu Sans Mono', monospace"


def run(command: str) -> list[str]:
    result = subprocess.run(
        ["bash", "-c", f"{SHELL}; {command}"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        check=False,
    )
    return result.stdout.rstrip("\n").splitlines()


def wrapped(line: str) -> list[str]:
    return [line] if len(line) <= COLUMNS else textwrap.wrap(line, COLUMNS)


def session(commands: list[str]) -> list[tuple[str, str]]:
    lines: list[tuple[str, str]] = []
    for command in commands:
        output = run(command)
        lines += [("command", part) for part in wrapped(f"$ {command}")]
        lines += [("output", part) for line in output for part in wrapped(line)]
        if output:
            lines.append(("output", ""))
    while lines and not lines[-1][1]:
        lines.pop()
    return lines


def text(kind: str, content: str, baseline: float) -> str:
    length = f"{len(content) * CHARACTER_WIDTH:.1f}"
    body = escape(content)
    if kind == "command" and content.startswith("$ "):
        body = f'<tspan class="prompt">$</tspan>{escape(content[1:])}'
    return (
        f'<text class="{kind}" x="{PADDING}" y="{baseline}" textLength="{length}" '
        f'xml:space="preserve">{body}</text>'
    )


def image(lines: list[tuple[str, str]]) -> str:
    width = round(COLUMNS * CHARACTER_WIDTH + 2 * PADDING)
    height = TITLE_BAR + len(lines) * LINE_HEIGHT + 2 * PADDING - 8
    rows = [
        text(kind, content, TITLE_BAR + PADDING + 6 + index * LINE_HEIGHT)
        for index, (kind, content) in enumerate(lines)
        if content.strip()
    ]
    return "\n".join(
        [
            f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
            f'viewBox="0 0 {width} {height}" role="img">',
            f"<style>text{{font:14px {FONT};fill:#c9d1d9}}"
            ".command{fill:#ffffff;font-weight:600}.prompt{fill:#f2cc60}</style>",
            f'<rect x="0.5" y="0.5" width="{width - 1}" height="{height - 1}" rx="10" '
            'fill="#0d1117" stroke="#30363d"/>',
            '<circle cx="22" cy="20" r="6" fill="#ff5f57"/>',
            '<circle cx="42" cy="20" r="6" fill="#febc2e"/>',
            '<circle cx="62" cy="20" r="6" fill="#28c840"/>',
            *rows,
            "</svg>",
            "",
        ]
    )


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: terminal_images.py OUTPUT_FOLDER", file=sys.stderr)
        return 2
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    for name, commands in SCENES.items():
        (folder / f"{name}.svg").write_text(image(session(commands)), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
