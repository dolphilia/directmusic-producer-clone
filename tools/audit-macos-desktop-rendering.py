#!/usr/bin/env python3
"""Check a signed macOS desktop candidate for linked JUCE rendering code."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
from pathlib import Path
import plistlib
import re
import shlex
import subprocess


GUI_MODULE = re.compile(r"\bjuce_(?:graphics|gui_[a-z]+)(?=[_./\s]|$)")
GUI_SYMBOL = re.compile(
    r"\bjuce::(?:AlertWindow|Button|Colour|Component|ComponentPeer|Drawable\w*|Font\w*|"
    r"GlyphArrangement|Graphics|Image\w*|LookAndFeel\w*|MouseCursor|MouseEvent|Path|Point|Rectangle|"
    r"RectangleList|ScrollBar|TextEditor|Typeface|Viewport)(?=\W|$)"
)
MACHO_HEADERS = {
    bytes.fromhex(header)
    for header in ("feedface", "cefaedfe", "feedfacf", "cffaedfe", "cafebabe", "bebafeca", "cafebabf", "bfbafeca")
}


def command(*args, cwd=None):
    return subprocess.check_output(args, cwd=cwd, text=True)


def compiled_object(entry):
    args = shlex.split(entry["command"])
    return args[args.index("-o") + 1]


def read_ninja_dependencies(build, objects):
    dependencies = {}
    for block in command("ninja", "-t", "deps", *objects, cwd=build).strip().split("\n\n"):
        rule, *headers = block.splitlines()
        target, delimiter, info = rule.partition(": #deps ")
        if not delimiter or not info.endswith("(VALID)"):
            raise RuntimeError(f"Missing current compiler dependencies for {target}")
        if int(info.split(",", 1)[0]) != len(headers):
            raise RuntimeError(f"Incomplete compiler dependencies for {target}")
        dependencies[target] = [path.strip() for path in headers]
    if dependencies.keys() != set(objects):
        raise RuntimeError("Ninja did not record dependencies for every desktop compile unit")
    return dependencies


def scan_compiler_dependencies(entry):
    args = shlex.split(entry["command"])
    output_index = args.index("-o")
    target = args[output_index + 1]
    del args[output_index:output_index + 2]
    args.remove("-c")
    output = command(*args, "-M", "-MT", "audit", cwd=entry["directory"])
    rule, delimiter, headers = output.replace("\\\n", " ").partition(":")
    if rule != "audit" or not delimiter or not headers.strip():
        raise RuntimeError(f"Missing compiler dependency output for {target}")
    return target, shlex.split(headers.replace("$$", "$"))


def read_compile_rules(build):
    commands = json.loads((build / "compile_commands.json").read_text())
    selected = [entry for entry in commands if "/apps/desktop/src/" in entry["file"]]
    if not selected:
        raise RuntimeError("No desktop compile commands were found")
    objects = [compiled_object(entry) for entry in selected]
    try:
        return read_ninja_dependencies(build, objects), "Ninja compiler dependency records"
    except (RuntimeError, subprocess.CalledProcessError):
        # Recover the compiler's complete include lists if the Ninja dependency log is incomplete.
        with ThreadPoolExecutor(max_workers=4) as executor:
            dependencies = dict(executor.map(scan_compiler_dependencies, selected))
        if dependencies.keys() != set(objects):
            raise RuntimeError("The compiler did not report dependencies for every desktop compile unit")
        return dependencies, "Compiler dependency scan with Release compile commands"


def link_command(build, executable):
    rules = command("ninja", "-t", "commands", "producer_desktop", cwd=build)
    for rule in reversed(rules.splitlines()):
        args = shlex.split(rule)
        if "-o" not in args:
            continue
        target = Path(args[args.index("-o") + 1])
        if target.name != executable.name or target.parent.name != "MacOS":
            continue
        start = args.index("&&") + 1 if args[:2] == [":", "&&"] else 0
        end = args.index("&&", start) if "&&" in args[start:] else len(args)
        return args[start:end]
    raise RuntimeError("Could not find the producer_desktop link command")


def text_hash(executable):
    dump = command("otool", "-s", "__TEXT", "__text", executable).splitlines()
    if len(dump) < 3:
        raise RuntimeError(f"Missing __TEXT,__text in {executable}")
    return hashlib.sha256("\n".join(dump[2:]).encode()).hexdigest()


def bundle_binaries(bundle):
    for path in sorted(bundle.rglob("*")):
        if not path.is_file() or path.is_symlink():
            continue
        with path.open("rb") as binary:
            if binary.read(4) in MACHO_HEADERS:
                yield path


def matches(lines, pattern):
    return [line for line in lines if pattern.search(line)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="Ninja Release with CMAKE_EXPORT_COMPILE_COMMANDS enabled")
    parser.add_argument("bundle", type=Path, help="Signed .app expanded from the distribution archive")
    parser.add_argument("output", type=Path, help="New directory for the audit evidence")
    paths = parser.parse_args()
    build = paths.build.resolve()
    bundle = paths.bundle.resolve()
    output = paths.output.resolve()
    output.mkdir()

    subprocess.run(["codesign", "--verify", "--deep", "--strict", bundle], check=True)
    with (bundle / "Contents/Info.plist").open("rb") as stream:
        executable = bundle / "Contents/MacOS" / plistlib.load(stream)["CFBundleExecutable"]
    archs = command("lipo", "-archs", executable).split()
    if archs != ["arm64"]:
        raise RuntimeError(f"Expected an arm64 Release, found {archs}")

    dependencies, dependency_source = read_compile_rules(build)
    with gzip.open(output / "compiler-dependencies.json.gz", "wt", encoding="utf-8") as stream:
        json.dump(dependencies, stream, indent=2)
    gui_dependencies = {}
    for target, headers in dependencies.items():
        forbidden = matches(headers, GUI_MODULE)
        if forbidden:
            gui_dependencies[target] = forbidden

    link = link_command(build, executable)
    (output / "link-command.txt").write_text(shlex.join(link) + "\n")
    relinked = output / "unstripped"
    link_map = output / "producer_desktop.map"
    link[link.index("-o") + 1] = str(relinked)
    subprocess.run([*link, f"-Wl,-map,{link_map}"], cwd=build, check=True)
    linked_symbols = command("nm", "-C", relinked)
    (output / "unstripped-symbols.txt").write_text(linked_symbols)
    gui_symbols = matches(linked_symbols.splitlines(), GUI_SYMBOL)
    gui_inputs = matches(link, GUI_MODULE)
    gui_map = matches(link_map.read_text(encoding="utf-8", errors="backslashreplace").splitlines(), GUI_MODULE)

    candidate_text = text_hash(executable)
    if candidate_text != text_hash(relinked):
        raise RuntimeError("The signed executable and audited relink have different code sections")

    libraries = {
        str(path.relative_to(bundle)): command("otool", "-L", path).splitlines()[1:]
        for path in bundle_binaries(bundle)
    }
    app_path = str(executable.relative_to(bundle))
    if app_path not in libraries:
        raise RuntimeError("The application executable was missing from the Mach-O inventory")
    if not any("@rpath/libreskia.dylib" in line for line in libraries[app_path]):
        raise RuntimeError("The application executable does not load the bundled Reskia library")
    bundled_gui = {path: names for path, lines in libraries.items()
                   if (names := matches([path, *lines], GUI_MODULE))}
    bundled_gui_paths = matches(
        sorted(str(path.relative_to(bundle)) for path in bundle.rglob("*")), GUI_MODULE
    )
    (output / "bundle-dynamic-dependencies.json").write_text(json.dumps(libraries, indent=2) + "\n")

    report = {
        "executableSha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
        "textSha256": candidate_text,
        "compileUnits": len(dependencies),
        "compilerDependencySource": dependency_source,
        "bundleMachOFiles": len(libraries),
        "compileUnitsWithGuiHeaders": len(gui_dependencies),
        "guiLinkInputs": len(gui_inputs),
        "guiLinkMapEntries": len(gui_map),
        "guiSymbolLines": len(gui_symbols),
        "bundleGuiPaths": len(bundled_gui_paths),
        "bundleFilesWithGuiDependencies": len(bundled_gui),
    }
    (output / "gui-findings.json").write_text(json.dumps({
        "compilerDependencies": gui_dependencies, "linkInputs": gui_inputs, "linkMap": gui_map,
        "symbols": gui_symbols, "bundleGuiPaths": bundled_gui_paths, "bundleDependencies": bundled_gui,
    }, indent=2) + "\n")
    summary = json.dumps(report, indent=2) + "\n"
    (output / "summary.json").write_text(summary)
    print(summary, end="")
    return int(any((gui_dependencies, gui_inputs, gui_map, gui_symbols, bundled_gui_paths, bundled_gui)))


if __name__ == "__main__":
    raise SystemExit(main())
