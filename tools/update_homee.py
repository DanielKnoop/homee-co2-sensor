"""Nur den Tag der homee-Bibliothek auf ein neueres stabiles Release setzen."""
import re
import sys
from pathlib import Path

URL = "https://github.com/DanielKnoop/homee-api-esp32.git#"


def version(tag):
    if not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+", tag):
        raise ValueError(f"Unerwarteter Release-Tag: {tag!r}")
    return tuple(map(int, tag[1:].split(".")))


def update(config, latest):
    current, = re.findall(re.escape(URL) + r"(\S+)", config)
    if version(latest) <= version(current):
        return config
    return config.replace(URL + current, URL + latest)


if __name__ == "__main__":
    path = Path("platformio.ini")
    before = path.read_text()
    after = update(before, sys.argv[1])
    if before != after:
        path.write_text(after)
