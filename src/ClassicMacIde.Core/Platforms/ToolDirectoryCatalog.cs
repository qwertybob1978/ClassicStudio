namespace ClassicMacIde.Core.Platforms;

/// <summary>The catalogue of tool directories shown in Tools &gt; Options.</summary>
public static class ToolDirectoryCatalog
{
    public static IReadOnlyList<ToolDirectoryDefinition> All { get; } = Build();

    public static ToolDirectoryDefinition? Find(string id) =>
        All.FirstOrDefault(d => string.Equals(d.Id, id, StringComparison.OrdinalIgnoreCase));

    public static ToolDirectoryDefinition? FindByVariable(string variable) =>
        All.FirstOrDefault(d => string.Equals(d.EnvironmentVariable, variable, StringComparison.Ordinal));

    private static string Local(string? root, params string[] parts) =>
        string.IsNullOrEmpty(root) ? string.Empty : System.IO.Path.Combine([root, ".local-tools", .. parts]);

    private static IEnumerable<string> NonEmpty(params string[] values) => values.Where(v => v.Length > 0);

    private static bool HasFile(string dir, params string[] names) =>
        Directory.Exists(dir) && names.Any(name => File.Exists(System.IO.Path.Combine(dir, name)));

    /// <summary>A tool whose environment variable names its executable.</summary>
    private static ToolDirectoryDefinition Exe(
        string id, string label, string group, string hint, string variable, string[] exeNames,
        Func<string?, IEnumerable<string>> defaults) =>
        new(id, label, group, hint, variable, ToolDirectoryKind.Folder,
            dir => HasFile(dir, exeNames),
            dir => exeNames.Select(name => System.IO.Path.Combine(dir, name)).FirstOrDefault(File.Exists)
                   ?? System.IO.Path.Combine(dir, exeNames[0]),
            value => File.Exists(value) ? System.IO.Path.GetDirectoryName(value) ?? value : value,
            defaults);

    /// <summary>A tool whose environment variable names its folder.</summary>
    private static ToolDirectoryDefinition Dir(
        string id, string label, string group, string hint, string? variable, Func<string, bool> valid,
        Func<string?, IEnumerable<string>> defaults) =>
        new(id, label, group, hint, variable, ToolDirectoryKind.Folder, valid, dir => dir, value => value, defaults);

    private static ToolDirectoryDefinition Wsl(string id, string label, string hint, string variable, string fallback) =>
        new(id, label, "Compilers inside WSL", hint, variable, ToolDirectoryKind.WslText,
            value => !string.IsNullOrWhiteSpace(value), value => value, value => value, _ => [fallback]);

    private static ToolDirectoryDefinition Name(string id, string label, string group, string hint, string variable) =>
        new(id, label, group, hint, variable, ToolDirectoryKind.Text,
            value => !string.IsNullOrWhiteSpace(value), value => value, value => value, _ => []);

    private static IReadOnlyList<ToolDirectoryDefinition> Build() =>
    [
        Wsl("retro68", "Retro68 toolchain (inside WSL)", "Linux path of the Retro68 toolchain, for example $HOME/retro68-build/toolchain.", "RETRO68_TOOLCHAIN", "$HOME/retro68-build/toolchain"),
        Wsl("wsl-distro", "WSL distribution", "Name of the WSL distribution that holds Retro68 (default Ubuntu).", "WSL_DISTRO", "Ubuntu"),
        Dir("minivmac", "Mini vMac", "Macintosh", "Folder with Mini vMac.exe (or the MiniVmac-SE / MiniVmac-Plus folders).", "MINIVMAC_DIR",
            dir => HasFile(dir, "Mini vMac.exe") || HasFile(System.IO.Path.Combine(dir, "MiniVmac-SE"), "Mini vMac.exe"),
            root => NonEmpty(Local(root, "emulators"))),
        Dir("basilisk", "Basilisk II", "Macintosh", "Folder with BasiliskII.exe.", "BASILISK_DIR",
            dir => HasFile(dir, "BasiliskII.exe"),
            root => NonEmpty(Local(root, "emulators", "BasiliskII"))),
        Dir("mac-roms", "Mac ROMs and disk images", "Macintosh", "Folder with your Macintosh ROM and System disk images (never copied into projects).", "MAC_IMAGES_DIR",
            dir => Directory.Exists(dir),
            root => root is null ? [] : NonEmpty(System.IO.Path.Combine(root, "images"))),
        Dir("watcom", "Open Watcom", "DOS", "Folder with owsetenv.bat (the Open Watcom 2 install).", "WATCOM",
            dir => HasFile(dir, "owsetenv.bat"),
            _ => [@"C:\WATCOM"]),
        Dir("freertos", "FreeRTOS kernel", "DOS", "Folder with the FreeRTOS kernel sources (tasks.c).", "FREERTOS_KERNEL",
            dir => HasFile(dir, "tasks.c"),
            root => NonEmpty(Local(root, "FreeRTOS-LTS", "FreeRTOS", "FreeRTOS-Kernel"))),
        Exe("mingw", "MinGW / GCC (native preview)", "DOS", "Folder with gcc.exe, or the MinGW root that has bin\\gcc.exe.", "CMS_GCC", ["gcc.exe", @"bin\gcc.exe"],
            root => NonEmpty(Local(root, "mingw64", "bin"), Local(root, "msys64", "mingw64", "bin"), @"C:\msys64\mingw64\bin", @"C:\mingw64\bin")),
        Exe("dosbox", "DOSBox", "Video recording", "Folder with DOSBox.exe (0.74-3), which records DOS programs for Record Video.", "DOSBOX", ["DOSBox.exe"],
            root => NonEmpty(Local(root, "dosbox"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "DOSBox-0.74-3"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "DOSBox-0.74-3"))),
        Exe("puae", "PUAE libretro core", "Video recording", "Folder with puae_libretro.dll, which records Amiga programs for Record Video (it uses your own Kickstart ROMs).", "PUAE", ["puae_libretro.dll"],
            root => NonEmpty(Local(root, "puae"), Local(root, "retroarch", "cores"))),
        Exe("ffmpeg", "FFmpeg", "Video recording", "Folder with ffmpeg.exe, or the FFmpeg folder that has bin\\ffmpeg.exe; turns recordings into MP4.", "FFMPEG", ["ffmpeg.exe", @"bin\ffmpeg.exe"],
            root => NonEmpty(Local(root, "ffmpeg"), Local(root, "ffmpeg", "bin"), FindOnPath("ffmpeg.exe") ?? "")),
        Exe("doxygen", "Doxygen", "Documentation", "Folder with doxygen.exe, which makes reference pages from the comments in your sources.", "DOXYGEN_PATH", ["doxygen.exe"],
            root => NonEmpty(Local(root, "doxygen"), @"C:\Program Files\doxygen\bin")),
        Exe("cppcheck", "Cppcheck", "Code analysis", "Folder with cppcheck.exe, for Run > Analyze Code.", "CPPCHECK", ["cppcheck.exe"],
            root => NonEmpty(Local(root, "cppcheck"), @"C:\Program Files\Cppcheck", @"C:\msys64\mingw64\bin")),
        Exe("clang-tidy", "clang-tidy (lint)", "Code analysis", "Folder with clang-tidy.exe, for Run > Lint Code.", "CLANG_TIDY", ["clang-tidy.exe"],
            root => NonEmpty(Local(root, "clang-tidy"), @"C:\msys64\mingw64\bin", @"C:\Program Files\LLVM\bin")),
        Exe("dosbox-x", "DOSBox-X", "DOS","Folder with dosbox-x.exe.", "DOSBOX_X", ["dosbox-x.exe"],
            root => NonEmpty(Local(root, "dosbox-x"), @"C:\Program Files\DOSBox-X")),
        Exe("pcem", "PCem", "DOS", "Folder with PCem.exe.", "PCEM", ["PCem.exe"],
            PcemDefaultFolders),
        Exe("86box", "86Box", "DOS", "Folder with 86Box.exe, used for the Compaq Portable III / 386; its roms folder holds the machine's ROMs (not included).", "BOX86", ["86Box.exe"],
            root => NonEmpty(Local(root, "86box"))),
        Dir(Dos.DosBootDisk.ToolId, "DOS boot disk (PCem)", "DOS", "Folder with a bootable DOS floppy image you own (BOOT.IMG, or any .img), used to start programs in PCem. Only read; never shipped.", Dos.DosBootDisk.EnvironmentVariable,
            dir => Dos.DosBootDisk.FindIn(dir) is not null,
            root => NonEmpty(Local(root, "dos-boot")).Concat(PcemDefaultFolders(root).Select(folder => System.IO.Path.Combine(folder, "images")))),
        Dir("dos-mouse", "DOS mouse driver", "DOS", "Folder with a mouse driver you supply: MOUSE.COM or MOUSE.EXE (Microsoft Mouse, CuteMouse/CTMouse). Optional; it is only mounted or copied into build folders, never shipped.", "CLASSICSTUDIO_DOS_MOUSE",
            dir => HasFile(dir, "MOUSE.COM", "MOUSE.EXE", "CTMOUSE.EXE", "MOUSE.SYS"),
            root => NonEmpty(Local(root, "dos-mouse", "driver"), Local(root, "dos-mouse"))),
        Dir("pcem-roms", "PCem ROMs", "DOS", "Folder with PCem's roms (it reads the roms folder beside PCem.exe).", "PCEM_ROMS",
            dir => Directory.Exists(dir),
            root => NonEmpty(Local(root, "pcem", "roms"))),
        Dir("cc65", "cc65", "Commodore and Apple II", "Folder with bin\\cl65.exe.", "CC65_HOME",
            dir => HasFile(System.IO.Path.Combine(dir, "bin"), "cl65.exe", "cl65"),
            root => NonEmpty(Local(root, "cc65"))),
        Dir("vice", "VICE", "Commodore and Apple II", "Folder with x64sc.exe, x128.exe, xvic.exe, xpet.exe and xplus4.exe.", "VICE_HOME",
            dir => HasFile(dir, "x64sc.exe") || HasFile(System.IO.Path.Combine(dir, "bin"), "x64sc.exe"),
            root => NonEmpty(Local(root, "vice"))),
        Dir("z88dk", "Z88DK", "Commodore and Apple II", "Folder with bin\\zcc.exe and lib\\config.", "Z88DK_HOME",
            dir => Directory.Exists(System.IO.Path.Combine(dir, "lib", "config")) && Directory.Exists(System.IO.Path.Combine(dir, "bin")),
            root => NonEmpty(Local(root, "z88dk", "z88dk"))),
        Exe("applewin", "AppleWin", "Commodore and Apple II", "Folder with AppleWin.exe (and the ProDOS template image).", "APPLEWIN", ["AppleWin.exe"],
            root => NonEmpty(Local(root, "applewin"))),
        Exe("applecommander", "AppleCommander", "Commodore and Apple II", "Folder with ac.exe.", "APPLECOMMANDER", ["ac.exe"],
            root => NonEmpty(Local(root, "applecommander"))),
        new("cpm128", "CP/M 3 system disk folder", "Commodore and Apple II", "Folder with the CP/M 3 .d71 system disk you own.", "CPM128_SYSTEM_DISK",
            ToolDirectoryKind.Folder,
            dir => Directory.Exists(dir) && Directory.EnumerateFiles(dir, "*.d71").Any(),
            dir => Directory.Exists(dir)
                ? Directory.EnumerateFiles(dir, "*.d71").OrderBy(p => p, StringComparer.OrdinalIgnoreCase).FirstOrDefault() ?? dir
                : dir,
            value => File.Exists(value) ? System.IO.Path.GetDirectoryName(value) ?? value : value,
            root => NonEmpty(Local(root, "cpm128"))),
        Exe("altirra", "Altirra", "Atari and Spectrum", "Folder with Altirra64.exe or Altirra.exe.", "ALTIRRA", ["Altirra64.exe", "Altirra.exe"],
            root => NonEmpty(Local(root, "altirra"))),
        Exe("fuse", "Fuse", "Atari and Spectrum", "Folder with fuse.exe (the ZX Spectrum emulator).", "FUSE", ["fuse.exe"],
            root => NonEmpty(Local(root, "fuse"))),
        Dir("atari-gcc", "Atari ST GCC (MiNT)", "Atari and Spectrum", "Folder with bin\\m68k-atari-mintelf-gcc.exe (and m68k-atari-mintelf\\sys-root with MiNTLib and GEMlib).", "ATARI_GCC_HOME",
            dir => HasFile(System.IO.Path.Combine(dir, "bin"), "m68k-atari-mintelf-gcc.exe"),
            root => NonEmpty(Local(root, "atari-gcc"))),
        Exe("hatari", "Hatari", "Atari and Spectrum", "Folder with hatari.exe (it includes EmuTOS as tos.img).", "HATARI", ["hatari.exe"],
            root => NonEmpty(Local(root, "hatari"))),
        new("atari-tos", "Atari ST TOS image", "Atari and Spectrum", "Optional: an EmuTOS image or your own TOS ROM dump (never shipped). Empty uses the EmuTOS that comes with Hatari.", "ATARI_TOS",
            ToolDirectoryKind.Folder,
            dir => Directory.Exists(dir) && Directory.EnumerateFiles(dir, "*.img").Any(),
            dir => Directory.Exists(dir)
                ? Directory.EnumerateFiles(dir, "*.img").OrderBy(p => p, StringComparer.OrdinalIgnoreCase).FirstOrDefault() ?? dir
                : dir,
            value => File.Exists(value) ? System.IO.Path.GetDirectoryName(value) ?? value : value,
            root => NonEmpty(Local(root, "atari-tos"))),
        Exe("openmsx", "openMSX", "MSX", "Folder with openmsx.exe (the MSX emulator; its C-BIOS machines need no ROMs).", "OPENMSX", ["openmsx.exe"],
            root => NonEmpty(Local(root, "openmsx"))),
        Exe("mesen", "Mesen", "Nintendo NES, Sega", "Folder with Mesen.exe (the NES, Master System and Game Gear emulator; cartridges need no ROMs).", "MESEN", ["Mesen.exe"],
            root => NonEmpty(Local(root, "mesen"))),
        Exe("retroarch", "RetroArch with the Handy core", "Atari Lynx", "Folder with retroarch.exe and cores\\handy_libretro.dll (the Lynx emulator; no boot ROM needed).", "RETROARCH", ["retroarch.exe"],
            root => NonEmpty(Local(root, "retroarch"))),
        Dir("sgdk", "SGDK (m68k GCC)", "Sega Mega Drive", "Folder of SGDK, with bin\\gcc.exe and lib\\libgcc.a (the Mega Drive compiler).", "SGDK_HOME",
            dir => File.Exists(System.IO.Path.Combine(dir, "bin", "gcc.exe")),
            root => NonEmpty(Local(root, "sgdk"))),
        Dir("java", "Java runtime", "Sega Mega Drive", "Folder with bin\\java.exe (or with a JRE folder), for SGDK's resource compiler; empty uses JAVA_HOME or the PATH.", "JAVA_HOME",
            dir => File.Exists(System.IO.Path.Combine(dir, "bin", "java.exe")) ||
                Directory.Exists(dir) && Directory.EnumerateDirectories(dir).Any(sub => File.Exists(System.IO.Path.Combine(sub, "bin", "java.exe"))),
            root => NonEmpty(Local(root, "java"))),
        Exe("blastem", "BlastEm", "Sega Mega Drive", "Folder with blastem.exe (the Mega Drive emulator; cartridges need no ROMs).", "BLASTEM", ["blastem.exe"],
            root => NonEmpty(Local(root, "blastem"))),
        Dir("msxdos", "MSX-DOS system files", "MSX", "Optional folder with your own MSXDOS.SYS and COMMAND.COM, copied onto MSX disk images (never shipped).", "MSXDOS_FILES",
            dir => File.Exists(System.IO.Path.Combine(dir, "MSXDOS.SYS")),
            root => NonEmpty(Local(root, "msxdos"))),
        Name("openmsx-machine", "openMSX machine", "MSX", "Optional machine name, for example one with a disk drive whose firmware you own; needed to run MSX-DOS disk programs. Empty uses C-BIOS.", "OPENMSX_MACHINE"),
        Dir("gbdk", "GBDK-2020", "Game Boy", "Folder with bin\\lcc.exe (the Game Boy compiler, assembler and linker).", "GBDK_HOME",
            dir => File.Exists(System.IO.Path.Combine(dir, "bin", "lcc.exe")) || File.Exists(System.IO.Path.Combine(dir, "gbdk", "bin", "lcc.exe")),
            root => NonEmpty(Local(root, "gbdk"))),
        Exe("sameboy", "SameBoy", "Game Boy", "Folder with sameboy.exe (the Game Boy and Game Boy Color emulator; it brings its own boot ROMs).", "SAMEBOY", ["sameboy.exe"],
            root => NonEmpty(Local(root, "sameboy"))),
        Exe("b-em", "B-em", "Other 8-bit machines", "Folder with b-em.exe and its DLLs (the BBC Micro emulator).", "B_EM", ["b-em.exe"],
            root => NonEmpty(Local(root, "b-em"))),
        Exe("caprice32", "Caprice32", "Other 8-bit machines", "Folder with cap32.exe and its rom folder (the Amstrad CPC emulator).", "CAPRICE32", ["cap32.exe"],
            root => NonEmpty(Local(root, "caprice32"))),
        Exe("trs80gp", "trs80gp", "Other 8-bit machines", "Folder with trs80gp.exe (or its windows subfolder), the TRS-80 emulator.", "TRS80GP",
            ["trs80gp.exe", System.IO.Path.Combine("windows", "trs80gp.exe")],
            root => NonEmpty(Local(root, "trs80gp"))),
        Exe("mame", "MAME", "Other 8-bit machines", "Folder with mame.exe (the Exidy Sorcerer and Osborne 1 emulator).", "MAME", ["mame.exe"],
            root => NonEmpty(Local(root, "mame"))),
        Dir("mame-roms", "MAME ROMs", "Other 8-bit machines", "Folder with your own ROM sets for MAME (sorcerer.zip for the Exidy Sorcerer, osborne1.zip for the Osborne 1; never shipped). Empty uses MAME's own roms folder.", "MAME_ROMS",
            dir => Directory.Exists(dir),
            root => NonEmpty(Local(root, "mame-roms"))),
        Name("osborne-system-disk", "Osborne 1 system disk", "Other 8-bit machines", "Your own Osborne CP/M 2.2 disk image file (.imd or raw). Its system tracks make the built disks boot; never shipped.", "OSBORNE_SYSTEM_DISK"),
        Exe("oricutron", "Oricutron", "Other 8-bit machines", "Folder with oricutron.exe (the Oric emulator, installed by you).", "ORICUTRON", ["oricutron.exe"],
            root => NonEmpty(Local(root, "oricutron"))),
        Exe("winuae", "WinUAE", "Amiga", "Folder with WinUAE64.exe or WinUAE.exe.", "WINUAE", ["WinUAE64.exe", "WinUAE.exe"],
            _ => [@"C:\Program Files (x86)\Cloanto\Amiga Forever\WinUAE", @"C:\Program Files\WinUAE"]),
        Dir("amiga-files", "Amiga files (ROMs, Workbench)", "Amiga", "The Amiga Forever files folder that holds Shared\\rom and Shared\\adf (your licensed copy; never copied).", "AMIGA_FOREVER_FILES",
            dir => Directory.Exists(System.IO.Path.Combine(dir, "Shared")),
            _ => [@"C:\Users\Public\Documents\Amiga Files"]),
        Wsl("amiga-gcc", "amiga-gcc prefix (inside WSL)", "Linux install prefix of the Amiga cross compiler.", "AMIGA_GCC_PREFIX", "~/amiga/opt"),
        Wsl("riscos-gcc", "GCCSDK APCS-26 compiler (inside WSL)", "Install prefix of the Acorn cross compiler (the folder with bin/gcc and bin/drlink).", "RISCOS_GCC", "~/riscos-apcs26"),
        Exe("arcem", "ArcEm", "Acorn", "Folder with ArcEm.exe (and its extnrom folder).", "ARCEM", ["ArcEm.exe"],
            root => NonEmpty(Local(root, "arcem"))),
        Dir("arcem-rom", "Archimedes ROM image", "Acorn", "Folder with a RISC OS ROM image for the Archimedes: the free ArcLibre ROM or your own RISC OS 3 (never copied into projects).", "ARCHIMEDES_ROM",
            dir => Directory.Exists(dir) && Directory.EnumerateFiles(dir, "*.rom").Any(),
            root => NonEmpty(Local(root, "arclibre"))),
        Exe("rpcemu", "RPCEmu", "Acorn", "Folder with RPCEmu-Interpreter.exe, its roms folder holding a RISC OS 5 ROM and hostfs holding the RISC OS 5 disc.", "RPCEMU", ["RPCEmu-Interpreter.exe", "RPCEmu-Recompiler.exe"],
            root => NonEmpty(Local(root, "rpcemu"))),
        Exe("greaseweazle", "Greaseweazle tools", "Greaseweazle", "Folder containing gw.exe.", "CLASSICSTUDIO_GREASEWEAZLE", ["gw.exe"],
            root => NonEmpty(Local(root, "greaseweazle"), FindOnPath("gw.exe") ?? "")),
        Exe("opencbm", "OpenCBM tools", "XUM1541", "Folder with cbmctrl.exe, d64copy.exe or imgcopy.exe, and optional cbmformat.exe.", "CLASSICSTUDIO_OPENCBM", ["cbmctrl.exe"],
            root => NonEmpty(Local(root, "opencbm", "amd64"), Local(root, "opencbm"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "opencbm"), FindOnPath("cbmctrl.exe") ?? "")),
    ];

    /// <summary>Where PCem is looked for: <c>.local-tools</c>, Program Files, then a <c>PCem</c> folder in the root of a fixed drive.</summary>
    public static IEnumerable<string> PcemDefaultFolders(string? repositoryRoot)
    {
        foreach (var folder in NonEmpty(Local(repositoryRoot, "pcem"),
            Path.Combine(System.Environment.GetFolderPath(System.Environment.SpecialFolder.ProgramFiles), "PCem")))
        {
            yield return folder;
        }

        foreach (var drive in DriveInfo.GetDrives().Where(drive => drive.DriveType == DriveType.Fixed))
        {
            yield return Path.Combine(drive.Name, "PCem");
        }
    }

    private static string? FindOnPath(string executable) =>
        Environment.GetEnvironmentVariable("PATH")?.Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries)
            .Select(directory => directory.Trim('"')).FirstOrDefault(directory => HasFile(directory, executable));
}
