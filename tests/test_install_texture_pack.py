"""Tests of tools/install_texture_pack.py: a pack chosen as a folder or a .zip goes into its own folder.

Pruebas de tools/install_texture_pack.py: un paquete elegido como carpeta o .zip va a su carpeta.
"""

import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))

import install_texture_pack  # noqa: E402


def test_a_folder_is_copied_with_its_folders(tmp_path, capsys):
    pack = tmp_path / "My Pack"
    (pack / "sub").mkdir(parents=True)
    (pack / "sub" / "tex1_64x64_abc_5.png").write_bytes(b"png")
    into = tmp_path / "texture_replacements"
    assert install_texture_pack.install(pack, into) == 0
    assert (into / "My Pack" / "sub" / "tex1_64x64_abc_5.png").read_bytes() == b"png"
    assert "@done 1" in capsys.readouterr().out


def test_a_zip_is_unpacked_into_a_folder_named_after_it(tmp_path):
    pack = tmp_path / "pack.zip"
    with zipfile.ZipFile(pack, "w") as archive:
        archive.writestr("a/tex1_1x1_f_3.dds", b"dds")
    into = tmp_path / "texture_replacements"
    assert install_texture_pack.install(pack, into) == 0
    assert (into / "pack" / "a" / "tex1_1x1_f_3.dds").read_bytes() == b"dds"


def test_a_zip_cannot_write_outside_the_pack(tmp_path, capsys):
    pack = tmp_path / "evil.zip"
    with zipfile.ZipFile(pack, "w") as archive:
        archive.writestr("tex1_1x1_f_3.png", b"x")
        archive.writestr("../outside.png", b"x")
    into = tmp_path / "texture_replacements"
    assert install_texture_pack.install(pack, into) == 1
    assert not (tmp_path / "outside.png").exists()
    assert not (into / "evil").exists()
    assert "@error bad_zip" in capsys.readouterr().out


def test_something_without_textures_is_refused(tmp_path, capsys):
    pack = tmp_path / "notes"
    pack.mkdir()
    (pack / "readme.txt").write_text("hi")
    into = tmp_path / "texture_replacements"
    assert install_texture_pack.install(pack, into) == 1
    assert not (into / "notes").exists()
    assert "@error no_textures" in capsys.readouterr().out
