"""Private vehicle import bridge. Requires Python 3 and, for FBX/BLEND, Blender."""
import argparse
import pathlib
import stat
import subprocess
import tempfile
import zipfile

LIMIT = 256 * 1024 * 1024
SUPPORTED = {".obj", ".gltf", ".glb", ".fbx", ".blend"}


def extract_zip(source, destination):
    root = destination.resolve()
    with zipfile.ZipFile(source) as z:
        entries = z.infolist()
        if len(entries) > 10000 or sum(e.file_size for e in entries) > LIMIT:
            raise ValueError("Archive exceeds extraction budget")
        seen = set()
        for e in entries:
            name = e.filename.replace("\\", "/")
            path = pathlib.PurePosixPath(name)
            if (not name or path.is_absolute() or ".." in path.parts or
                    any(":" in part for part in path.parts) or
                    any(part.endswith((" ", ".")) or pathlib.PureWindowsPath(part).is_reserved()
                        for part in path.parts) or
                    stat.S_ISLNK(e.external_attr >> 16) or e.flag_bits & 1):
                raise ValueError("Unsafe or encrypted archive entry")
            key = str(path).casefold()
            if key in seen:
                raise ValueError("Duplicate archive entry")
            seen.add(key)
            target = root.joinpath(*path.parts)
            if not target.resolve().is_relative_to(root):
                raise ValueError("Archive path escapes destination")
        for e in entries:
            target = root.joinpath(*pathlib.PurePosixPath(e.filename.replace("\\", "/")).parts)
            if e.is_dir():
                target.mkdir(parents=True, exist_ok=True)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                with z.open(e) as src, target.open("xb") as dst:
                    remaining = e.file_size
                    while remaining:
                        block = src.read(min(65536, remaining))
                        if not block:
                            raise ValueError("Truncated archive")
                        dst.write(block)
                        remaining -= len(block)


def convert(source, output, blender, lod=False):
    source, output = source.resolve(), output.resolve()
    if source == output or output.exists():
        raise ValueError("Output must be a new file")
    if lod and any(output.with_name(output.stem + suffix).exists()
                   for suffix in ("-lod1.glb", "-lod2.glb")):
        raise ValueError("LOD outputs must be new files")
    if source.suffix.lower() not in {".fbx", ".blend"}:
        raise ValueError("Blender conversion supports FBX and BLEND")
    script = pathlib.Path(__file__).with_name("vehicle_porter_blender.py")
    args = [str(blender), "--background", "--factory-startup", "--disable-autoexec"]
    if source.suffix.lower() == ".blend":
        args.append(str(source))
    args += ["--python-exit-code", "1", "--python", str(script), "--",
             str(source), str(output)]
    if lod:
        args.append("--lod")
    subprocess.run(args, check=True)
    if not output.is_file():
        raise ValueError("Blender did not produce a GLB")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=pathlib.Path)
    parser.add_argument("--extract-to", type=pathlib.Path)
    parser.add_argument("--output", type=pathlib.Path)
    parser.add_argument("--blender", type=pathlib.Path)
    parser.add_argument("--lod", action="store_true", help="Generate experimental LOD GLBs")
    args = parser.parse_args()
    if args.extract_to:
        if args.extract_to.exists():
            parser.error("Extraction destination must be new")
        args.extract_to.mkdir(parents=True)
        extract_zip(args.source, args.extract_to)
    elif args.output and args.blender:
        convert(args.source, args.output, args.blender, args.lod)
    else:
        parser.error("Specify --extract-to or both --output and --blender")


if __name__ == "__main__":
    main()
