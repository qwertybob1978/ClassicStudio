#!/usr/bin/env python3
"""Tests and builds the C++ copies of the games.

    python build.py <program|all> <step...> --work <folder>

Steps: test (PC unit tests), golden (the C and the C++ program on the PC test backend, frame by
frame), dos, dosrun, amiga, atarist, arch, riscpc, mac, ide (the IDE's C++ templates, built the IDE's way). --work is a folder outside the repository.

The art, level, rule and sound headers are made from the game's assets by ClassicStudio itself
(tools/generate), so nothing is typed here twice. ClassicStudio must have been built once.
"""
import argparse
import json
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

CPP = Path(__file__).resolve().parent
REPO = CPP.parent.parent
CHECK_DIR = REPO / "platforms" / "panelspp" / "tests"

# name -> template, the C++ sources besides main.cpp that the tests need, and the keys of the game.
PROGRAMS = {
    # A program with only a character-cell edition has its template under "text" and no "template".
    "switchboard": {"text": "portable-puzzle", "model": ["board.cpp"], "keys": "wasd  r"},
    "cellar-chase": {"template": "cellar-chase+gfx", "model": ["maze.cpp"], "keys": "wasdwasdwasdpr"},
    "depot-shift": {"template": "depot-shift+gfx", "text": "depot-shift",
                    "model": ["depot.cpp", "session.cpp"], "keys": "wasd" * 8 + "urn"},
    "lucky-reels": {"template": "lucky-reels+gfx", "text": "lucky-reels",
                    "model": ["reels.cpp", "session.cpp"], "keys": "   ewws123", "rare": "pr"},
    "flip-fields": {"template": "flip-fields+gfx", "text": "flip-fields",
                    "model": ["flip.cpp", "session.cpp"], "keys": "wasd" * 4 + "    e",
                    "rare": "123pnhmr"},
    "twentyone-table": {"template": "twentyone-table+gfx", "text": "twentyone-table",
                        "model": ["blackjack.cpp", "session.cpp"], "keys": "   eadhhssd", "rare": "r"},
    "harbor-management": {"template": "harbor-management+gfx", "text": "harbor-management",
                          "model": ["company.cpp", "session.cpp"], "keys": "gdbbbslfmvvvu",
                          "rare": "1234"},
    "watershed-strategy": {"template": "watershed-strategy+gfx", "text": "watershed-strategy",
                           "model": ["realm.cpp", "session.cpp"],
                           "keys": "wasd" * 3 + "gfbnree", "rare": "1"},
    "touchline-football": {"template": "touchline-football+gfx", "text": "touchline-football",
                           "model": ["match.cpp", "session.cpp"], "keys": "wasd" * 3 + "gpt ike",
                           "rare": "r"},
    "ember-ledges": {"template": "ember-ledges+gfx", "model": ["world.cpp"], "keys": "addwww es",
                     "rare": "pr"},
    "starfall-guard": {"template": "starfall-guard+gfx", "model": ["world.cpp"],
                       "keys": "ad    s", "rare": "pr"},
    "canyon-strike": {"template": "canyon-strike+gfx", "model": ["world.cpp"],
                      "keys": "wsadxx    ", "rare": "pr"},
    "torchlight-crypt": {"template": "torchlight-crypt+gfx", "model": ["world.cpp"],
                         "keys": "wsaddddssx  ", "rare": "pr"},
    "comet-courier": {"template": "comet-courier+gfx", "model": ["world.cpp"],
                      "keys": "adddwwwsx  ", "rare": "pr"},
    "orbit-pinball": {"template": "orbit-pinball+gfx", "model": ["world.cpp", "physics.cpp"],
                      "keys": "aadd    zm", "rare": "wsprx"},
    "sunset-circuit": {"template": "sunset-circuit+gfx", "model": ["world.cpp", "road.cpp"],
                       "keys": "wwwwaadds", "rare": "xpr",
                       # the reduced edition is what the Amiga builds
                       "variants": {"reduced": ["-DRACE_REDUCED=1"]}},
    "vector-arena": {"template": "vector-arena+gfx", "model": ["arena.cpp"],
                     "keys": "aadd wws   ", "rare": "p"},
    "pong-duel": {"template": "pong-duel+gfx", "text": "pong-duel", "model": ["match.cpp"],
                  "keys": "wsiikk  ad", "rare": "op\r"},
    "crypt-delve": {"template": "crypt-delve+gfx", "text": "crypt-delve", "model": ["delve.cpp"],
                    "keys": "wsadwsad  ", "rare": "q"},
    # The expedition games share the sources of games/expedition and, for the maps, expedition-grid.
    "bellroot-caravan": {"template": "bellroot-caravan+gfx", "text": "bellroot-caravan",
                         "shared": ["expedition", "expedition-grid"],
                         "model": ["caravan.cpp", "../expedition-grid/atlas.cpp"],
                         "keys": "wwssaaddddee   kin f", "rare": "q"},
    "floodplain-signals": {"template": "floodplain-signals+gfx", "text": "floodplain-signals",
                           "shared": ["expedition", "expedition-grid"],
                           "model": ["campaign.cpp", "../expedition-grid/atlas.cpp"],
                           "keys": "wasd" * 3 + "eeeenr", "rare": "q"},
    "glass-archive": {"template": "glass-archive+gfx", "shared": ["expedition", "expedition-grid"],
                      "model": ["heist.cpp", "../expedition-grid/atlas.cpp"],
                      "keys": "wasd" * 3 + "ee", "rare": "q"},
    "kiln-circuit": {"template": "kiln-circuit+gfx", "shared": ["expedition"], "model": ["bout.cpp"],
                     "keys": "adefgr  jluiop", "rare": "mhqv"},
    "metro-planner": {"template": "metro-planner+gfx", "model": ["city.cpp"],
                      "keys": "wasd" * 4 + "    12345456786nnnnnpv+-e", "rare": "RC"},
    # The flight games have their own art and screen size per machine: "native" is the Hercules export.
    "thistle-raid": {"template": "thistle-raid+gfx", "shared": ["flight"], "model": ["raid.cpp"],
                     "keys": "rrrrwwssaadd    eef", "native": "dos-8088-hercules",
                     # As the C game: no CGA, no Acorn, and the Atari ST's monochrome screen only.
                     "videos": ["vga", "hercules"], "st": "atari-st-mono", "skip": ["arch", "riscpc"]},
    "lantern-reach": {"template": "lantern-reach+gfx", "shared": ["flight"], "model": ["reach.cpp"],
                      "keys": "wsad" * 3 + "rfrf    eef", "native": "dos-8088-hercules",
                      "videos": ["vga", "hercules"], "st": "atari-st-mono", "skip": ["arch", "riscpc"]},
    # Ridgefall is not one of the portable games: a DOS VGA program with a renderer in C and maps in
    # files, so it has test, golden and build steps of its own (Builder.ridge_*).
    "ridgefall": {"template": "ridgefall", "ridge": True, "videos": ["vga"],
                  "skip": ["amiga", "atarist", "arch", "riscpc", "mac", "editions"]},
    # Mars Conquest has a colour screen with a side panel of its own per machine, and native 1-bit
    # screens ("exports": the sources of other hardware; "panels": another machine's colour panel).
    "mars-conquest": {"template": "mars-conquest+gfx", "model": ["world.cpp", "paths.cpp", "ai.cpp", "save.cpp"],
                      "keys": "wwkkjjll    asbhfxrvg123\r\rm+", "rare": "po", "seeds": 9, "frames": 9000,
                      "prefix": "\r.....\r", "skip": ["arch", "riscpc"], "dosflags": ["-zt=256"],
                      "exports": {"hercules1": ("dos-8088-hercules", 31320), "mac1": ("mac-plus-68k", 21888),
                                  "stmono": ("atari-st-mono", 32000)},
                      "panels": {"amiga": "mars_amiga.h", "stcolour": "mars_st.h", "maccolour": "mars_mac.h"}},
    "hcm": {"template": "hcm+gfx", "text": "hcm", "model": ["museum.cpp"],
            "keys": "123456789" * 2 + "  bbbgnac" + "cmsk", "rare": "rpy\r"},
}

GCC = os.environ.get("MINGW_BIN", r"C:\msys64\mingw64\bin")
WATCOM = os.environ.get("WATCOM", r"C:\WATCOM")
DOSBOX = os.environ.get("DOSBOX_X", str(Path(os.environ.get("LOCALAPPDATA", "")) /
                                          "Temp/dbx/x/bin/x64/Release/dosbox-x.exe"))
STRICT = ["-std=c++98", "-Wall", "-Wextra", "-Werror", "-pedantic"]
DOS_PROFILES = {
    "vga": ("dos-80386-vga", "GFX_VGA"),
    "hercules": ("dos-8088-hercules", "GFX_HERC"),
    "cga640": ("dos-8088-cga-640", "GFX_CGA2"),
    "cga320": ("dos-8088-cga-320-palette0", "GFX_CGA4"),
}
AMIGA_CXX = "-std=c++98 -fno-exceptions -fno-rtti -fcheck-new"
# The C headers of the portable games define static functions that not every file uses.
GCC_WARN = "-Wall -Wno-unused-function -Wno-unused-variable"


def run(command, cwd=None, env=None, quiet=False):
    full = dict(os.environ, **(env or {}))
    done = subprocess.run([str(c) for c in command], cwd=cwd, env=full, capture_output=True,
                          text=True, errors="replace", timeout=900)
    text = done.stdout + done.stderr
    if done.returncode != 0:
        raise RuntimeError(f"{Path(str(command[0])).name} failed ({done.returncode}):\n{text[-4000:]}")
    if not quiet and re.search(r"\bwarning\b", text, re.I):
        print(text[-3000:])
    return text


def backends(folder):
    return [*folder.glob("retro_gfx_*.c"), *folder.glob("retro_game_*.c")]


def libraries(folder):
    """The C files of a game that are neither its program nor a platform backend (meshes, input)."""
    return sorted(p for p in folder.glob("*.c")
                  if p.name != "main.c" and not p.name.startswith(("retro_gfx_", "retro_game_")))


class Builder:
    def __init__(self, work, text=False):
        self.text = text  # the character-cell edition
        self.work = work
        self.generator = None
        self.generator_env = {}

    def generate(self, *arguments, out):
        if out.exists():
            shutil.rmtree(out)
        self.build_generator()
        run([self.generator, REPO] + [a if a != "OUT" else out for a in arguments],
            env=self.generator_env, quiet=True)

    def build_generator(self):
        if self.generator is None:
            artifacts = self.work / "generator"
            run(["dotnet", "build", CPP / "tools" / "generate" / "Generate.csproj",
                 "--artifacts-path", artifacts, "-v", "q"], quiet=True)
            self.generator = next(artifacts.rglob("Generate.exe"))

    def template(self, name):
        return PROGRAMS[name]["text" if self.text else "template"]

    def folders(self, name):
        return [CPP / "games" / f for f in [name, *PROGRAMS[name].get("shared", [])]]

    def sources(self, name):
        return [s for folder in self.folders(name) for s in sorted(folder.glob("*.cpp"))]

    def headers(self, name):
        return [h for folder in [CPP / "common", *self.folders(name)] for h in folder.glob("*.hpp")]

    def include_folders(self, name):
        return [CPP / "common", *self.folders(name)]

    def includes(self, name, generated):
        return [a for folder in [*self.include_folders(name), generated] for a in ("-I", folder)]

    def host(self, name, hardware=None):
        out = self.work / name / ("host-" + hardware if hardware else "host")
        self.generate("host", self.template(name), "OUT", *([hardware] if hardware else []), out=out)
        shutil.copy(REPO / "src/ClassicMacIde.Core/Platforms/Source/Games/retro_gfx_host.h", out)
        return out

    # ---- PC -----------------------------------------------------------------

    # ---- Ridgefall ------------------------------------------------------------

    def ridge_sources(self, name):
        """The sources and maps of the C project, from the assets."""
        prj = self.project(name, "dos-x86", "dos-80386-vga", "host")
        return prj / "src", prj / "build"

    def ridge_test(self, name):
        src, _ = self.ridge_sources(name)
        out = self.work / name / "test-objects"
        out.mkdir(parents=True, exist_ok=True)
        env = self.gcc_env()
        run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", "-I", src, "-c", src / "retro_terrain.c",
             "-o", out / "retro_terrain.o"], env=env, quiet=True)
        run([Path(GCC) / "g++.exe", *STRICT, *self.includes(name, src), "-I", CHECK_DIR,
             CPP / "tests" / "test_ridgefall.cpp", CPP / "games" / name / "ridge.cpp", out / "retro_terrain.o",
             "-o", out / "test.exe"], env=env)
        print("  " + run([out / "test.exe"], env=env).strip().splitlines()[-1])

    def ridge_golden(self, name):
        """The C and the C++ game on the same maps and keys: state every tick, frame and palette every fifth."""
        src, maps = self.ridge_sources(name)
        out = self.work / name / "golden"
        out.mkdir(parents=True, exist_ok=True)
        env = self.gcc_env()
        run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", "-I", src, "-c", src / "retro_terrain.c",
             "-o", out / "retro_terrain.o"], env=env, quiet=True)
        run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", "-I", src, "-I", CPP / "tests",
             CPP / "tests" / "ridge_golden.c", out / "retro_terrain.o", "-o", out / "c.exe"], env=env, quiet=True)
        run([Path(GCC) / "g++.exe", "-std=c++98", "-O1", "-Wall", *self.includes(name, src), "-I", CPP / "tests",
             CPP / "tests" / "ridge_golden.cpp", CPP / "games" / name / "ridge.cpp",
             CPP / "games" / name / "paint.cpp", out / "retro_terrain.o", "-o", out / "cpp.exe"], env=env, quiet=True)
        total = 0
        for mission in range(4):
            for seed in range(4):
                arguments = [maps / f"MAP{mission + 1}.DAT", str(mission), str(seed * 977 + 5)]
                results = [run([out / f"{which}.exe", *arguments], env=env, quiet=True) for which in ("c", "cpp")]
                if results[0] != results[1]:
                    a, b = results[0].splitlines(), results[1].splitlines()
                    line = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                    raise RuntimeError(f"{name} mission {mission} seed {seed}: differs at line {line}")
                total += results[0].count("\n")
        print(f"  C and C++ identical over {total} ticks and frames")

    def ridge_dos(self, name):
        env = {"WATCOM": WATCOM, "INCLUDE": os.path.join(WATCOM, "H"),
               "PATH": os.pathsep.join([os.path.join(WATCOM, "binnt64"), os.path.join(WATCOM, "binnt"),
                                        os.environ["PATH"]])}
        tool = lambda t: os.path.join(WATCOM, "binnt64", t + ".exe")
        src, maps = self.ridge_sources(name)
        # VGA is what the IDE offers; the two 1-bit switches of the source are compiled as well.
        for video, define in [("vga", []), ("hercules", ["-dGFX_HERC"]), ("cga", ["-dGFX_CGA2"])]:
            out = self.work / name / ("dos-" + video) / "cpp"
            if out.exists():
                shutil.rmtree(out)
            out.mkdir(parents=True)
            flags = ["-q", "-bt=dos", "-3", "-ml", "-ox", "-s", *define, "-i=" + str(src)]
            run([tool("wcc"), *flags, "-fo=retro_terrain.obj", src / "retro_terrain.c"], cwd=out, env=env, quiet=True)
            for source in self.sources(name):
                run([tool("wpp"), "-wx", "-we", "-wcd=14", *flags, "-i=" + str(CPP / "games" / name),
                     "-fo=" + source.stem + ".obj", source], cwd=out, env=env)
            run([tool("wcl"), "-q", "-bt=dos", "-ml", "-k8192", "-fe=RIDGE.EXE",
                 *sorted(p.name for p in out.glob("*.obj"))], cwd=out, env=env)
            for path in maps.glob("MAP*.DAT"):
                shutil.copy(path, out)
            print(f"  dos {video}: RIDGE.EXE {(out / 'RIDGE.EXE').stat().st_size} bytes")

    def ridge_dosrun(self, name):
        """The program plays by itself for five seconds and writes RIDGE.LOG."""
        for video, machine in (("vga", "svga_s3"), ("hercules", "hercules"), ("cga", "cga")):
            out = self.work / name / ("dos-" + video) / "cpp"
            log = out / "RIDGE.LOG"
            log.unlink(missing_ok=True)
            (out / "x.conf").write_text(
                f"[dosbox]\nmachine={machine}\nquit warning=false\n[cpu]\ncputype=386\ncycles=max\n[autoexec]\n"
                f"mount c \"{out}\"\nc:\nRIDGE.EXE /T:5\nexit\n")
            subprocess.run([DOSBOX, "-conf", "x.conf", "-fastlaunch", "-nomenu"], cwd=out,
                           capture_output=True, timeout=120,
                           env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"))
            if not log.exists():
                raise RuntimeError(f"dos {video}: the program wrote no RIDGE.LOG")
            print(f"  dos {video}: " + " ".join(log.read_text().split()))

    def ridge_ide(self, name):
        prj = self.work / name / "ide-dos"
        self.generate("project", "dos-x86", "dos-80386-vga", "cpp-ridgefall", "OUT", out=prj)
        run(["cmd.exe", "/d", "/c", REPO / "platforms/dos/runtime/build.bat", prj], quiet=True,
            env={"WATCOM": WATCOM, "FREERTOSX86_DISPLAY": "vga"})
        print(f"  ide dos vga: RIDGE.EXE {(prj / 'build/RIDGE.EXE').stat().st_size} bytes, "
              f"{len(list((prj / 'build').glob('MAP*.DAT')))} maps")

    def test(self, name):
        generated = self.host(name)
        exe = self.work / name / "test.exe"
        models = [CPP / "games" / name / m for m in PROGRAMS[name]["model"]]
        objects = self.objects(generated, self.work / name / "test-objects", ["-DRETRO_GRAPHICS=1"],
                               self.gcc_env())
        if objects and (generated / "retro_gfx_host.c").exists():  # the libraries draw
            backend = self.work / name / "test-objects" / "retro_gfx_host.o"
            run([Path(GCC) / "gcc.exe", "-std=gnu99", "-I", generated, "-c", generated / "retro_gfx_host.c",
                 "-o", backend], env=self.gcc_env(), quiet=True)
            objects.append(backend)
        run([Path(GCC) / "g++.exe", *STRICT, *self.includes(name, generated), "-I", CHECK_DIR,
             CPP / "tests" / f"test_{name.replace('-', '_')}.cpp", *models, *objects, "-o", exe],
            env=self.gcc_env())
        print("  " + run([exe], cwd=self.work / name, env=self.gcc_env()).strip().splitlines()[-1])

    def objects(self, folder, out, defines, env):
        """Compiles the game's C libraries for the PC."""
        out.mkdir(parents=True, exist_ok=True)
        result = []
        for source in libraries(folder):
            obj = out / (source.stem + ".o")
            run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", *defines, "-I", folder,
                 "-c", source, "-o", obj], env=env, quiet=True)
            result.append(obj)
        return result

    def gcc_env(self):
        return {"PATH": GCC + os.pathsep + os.environ["PATH"]}

    def golden(self, name):
        """The C program and the C++ program see the same keys; every frame looked at must match."""
        program = PROGRAMS[name]
        generated = self.host(name)
        if self.text:
            self.golden_text(name, generated)
            return
        gfx = True
        variants = {"colour": [], "mac": ["-DRETRO_HOST_MONO=1"], "hercules": ["-DRETRO_HOST_MONO=2"],
                    **program.get("variants", {})}
        wrap = CPP / "tools" / "trace.c"
        wraps = "-Wl," + ",".join(f"--wrap={f}" for f in ("retro_gfx_tone", "retro_gfx_present"))
        total = 0
        exports = {variant: generated for variant in variants}
        if "native" in program:
            variants["native"] = [f"-DCMS_MONO_BYTES={90 * 348}"]
            exports["native"] = self.host(name, program["native"])
        for variant, (hardware, size) in program.get("exports", {}).items():
            variants[variant] = [f"-DCMS_MONO_BYTES={size}"]
            exports[variant] = self.host(name, hardware)
        for variant, panel in program.get("panels", {}).items():
            variants[variant] = ["-DCMS_MARS_POINTER=1"]
            exports[variant] = self.panel(name, generated, variant, panel)
        for variant, defines in variants.items():
            generated = exports[variant]
            out = self.work / name / ("golden-" + variant)
            out.mkdir(parents=True, exist_ok=True)
            defines = ["-DRETRO_GRAPHICS=1", "-DRETRO_GFX_CELL_DIFF=1", *defines] if gfx else defines
            env = self.gcc_env()
            objects = self.objects(generated, out, defines, env)
            # flight_mono.c takes the place of the host's drawing calls: it comes first.
            link = [wraps, *(["-Wl,--allow-multiple-definition"] if variant == "native" else [])]
            for source in [generated / "retro_gfx_host.c", wrap]:
                obj = out / (source.stem + ".o")
                run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", *defines, "-I", generated,
                     "-c", source, "-o", obj], env=env, quiet=True)
                objects.append(obj)
            run([Path(GCC) / "gcc.exe", "-std=gnu99", "-O1", *defines, "-I", generated,
                 generated / "main.c", *objects, *link, "-o", out / "c.exe"], env=env, quiet=True)
            run([Path(GCC) / "g++.exe", "-std=c++98", "-O1", "-Wall", *defines,
                 *self.includes(name, generated), *self.sources(name), *objects, *link,
                 "-o", out / "cpp.exe"], env=env, quiet=True)
            total += self.compare(name, variant, out, env)
        print(f"  C and C++ identical over {total} frames and sound calls")

    def panel(self, name, generated, variant, panel):
        """A copy of the host's sources with another machine's Mars panel."""
        out = self.work / name / ("host-" + variant)
        if out.exists():
            shutil.rmtree(out)
        shutil.copytree(generated, out)
        games = REPO / "src/ClassicMacIde.Core/Platforms/Source/Games"
        shutil.copy(games / panel, out / "mars_target.h")
        macro = {"mars_amiga.h": "AMIGA", "mars_st.h": "ST", "mars_mac.h": "MAC"}[panel]
        edition = out / "mars_edition.h"
        text = edition.read_text()
        if "#define MARS_EDITION_DOS 1" not in text:
            raise RuntimeError("mars_edition.h does not name the DOS edition")
        edition.write_text(text.replace("#define MARS_EDITION_DOS 1", f"#define MARS_EDITION_{macro} 1"))
        return out

    def golden_text(self, name, generated):
        out = self.work / name / "golden-text"
        out.mkdir(parents=True, exist_ok=True)
        env = self.gcc_env()
        obj = out / "text_trace.o"
        run([Path(GCC) / "gcc.exe", "-std=gnu99", "-I", generated, "-c", CPP / "tools" / "text_trace.c",
             "-o", obj], env=env, quiet=True)
        others = self.objects(generated, out, [], env)
        run([Path(GCC) / "gcc.exe", "-std=gnu99", "-I", generated, generated / "main.c", obj, *others,
             "-o", out / "c.exe"], env=env, quiet=True)
        run([Path(GCC) / "g++.exe", "-std=c++98", "-Wall", *self.includes(name, generated),
             *self.sources(name), obj, *others, "-o", out / "cpp.exe"], env=env, quiet=True)
        total = self.compare(name, "text", out, env)
        print(f"  C and C++ identical over {total} screen calls")

    def compare(self, name, variant, out, env):
            program = PROGRAMS[name]
            total = 0
            for seed in range(program.get("seeds", 6)):
                keys = self.script(program, seed)
                results = []
                for which in ("c", "cpp"):
                    folder = out / f"{which}{seed}"
                    if folder.exists():
                        shutil.rmtree(folder)
                    folder.mkdir(parents=True)
                    run([out / f"{which}.exe"], cwd=folder, quiet=True,
                        env=dict(env, RETRO_HOST_KEYS=keys, CMS_TRACE="trace.txt"))
                    results.append((folder / "trace.txt").read_bytes())
                if results[0] != results[1]:
                    a, b = results[0].splitlines(), results[1].splitlines()
                    line = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                    raise RuntimeError(f"{name} {variant} script {seed}: differs at trace line {line}")
                total += results[0].count(b"\n")
            return total

    @staticmethod
    def script(program, seed):
        """Random play: mostly idle frames, some keys. Kept under the environment's size limit."""
        chance = random.Random(seed)
        keys = program["keys"]
        extra = program.get("rare", "")
        rate = (0.02, 0.08, 0.3)[seed % 3]
        out = []
        for _ in range(program.get("frames", 3000)):
            if chance.random() < rate:
                pick = chance.choice(keys)
                if extra and chance.random() < 0.03:
                    pick = chance.choice(extra)
                out.append(pick)
            else:
                out.append(".")
        return program.get("prefix", "") + "".join(out)

    # ---- targets --------------------------------------------------------------

    def project(self, name, platform, profile, folder):
        out = self.work / name / folder
        self.generate("project", platform, profile, self.template(name), "OUT", out=out)
        return out

    def dos(self, name):
        env = {"WATCOM": WATCOM, "INCLUDE": os.path.join(WATCOM, "H"),
               "PATH": os.pathsep.join([os.path.join(WATCOM, "binnt64"), os.path.join(WATCOM, "binnt"),
                                        os.environ["PATH"]])}
        tool = lambda t: os.path.join(WATCOM, "binnt64", t + ".exe")
        # The character-cell edition is one program for every screen.
        profiles = {"text": ("dos-8088-hercules", "")} if self.text else DOS_PROFILES
        if not self.text:
            profiles = {v: p for v, p in profiles.items() if v in PROGRAMS[name].get("videos", DOS_PROFILES)}
        for video, (profile, define) in profiles.items():
            prj = self.project(name, "dos-x86", profile, "dos-" + video)
            src = prj / "src"
            out = prj / "cpp"
            out.mkdir()
            flags = ["-q", "-bt=dos", "-0", "-fpi", "-ml", "-ox", "-oh", "-oi", "-ol+",
                     *([] if self.text else ["-dRETRO_GFX_CELL_DIFF=1", "-dRETRO_GRAPHICS=1", "-d" + define]),
                     "-i=" + str(REPO / "platforms" / "dos" / "runtime"), "-i=" + str(src),
                     *PROGRAMS[name].get("dosflags", [])]
            for backend in [*backends(src), *libraries(src)]:
                run([tool("wcc"), "-za99", *flags, "-fo=" + backend.stem + ".obj", backend],
                    cwd=out, env=env, quiet=True)
            if self.text:  # the Hercules routines of the text backend
                run([tool("wasm"), "-q", "-0", "-fo=hgc.obj", REPO / "platforms" / "dos" / "runtime" / "hgc.asm"],
                    cwd=out, env=env, quiet=True)
            for source in self.sources(name):
                # W014 (unused): the C headers of the portable games define static functions and
                # tables that not every file uses.
                # W716: retro_art.h, included by the views, narrows in a conditional expression.
                art = ["-wcd=716"] if source.name.endswith(("view.cpp", "screen.cpp")) else []
                run([tool("wpp"), "-wx", "-we", "-wcd=14", *art, *flags, *["-i=" + str(f) for f in self.include_folders(name)],
                     "-fo=" + source.stem + ".obj", source], cwd=out, env=env)
            run([tool("wcl"), "-q", "-bt=dos", "-ml", "-fe=GAME.EXE", *sorted(p.name for p in out.glob("*.obj"))],
                cwd=out, env=env)
            print(f"  dos {video}: GAME.EXE {(out / 'GAME.EXE').stat().st_size} bytes")

    def dosrun(self, name):
        """Starts the VGA and Hercules programs in DOSBox-X, types Q and waits for them to end."""
        machines = (("text", "hercules"),) if self.text else (("vga", "svga_s3"), ("hercules", "hercules"))
        for video, machine in machines:
            out = self.work / name / ("dos-" + video) / "cpp"
            if not (out / "GAME.EXE").exists():
                raise RuntimeError(f"dos {video}: there is no GAME.EXE; run the dos step first")
            done = out / "DONE.TXT"
            done.unlink(missing_ok=True)
            (out / "x.conf").write_text(
                f"[dosbox]\nmachine={machine}\nquit warning=false\n[cpu]\ncycles=max\n[autoexec]\n"
                f"mount c \"{out}\"\nc:\nautotype -w 4 -p 1 q q\nGAME.EXE\n"
                "if errorlevel 1 goto bad\necho OK > DONE.TXT\n:bad\nexit\n")
            # The exit code is not used: DOSBox-X can crash while closing when autotype still runs.
            subprocess.run([DOSBOX, "-conf", "x.conf", "-fastlaunch", "-nomenu"], cwd=out,
                           capture_output=True, timeout=120,
                           env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"))
            if not done.exists():
                raise RuntimeError(f"dos {video}: the program did not end normally")
            print(f"  dos {video}: started and quit in DOSBox-X")

    @staticmethod
    def wsl_path(path):
        path = str(path).replace("\\", "/")
        return "/mnt/" + path[0].lower() + path[2:]

    def amiga(self, name):
        prj = self.project(name, "amiga", "amiga-500", "amiga")
        step = json.loads((prj / "plan.json").read_text())["Steps"][0]
        flags = re.search(r"m68k-amigaos-gcc (.*?) -o ", step["Arguments"][-1]).group(1)
        src = self.wsl_path(prj / "src")
        includes = " ".join(f"-I'{self.wsl_path(f)}'" for f in self.include_folders(name))
        cpps = " ".join(f"'{self.wsl_path(s)}'" for s in self.sources(name))
        c_files = [*backends(prj / "src"), *libraries(prj / "src")]
        compile_c = " && ".join(f"m68k-amigaos-gcc {flags} -c '{self.wsl_path(f)}' -o {f.stem}.o"
                                for f in c_files)
        c_objects = " ".join(f"{f.stem}.o" for f in c_files)
        script = (f"export PATH=~/amiga/opt/bin:$PATH && cd '{self.wsl_path(prj / 'build')}' && "
                  f"{compile_c} && "
                  f"m68k-amigaos-g++ {flags} {AMIGA_CXX} {GCC_WARN} {includes} -I'{src}' {cpps} {c_objects} -o game && "
                  "stat -c 'amiga: game %s bytes' game")
        print("  " + run(["wsl.exe", "-e", "bash", "-lc", script]).strip().splitlines()[-1])

    def atarist(self, name):
        root = os.environ.get("ATARI_GCC_HOME", r"G:\EMULATOR\atari-st\toolchain\mingw64")
        self.generator_env = {"ATARI_GCC_HOME": root}
        prj = self.project(name, "atari-st", PROGRAMS[name].get("st", "atari-st-color"), "atarist")
        step = json.loads((prj / "plan.json").read_text())["Steps"][0]
        arguments = step["Arguments"]
        flags = [a for a in arguments[:arguments.index("-o")] if a != "-std=gnu99"]
        compile_flags = [a for a in flags if a != "-s" and not a.startswith("-L")]
        env = step["Environment"]
        out = prj / "build"
        atari = [*(prj / "src").glob("retro_gfx_atari*.c"), *(prj / "src").glob("retro_game_atari*.c")]
        gxx = step["FileName"].replace("-gcc.exe", "-g++.exe")
        objects = []
        for source in [*atari, *libraries(prj / "src")]:
            obj = out / (source.stem + ".o")
            run([step["FileName"], *compile_flags, "-std=gnu99", "-c", source, "-o", obj],
                env=env, quiet=True)
            objects.append(obj)
        for source in self.sources(name):
            obj = out / (source.stem + ".o")
            run([gxx, *compile_flags, *AMIGA_CXX.split(), *GCC_WARN.split(),
                 *[a for f in self.include_folders(name) for a in ("-I", f)],
                 "-I", prj / "src", "-c", source, "-o", obj], env=env)
            objects.append(obj)
        # Linked by the C compiler: no C++ runtime is needed, and libstdc++ does not work here.
        run([step["FileName"], *flags, "-o", out / "game.prg", *objects], env=env)
        print(f"  atarist: game.prg {(out / 'game.prg').stat().st_size} bytes")

    def acorn(self, name, platform, profile):
        compiler = os.environ.get("RISCOS_GCC", "/mnt/g/EMULATOR/archimedes/toolchain/apcs26")
        self.generator_env = {"RISCOS_GCC": compiler}
        prj = self.project(name, platform, profile, platform)
        script = json.loads((prj / "plan.json").read_text())["Steps"][0]["Arguments"][-1]
        main = re.search(r'"\$P/bin/gcc" -c ([^;]*?) "\$\(wslpath -a \'[^\']*/src/main\.c\'\)" -o \'main\.o\';', script)
        if not main:
            raise RuntimeError("the build plan changed: main.c step not found")
        flags = main.group(1)
        src = self.wsl_path(prj / "src")
        common = self.wsl_path(CPP / "common")
        includes = " ".join(f"-I'{self.wsl_path(f)}'" for f in self.include_folders(name))
        steps = []
        objects = []
        cxx = flags.replace(" -ffreestanding", "")
        for source in self.sources(name):
            obj = f"cpp_{source.stem}.o"
            first = f"-include '{common}/cms_main.h' " if source.name == "main.cpp" else ""
            steps.append(f'"$P/bin/g++" -c {cxx} {first}-fno-exceptions -fno-rtti -fcheck-new {includes} '
                         f"'{self.wsl_path(source)}' -o {obj};")
            objects.append(f"'{obj}'")
        steps.append(f'"$P/bin/gcc" -c {flags} \'{common}/pure_virtual.c\' -o pure_virtual.o;')
        objects.append("'pure_virtual.o'")
        script = script[:main.start()] + " ".join(steps) + script[main.end():]
        script = script.replace("'main.o'", " ".join(objects))
        run(["wsl.exe", "-e", "bash", "-lc", script])
        size = max(p.stat().st_size for p in (prj / "build").glob("RunImage"))
        print(f"  {platform}: RunImage {size} bytes")

    def arch(self, name):
        self.acorn(name, "archimedes", "arc-a3000")

    def riscpc(self, name):
        self.acorn(name, "riscpc", "riscpc-610")

    def mac(self, name):
        prj = self.project(name, "mac", "mac-plus-68k", "mac")
        src = prj / "src"
        for source in [*self.sources(name), *self.headers(name)]:
            shutil.copy(source, src / source.name)
        (src / "main.c").unlink()
        cmake = (src / "CMakeLists.txt").read_text()
        # No C++ runtime here: do not try to link a test program, and link with the C compiler.
        cmake = cmake.replace("project(DesignerForm C)",
                              "set(CMAKE_CXX_COMPILER_WORKS TRUE)\nproject(DesignerForm C CXX)")
        cmake = cmake.replace("main.c ", " ".join(s.name for s in self.sources(name)) + " ")
        cmake += ("\ntarget_compile_options(DesignerForm PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=c++98 "
                  "-fno-exceptions -fno-rtti -fcheck-new>)\n"
                  "set_target_properties(DesignerForm PROPERTIES LINKER_LANGUAGE C)\n")
        (src / "CMakeLists.txt").write_text(cmake)
        build = self.work / name / "mac-build"
        if build.exists():
            shutil.rmtree(build)
        run(["wsl.exe", "-e", "bash", self.wsl_path(REPO / "scripts/wsl/build-hello-mac.sh"),
             self.wsl_path(src), self.wsl_path(build), "DesignerForm"], quiet=True)
        print(f"  mac: DesignerForm.dsk {(build / 'DesignerForm.dsk').stat().st_size} bytes")


    # ---- the IDE's own build of its C++ templates ------------------------------

    IDE_TARGETS = [("amiga", "amiga-500"), ("atari-st", "atari-st-color"), ("archimedes", "arc-a3000"),
                   ("riscpc", "riscpc-610")]

    def editions(self, name):
        """Builds the windowed, Workbench, high-resolution and two-machine editions of the C++ template."""
        self.generator_env = {
            "ATARI_GCC_HOME": os.environ.get("ATARI_GCC_HOME", r"G:\EMULATOR\atari-st\toolchain\mingw64"),
            "RISCOS_GCC": os.environ.get("RISCOS_GCC", "/mnt/g/EMULATOR/archimedes/toolchain/apcs26")}
        self.build_generator()
        lines = run([self.generator, REPO, "editions", self.template(name)], quiet=True).splitlines()
        failed = []
        for platform, profile, template, display in (line.split() for line in lines if line.count(" ") == 3):
            out = self.work / name / ("edition-" + profile + ("-win" if template.endswith("+win") else ""))
            if template.startswith("cpp-link-"):
                out = out.with_name(out.name + "-link")
            label = f"{platform} {profile} {template}"
            try:
                self.generate("project", platform, profile, template, "OUT", out=out)
                if platform == "dos-x86":
                    run(["cmd.exe", "/d", "/c", REPO / "platforms/dos/runtime/build.bat", out], quiet=True,
                        env={"WATCOM": WATCOM, "FREERTOSX86_DISPLAY": display})
                elif platform == "mac":
                    build = Path(str(out) + "-build")
                    if build.exists():
                        shutil.rmtree(build)
                    run(["wsl.exe", "-e", "bash", self.wsl_path(REPO / "scripts/wsl/build-hello-mac.sh"),
                         self.wsl_path(out / "src"), self.wsl_path(build), "DesignerForm"], quiet=True)
                else:
                    plan = json.loads((out / "plan.json").read_text())
                    if plan["Missing"]:
                        raise RuntimeError(f"missing {plan['Missing']}")
                    for step in plan["Steps"]:
                        run([step["FileName"], *step["Arguments"]], cwd=step["WorkingDirectory"],
                            env=step["Environment"], quiet=True)
                print(f"  built {label}")
            except (RuntimeError, subprocess.TimeoutExpired, OSError) as error:
                print(f"  FAILED {label}: {error}")
                failed.append(label)
        if failed:
            raise RuntimeError(f"{len(failed)} editions failed")

    def ide(self, name):
        """Makes the project New Project makes for the C++ template and builds it the way the IDE does."""
        self.generator_env = {
            "ATARI_GCC_HOME": os.environ.get("ATARI_GCC_HOME", r"G:\EMULATOR\atari-st\toolchain\mingw64"),
            "RISCOS_GCC": os.environ.get("RISCOS_GCC", "/mnt/g/EMULATOR/archimedes/toolchain/apcs26")}
        template = "cpp-" + self.template(name)

        def make(platform, profile):
            out = self.work / name / ("ide-" + platform + "-" + profile)
            self.generate("project", platform, profile, template, "OUT", out=out)
            return out

        skip = PROGRAMS[name].get("skip", [])
        for platform, profile in self.IDE_TARGETS:
            if {"archimedes": "arch", "riscpc": "riscpc"}.get(platform) in skip:
                continue
            if platform == "atari-st":
                profile = PROGRAMS[name].get("st", profile)
            prj = make(platform, profile)
            plan = json.loads((prj / "plan.json").read_text())
            if plan["Missing"]:
                raise RuntimeError(f"ide {platform}: missing {plan['Missing']}")
            for step in plan["Steps"]:
                run([step["FileName"], *step["Arguments"]], cwd=step["WorkingDirectory"], env=step["Environment"],
                    quiet=True)
            program = Path(plan["ProgramPath"])
            if platform in ("archimedes", "riscpc"):  # the IDE wraps the image after the build
                program = prj / "build" / "RunImage"
            print(f"  ide {platform}: {program.name} {program.stat().st_size} bytes")

        for display, profile in [("hercules", "dos-8088-hercules"), ("vga", "dos-80386-vga")]:
            if self.text and display == "vga":
                continue
            prj = make("dos-x86", profile)
            run(["cmd.exe", "/d", "/c", REPO / "platforms/dos/runtime/build.bat", prj], quiet=True,
                env={"WATCOM": WATCOM, "FREERTOSX86_DISPLAY": display})
            print(f"  ide dos {display}: FRTOSGUI.EXE {(prj / 'build/FRTOSGUI.EXE').stat().st_size} bytes")

        prj = make("mac", "mac-plus-68k")
        build = self.work / name / "ide-mac-build"
        if build.exists():
            shutil.rmtree(build)
        run(["wsl.exe", "-e", "bash", self.wsl_path(REPO / "scripts/wsl/build-hello-mac.sh"),
             self.wsl_path(prj / "src"), self.wsl_path(build), "DesignerForm"], quiet=True)
        print(f"  ide mac: DesignerForm.dsk {(build / 'DesignerForm.dsk').stat().st_size} bytes")


STEPS = ["test", "golden", "dos", "dosrun", "amiga", "atarist", "arch", "riscpc", "mac", "ide", "editions"]


def sheet_golden(work):
    """The C and the C++ text spreadsheet on a screen in memory: random keys, every screen compared."""
    source = REPO / "src/ClassicMacIde.Core/Platforms/Source/Apps"
    out = work / "apps" / "sheet-golden"
    out.mkdir(parents=True, exist_ok=True)
    (out / "ss_config.h").write_text("#ifndef SS_CONFIG_H\n#define SS_CONFIG_H\n#endif\n")
    term = CPP / "tests" / "sheet_golden_term.c"
    for numbers in [[], ["-DSS_FIXED"]]:
        flags = ["-O1", *numbers, "-I", out, "-I", source]
        for c_file, obj in [(source / "sheet.c", "sheet.o"), (term, "term.o"), (source / "ss_text.c", "ss_text.o"),
                            (source / "ss_main_text.c", "main.o")]:
            run(["gcc", "-std=gnu99", *flags, "-c", c_file, "-o", out / obj], quiet=True)
        run(["gcc", out / "main.o", out / "ss_text.o", out / "sheet.o", out / "term.o", "-o", out / "c.exe"], quiet=True)
        run(["g++", "-std=c++98", "-Wall", "-Wextra", "-Werror", "-pedantic", *flags,
             *sorted((CPP / "apps" / "spreadsheet").glob("*.cpp")), out / "sheet.o", out / "term.o",
             "-o", out / "cpp.exe"], quiet=True)
        for seed in range(1, 13):
            results = []
            for program in ["c", "cpp"]:
                folder = Path(tempfile.mkdtemp(prefix=program + "-", dir=out))
                results.append(run([out / (program + ".exe")], cwd=folder, env={"CMS_SEED": str(seed)}, quiet=True))
            if results[0] != results[1] or "done" not in results[0]:
                raise RuntimeError(f"sheet golden: seed {seed} {numbers} differs")
    print("  golden: spreadsheet, 24 runs of 20000 keys, the same screens")


SAMPLES = {"notepad": "NotepadCpp", "text-adventure": "TextAdventureCpp", "serial-terminal": "SerialTerminalCpp",
           "hello-mac": "HelloMacCpp"}


def samples(work):
    """The C++ copies of the Macintosh tutorial samples: their classes on the PC, then Retro68 builds."""
    out = work / "apps" / "samples"
    out.mkdir(parents=True, exist_ok=True)
    run(["g++", "-std=c++98", "-Wall", "-Wextra", "-Werror", "-pedantic", "-I", CPP / "samples" / "text-adventure",
         "-I", CPP / "samples" / "serial-terminal", CPP / "tests" / "test_samples.cpp", "-o", out / "test.exe"],
        quiet=True)
    print("  " + run([out / "test.exe"]).strip())
    builder = Builder(work)
    for folder, name in SAMPLES.items():
        build = out / folder
        shutil.rmtree(build, ignore_errors=True)
        run(["wsl.exe", "-e", "bash", builder.wsl_path(REPO / "scripts/wsl/build-hello-mac.sh"),
             builder.wsl_path(CPP / "samples" / folder), builder.wsl_path(build), name], quiet=True)
        print(f"  mac: {name}.dsk {(build / (name + '.dsk')).stat().st_size} bytes")


def word_golden(work):
    """The C and the C++ word processor on stdin and stdout (WP_HOST): random keys, the same output."""
    source = REPO / "src/ClassicMacIde.Core/Platforms/Source/Apps"
    out = work / "apps" / "word-golden"
    out.mkdir(parents=True, exist_ok=True)
    (out / "wp_config.h").write_text("#define WP_CAPACITY 2000\n")
    flags = ["-O1", "-DWP_HOST", "-I", out, "-I", source]
    run(["gcc", "-std=gnu99", *flags, "-c", source / "wp_core.c", "-o", out / "core.o"], quiet=True)
    run(["gcc", "-std=gnu99", *flags, source / "wp_cpm_main.c", out / "core.o", "-o", out / "c.exe"], quiet=True)
    run(["g++", "-std=c++98", "-Wall", "-Wextra", "-Werror", "-pedantic", *flags,
         *sorted((CPP / "apps" / "wordprocessor").glob("*.cpp")), out / "core.o", "-o", out / "cpp.exe"], quiet=True)
    # Control keys of the commands, second letters, Enter, Esc, Backspace, text.
    keys = [1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 24, 25, 27, 127]
    letters = "abcdefg hijk lmnop qrstuvy BSDKRCFAVL.,"
    total = 0
    for seed in range(1, 41):
        generator = random.Random(seed)
        script = bytearray()
        for _ in range(1500):
            key = generator.choice(keys) if generator.random() < 0.35 else ord(generator.choice(letters))
            script.append(key)
            if key == 11 and generator.random() < 0.9:  # mostly not the commands that leave
                script.append(ord(generator.choice("SRBKCYV")))
        results = []
        for program in ["c", "cpp"]:
            folder = Path(tempfile.mkdtemp(prefix=program + "-", dir=out))
            done = subprocess.run([str(out / (program + ".exe"))], cwd=folder, input=bytes(script),
                                  capture_output=True, timeout=60)
            results.append((done.returncode, done.stdout))
        if results[0] != results[1] or results[0][0] != 0:
            raise RuntimeError(f"word golden: seed {seed} differs")
        total += len(results[0][1])
    print(f"  golden: word processor, 40 key scripts, the same {total} bytes of terminal output")


def apps(work):
    """The C++ applications template of MS-DOS Panels, made and built as the IDE does, in real and protected mode."""
    builder = Builder(work)
    for profile in ["dos-desktop-8088-hercules", "dos-desktop-386-vga"]:
        out = work / "apps" / profile
        builder.generate("project", "dos-desktop", profile, "desktop-cpp", "OUT", out=out)
        plan = json.loads((out / "plan.json").read_text())
        if plan["Missing"]:
            raise RuntimeError(f"apps: missing {plan['Missing']}")
        for step in plan["Steps"]:
            run([step["FileName"], *step["Arguments"]], cwd=step["WorkingDirectory"], env=step["Environment"],
                quiet=True)
        print(f"  ide {profile}: DWM.EXE {Path(plan['ProgramPath']).stat().st_size} bytes")
    builder.generator_env = {
        "ATARI_GCC_HOME": os.environ.get("ATARI_GCC_HOME", r"G:\EMULATOR\atari-st\toolchain\mingw64"),
        "RISCOS_GCC": os.environ.get("RISCOS_GCC", "/mnt/g/EMULATOR/archimedes/toolchain/apcs26")}
    for template, platform, profile in [("cpp-spreadsheet", "atari-st", "atari-st-color"),
                                        ("cpp-spreadsheet", "archimedes", "arc-a3000"),
                                        ("cpp-word-processor", "atari-st", "atari-st-color")]:
        out = work / "apps" / (template + "-" + platform)
        builder.generate("project", platform, profile, template, "OUT", out=out)
        plan = json.loads((out / "plan.json").read_text())
        if plan["Missing"]:
            raise RuntimeError(f"apps: missing {plan['Missing']}")
        if not (out / "src" / "main.cpp").exists():
            raise RuntimeError(f"apps: {platform} has no main.cpp")
        for step in plan["Steps"]:
            run([step["FileName"], *step["Arguments"]], cwd=step["WorkingDirectory"], env=step["Environment"],
                quiet=True)
        program = out / "build" / "RunImage" if platform == "archimedes" else Path(plan["ProgramPath"])
        print(f"  ide {platform}: {template} {program.stat().st_size} bytes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", choices=["all", "apps", *PROGRAMS])
    parser.add_argument("steps", nargs="+", choices=["all", *STEPS])
    parser.add_argument("--work", required=True, type=Path)
    args = parser.parse_args()
    work = args.work.resolve()
    if REPO in work.parents or work == REPO:
        parser.error("--work must be outside the repository")
    work.mkdir(parents=True, exist_ok=True)
    failures = []
    if args.program == "apps" or args.program == "all" and ("ide" in args.steps or "all" in args.steps):
        print("applications")
        try:
            sheet_golden(work)
            word_golden(work)
            samples(work)
            apps(work)
        except (RuntimeError, subprocess.TimeoutExpired, StopIteration, OSError) as error:
            print(f"  ide FAILED: {error}")
            failures.append("apps ide")
    for name in PROGRAMS if args.program == "all" else [] if args.program == "apps" else [args.program]:
        editions = [False] if "template" in PROGRAMS[name] else []
        editions += [True] if "text" in PROGRAMS[name] else []
        for text in editions:
            edition = name + (" (text)" if text else "")
            builder = Builder(work / "text" if text else work, text)
            print(edition)
            steps = STEPS if "all" in args.steps else list(args.steps)
            # The template's other editions are part of checking what the IDE offers.
            if "ide" in steps and "editions" not in steps:
                steps = steps + ["editions"]
            for step in steps:
                if text and step == "test" and False in editions:
                    continue
                if step in PROGRAMS[name].get("skip", []):
                    continue
                try:
                    prefix = "ridge_" if PROGRAMS[name].get("ridge") else ""
                    getattr(builder, prefix + step)(name)
                except (RuntimeError, subprocess.TimeoutExpired, StopIteration, OSError) as error:
                    print(f"  {step} FAILED: {error}")
                    failures.append(f"{edition} {step}")
    print("failed: " + ", ".join(failures) if failures else "all passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
