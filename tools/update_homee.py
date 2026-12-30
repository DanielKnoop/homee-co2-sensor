"""Nur die Version der homee-Bibliothek auf ein neueres stabiles Paket setzen."""
import re
import sys
from pathlib import Path

PACKAGE = "danielknoop/homee-api-esp32@"


def version(text):
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", text):
        raise ValueError(f"Unerwartete Paketversion: {text!r}")
    return tuple(map(int, text.split(".")))


def update(config, latest):
    current, = re.findall(re.escape(PACKAGE) + r"(\S+)", config)
    if version(latest) <= version(current):
        return config
    return config.replace(PACKAGE + current, PACKAGE + latest)


if __name__ == "__main__":
    path = Path("platformio.ini")
    before = path.read_text()
    after = update(before, sys.argv[1])
    if before != after:
        path.write_text(after)
