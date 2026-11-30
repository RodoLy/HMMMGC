#!/usr/bin/env python3
"""Put an HD texture pack the player chose into the game's texture_replacements, for the launcher.

Pone un paquete de texturas HD que eligió el jugador en la carpeta texture_replacements del juego.

The pack is a folder or a .zip, as Dolphin's packs come (files named tex1_..., .png or .dds, in any
folders). It goes into <into>/<the pack's name>, which a pack of the same name chosen again
replaces; a .zip is unpacked there. The game reads the folder when it opens with HD textures on
(shared/settings.h). The Android app does the same in Java (android/.../HdTextures.java).

Prints, with prepare_game.py's protocol, "@done <files>" when it is done, or "@error <reason>":
not_found, no_textures (nothing named tex1_ in it), bad_zip or copy_failed.

Usage / Uso:
    python3 tools/install_texture_pack.py --pack <folder or .zip> --into <texture_replacements>
"""

import argparse
import re
import shutil
import sys
import zipfile
from pathlib import Path, PurePosixPath

TEXTURE = re.compile(r"^tex1_.*\.(png|dds)$", re.IGNORECASE)
UNSAFE = re.compile(r'[\\/:*?"<>|]')


def pack_name(pack: Path) -> str:
    name = pack.stem if pack.suffix.lower() == ".zip" else pack.name
    name = UNSAFE.sub("_", name).strip(" .")
    return name or "pack"


def fresh_folder(into: Path, name: str) -> Path:
    target = into / name
    if target.exists():
        shutil.rmtree(target)
    target.mkdir(parents=True)
    return target


def copy_folder(pack: Path, target: Path) -> tuple[int, int]:
    files = textures = 0
    for source in pack.rglob("*"):
        if not source.is_file():
            continue
        destination = target / source.relative_to(pack)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        files += 1
        textures += bool(TEXTURE.match(source.name))
    return files, textures


def unpack_zip(pack: Path, target: Path) -> tuple[int, int]:
    files = textures = 0
    root = target.resolve()
    with zipfile.ZipFile(pack) as archive:
        for entry in archive.infolist():
            if entry.is_dir():
                continue
            relative = PurePosixPath(entry.filename.replace("\\", "/"))
            destination = (target / Path(*relative.parts)).resolve()
            # No entry writes outside the pack's folder ("../" in its name).
            if root not in destination.parents:
                raise zipfile.BadZipFile(f"an entry outside the pack: {entry.filename}")
            destination.parent.mkdir(parents=True, exist_ok=True)
            with archive.open(entry) as source, destination.open("wb") as out:
                shutil.copyfileobj(source, out)
            files += 1
            textures += bool(TEXTURE.match(relative.name))
    return files, textures


def install(pack: Path, into: Path) -> int:
    if not pack.exists():
        print("@error not_found", flush=True)
        return 1
    is_zip = pack.is_file() and pack.suffix.lower() == ".zip"
    target = fresh_folder(into, pack_name(pack))
    try:
        files, textures = unpack_zip(pack, target) if is_zip else copy_folder(pack, target)
    except (zipfile.BadZipFile, OSError) as problem:
        shutil.rmtree(target, ignore_errors=True)
        print(f"@error {'bad_zip' if isinstance(problem, zipfile.BadZipFile) else 'copy_failed'}", flush=True)
        print(problem, file=sys.stderr)
        return 1
    if textures == 0:
        # Not a pack of the game's textures: nothing is left behind.
        shutil.rmtree(target, ignore_errors=True)
        print("@error no_textures", flush=True)
        return 1
    print(f"@done {textures}", flush=True)
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("--pack", type=Path, required=True, help="the pack: a folder or a .zip")
    parser.add_argument("--into", type=Path, required=True, help="the game's texture_replacements")
    arguments = parser.parse_args(argv)
    return install(arguments.pack, arguments.into)


if __name__ == "__main__":
    sys.exit(main())
