"""Build a ready-to-extract DSpico SD card ZIP from a launcher build."""

import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from urllib.request import urlopen
from zipfile import ZIP_DEFLATED, ZipFile


STOCK_LOADER = (
    "https://github.com/LNH-team/pico-loader/releases/download/v1.7.1/Pico_Loader_DSPICO.zip",
    "a3eaa2ce0e9a461a2baeda719cce1385e8218521b66f1cf892225c0bedff01b2",
)
ENHANCED_LOADER = (
    "https://github.com/rasalopa/pico-launcher-enhanced/releases/download/enhanced-v1.12.0/Pico_Loader_Enhanced_v1.1.0.zip",
    "ab8ec5ab407bb8067c0cbd11687f99c5e3662e9d7d3c2ed31a07ce5f9227b555",
)


def read_loader(release, member_paths, downloads):
    url, expected_digest = release
    if downloads is None:
        with urlopen(url, timeout=60) as response:
            data = response.read()
    else:
        data = (downloads / url.rsplit("/", 1)[-1]).read_bytes()

    if sha256(data).hexdigest() != expected_digest:
        raise ValueError(f"Checksum mismatch for {url}")

    with ZipFile(BytesIO(data)) as archive:
        return {Path(member).name: archive.read(member) for member in member_paths}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=Path.cwd())
    parser.add_argument("--downloads", type=Path, help="Use already downloaded loader ZIPs.")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    launcher = (args.source / "LAUNCHER.nds").read_bytes()
    themes = sorted(path for path in (args.source / "_pico" / "themes").rglob("*") if path.is_file())
    if not launcher or not themes:
        raise ValueError("The launcher and theme files are required")

    loader = read_loader(STOCK_LOADER, ("aplist.bin", "savelist.bin"), args.downloads)
    loader.update(read_loader(
        ENHANCED_LOADER,
        ("_pico/patchlist.bin", "_pico/picoLoader7.bin", "_pico/picoLoader9.bin"),
        args.downloads,
    ))
    if not all(loader.values()):
        raise ValueError("The loader files must be non-empty")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(args.output, "w", ZIP_DEFLATED) as archive:
        archive.writestr("_picoboot.nds", launcher)
        for name, contents in sorted(loader.items()):
            archive.writestr(f"_pico/{name}", contents)
        for theme in themes:
            archive.write(theme, theme.relative_to(args.source).as_posix())


if __name__ == "__main__":
    main()
