using System.Globalization;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal sealed record AcornLvglInputs(IReadOnlyList<string> Sources, IReadOnlyList<string> Drivers);

internal sealed record AcornPackageInputs(string ProgramName, string LinkOutputPath, bool Desktop, int SlotKb);

internal static class AcornBuildAdapter
{
    /// <summary>A null configured compiler prefix represents an unavailable WSL toolchain.</summary>
    public static (GccBuildCommands Commands, string RunPath, AcornPackageInputs? Package) Plan(
        string? prefix, string platformId, string profileId, string projectName, string projectDirectory, string repositoryRoot,
        IReadOnlyList<string> sources, bool graphics, bool hasCppEntryHeader, bool usesLvgl, AcornLvglInputs? lvgl)
    {
        var name = SourceBuildPlan.ProgramNameFor(projectName);
        var buildDirectory = Path.Combine(projectDirectory, "build");
        var program = Path.Combine(buildDirectory, AcornPackage.ApplicationName(name), "!RunImage,ff8");
        var disc = AcornMediaAdapter.DiscPath(buildDirectory, name);
        if (prefix is null)
        {
            return (new(program, [], [], ["WSL with the GCCSDK APCS-26 compiler (set RISCOS_GCC to its prefix)"]), disc, null);
        }

        var startup = Path.Combine(buildDirectory, "crt0.s");
        var linkOutput = Path.Combine(buildDirectory, "RunImage");
        var objects = Path.Combine(buildDirectory, "obj");
        var files = new List<BuildFile> { new(startup, AcornComputers.StartupAssembler(platformId).ReplaceLineEndings("\n")) };
        var desktop = sources.Any(path => Path.GetFileName(path).Equals("riscos_wimp.c", StringComparison.OrdinalIgnoreCase));
        var slot = usesLvgl || HiResEditions.IsHiResRiscOs(profileId) ? AcornPackage.LvglSlotKb : AcornPackage.DefaultSlotKb;
        var package = new AcornPackageInputs(name, linkOutput, desktop, slot);

        if (usesLvgl)
        {
            if (lvgl is null)
            {
                return (new(program, [], files, [GccBuildCommands.MissingLvglSources]), disc, package);
            }

            var (width, height) = LvglForms.WindowSize(platformId, profileId);
            var command = CreateLvglBuild(prefix, platformId, profileId,
                LvglForms.LvglDirectory(repositoryRoot), LvglForms.RuntimeDirectory(repositoryRoot),
                lvgl.Sources, [.. sources, .. lvgl.Drivers], startup, objects, linkOutput, projectDirectory,
                ["-DCS_GUI_WIDTH=" + width.ToString(CultureInfo.InvariantCulture), "-DCS_GUI_HEIGHT=" + height.ToString(CultureInfo.InvariantCulture)],
                files);
            return (new(program, [command], files, []), disc, package);
        }

        var step = CreateBuild(prefix, platformId, profileId, sources, startup, objects, linkOutput, projectDirectory, graphics, hasCppEntryHeader);
        return (new(program, [step], files, []), disc, package);
    }

    private static string ProcessorFlags(string platformId, string profileId) => platformId == AcornComputers.ArchimedesId
        ? (profileId is AcornComputers.A440 or AcornComputers.A440Vga ? "-mcpu=arm3 -mapcs-26" : "-mcpu=arm2 -mapcs-26")
        : "-mcpu=arm610 -mapcs-32";

    private static ToolCommand CreateBuild(
        string prefix, string platformId, string profileId, IReadOnlyList<string> sources, string startup, string objectDirectory,
        string output, string projectDirectory, bool graphics, bool hasCppEntryHeader)
    {
        var processor = ProcessorFlags(platformId, profileId);
        var flags = processor + " -O2 -mno-apcs-stack-check -msoft-float -ffreestanding -fomit-frame-pointer -nostdinc " +
                    "-D__riscos__ -DRETRO_GFX_VOICES=2 -Dmain=cms_main" + (graphics ? " -DRETRO_GRAPHICS=1" : "");
        var source = Path.Combine(projectDirectory, "src");
        var script = new System.Text.StringBuilder()
            .Append("set -e; P=").Append(PrefixExpression(prefix)).Append("; ")
            .Append("[ -x \"$P/bin/gcc\" ] || { echo \"RISC OS compiler not found at $P (set RISCOS_GCC)\"; exit 2; }; ")
            .Append("I=\"$(ls -d \"$P\"/lib/gcc-lib/arm-riscos-aof/*/include | head -n 1)\"; ")
            .Append("rm -rf ").Append(Wsl(objectDirectory)).Append("; mkdir -p ").Append(Wsl(objectDirectory)).Append("; ")
            .Append("cd ").Append(Wsl(objectDirectory)).Append("; ")
            .Append("\"$P/bin/gcc\" -c ").Append(flags).Append(' ').Append(Wsl(startup)).Append(" -o crt0.o; ");
        var objects = new List<string> { "crt0.o" };
        foreach (var file in sources)
        {
            var name = Path.GetFileNameWithoutExtension(file) + ".o";
            objects.Add(name);
            if (CppSource.Is(file))
            {
                // cms_main.h gives the renamed main() C linkage, so the start-up code finds it.
                var entry = Path.Combine(source, "cms_main.h");
                script.Append("\"$P/bin/g++\" -c ").Append(flags.Replace(" -ffreestanding", "", StringComparison.Ordinal))
                    .Append(" -fno-exceptions -fno-rtti -fcheck-new ")
                    .Append(Path.GetFileName(file).Equals("main.cpp", StringComparison.OrdinalIgnoreCase) && hasCppEntryHeader
                        ? "-include " + Wsl(entry) + " " : "")
                    .Append("-I ").Append(Wsl(source)).Append(" -isystem \"$I\" ")
                    .Append(Wsl(file)).Append(" -o ").Append(Quote(name)).Append("; ");
                continue;
            }

            script.Append("\"$P/bin/gcc\" -c ").Append(flags).Append(" -I ").Append(Wsl(source)).Append(" -isystem \"$I\" ")
                .Append(Wsl(file)).Append(" -o ").Append(Quote(name)).Append("; ");
        }

        script.Append("\"$P/bin/drlink\" -bin -base 0x8000 -o ").Append(Wsl(output)).Append(' ')
            .Append(string.Join(' ', objects.Select(Quote)));
        return new ToolCommand("wsl.exe", ["-e", "bash", "-lc", script.ToString()], projectDirectory);
    }

    /// <summary>
    /// The build of an LVGL program: LVGL is compiled once into <paramref name="objectDirectory"/>-lvgl (kept), then the
    /// drivers, the project and the start-up code, and everything is linked. There is no dead-code removal (drlink), so
    /// the whole library is in the program.
    /// </summary>
    private static ToolCommand CreateLvglBuild(
        string prefix, string platformId, string profileId, string lvglDirectory, string driverDirectory, IReadOnlyList<string> lvglSources,
        IReadOnlyList<string> sources, string startup, string objectDirectory, string output, string projectDirectory,
        IReadOnlyList<string> defines, List<BuildFile> files)
    {
        var processor = ProcessorFlags(platformId, profileId);
        var flags = processor + " -O2 -std=gnu99 -mno-apcs-stack-check -msoft-float -ffreestanding -fomit-frame-pointer -nostdinc " +
                    "-D__riscos__ -Dmain=cms_main " +
                    // the old ARM ABI rounds structures and unions up to four bytes; LVGL needs a one-byte lv_color_t
                    "-mstructure-size-boundary=8 -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -DLV_COLOR_DEPTH=8" +
                    string.Concat(defines.Select(define => " " + define));   // plain -DNAME=VALUE words, expanded from a shell variable
        var source = Path.Combine(projectDirectory, "src");
        var cache = objectDirectory + "-lvgl-" + (platformId == AcornComputers.ArchimedesId ? profileId : "arm32");
        var script = new System.Text.StringBuilder()
            .Append("set -e; P=").Append(PrefixExpression(prefix)).Append("; ")
            .Append("[ -x \"$P/bin/gcc\" ] || { echo \"RISC OS compiler not found at $P (set RISCOS_GCC)\"; exit 2; }; ")
            .Append("I=\"$(ls -d \"$P\"/lib/gcc-lib/arm-riscos-aof/*/include | head -n 1)\"; ")
            .Append("LVGL=").Append(Wsl(lvglDirectory)).Append("; RT=").Append(Wsl(driverDirectory)).Append("; SRC=").Append(Wsl(source)).Append("; ")
            .Append("F=\"").Append(flags.Replace("\"", "\\\"")).Append(" -I$RT -I$LVGL -I$LVGL/src -I$SRC\"; ")
            .Append("mkdir -p ").Append(Wsl(cache)).Append("; C=").Append(Wsl(cache)).Append("; ")
            // Objects built with other switches must not be reused.
            .Append("[ \"$(cat \"$C/flags\" 2>/dev/null)\" = \"$F\" ] || { rm -f \"$C\"/*.o; printf '%s\\n' \"$F\" > \"$C/flags\"; }; ")
            // LVGL: compiled once, eight files at a time, into objects named after their sources.
            .Append("for f in ");
        foreach (var file in lvglSources)
        {
            script.Append("\"$LVGL/").Append(Path.GetRelativePath(lvglDirectory, file).Replace('\\', '/')).Append("\" ");
        }

        script.Append("; do o=\"$C/$(basename \"${f%.c}\").o\"; if [ ! -f \"$o\" ] || [ \"$f\" -nt \"$o\" ] || [ \"$RT/lv_conf.h\" -nt \"$o\" ]; then ")
            .Append("(\"$P/bin/gcc\" -c $F -w -isystem \"$I\" \"$f\" -o \"$o.part\" 2>\"$o.log\" && mv \"$o.part\" \"$o\") & fi; ")
            .Append("while [ \"$(jobs -r | wc -l)\" -ge 8 ]; do sleep 0.1; done; done; wait; ")
            // A file that did not compile has no object: show its messages and stop.
            .Append("for f in \"$C\"/*.log; do [ -e \"${f%.log}\" ] || { grep -v 'note: future' \"$f\"; exit 1; }; done; ")
            .Append("rm -rf ").Append(Wsl(objectDirectory)).Append("; mkdir -p ").Append(Wsl(objectDirectory)).Append("; ")
            .Append("cd ").Append(Wsl(objectDirectory)).Append("; ")
            .Append("\"$P/bin/gcc\" -c $F ").Append(Wsl(startup)).Append(" -o crt0.o; ");
        var objects = new List<string> { "crt0.o" };
        foreach (var file in sources)
        {
            var name = Path.GetFileNameWithoutExtension(file) + ".o";
            objects.Add(name);
            script.Append("\"$P/bin/gcc\" -c $F -isystem \"$I\" ").Append(Wsl(file)).Append(" -o ").Append(Quote(name)).Append("; ");
        }

        // drlink takes the objects from a "via" file: hundreds of names do not fit on every command line.
        script.Append("\"$P/bin/drlink\" -bin -base 0x8000 -o ").Append(Wsl(output)).Append(' ')
            .Append(string.Join(' ', objects.Select(Quote))).Append(" \"$C\"/*.o");
        var scriptPath = objectDirectory + "-build.sh";
        files.Add(new BuildFile(scriptPath, script.Append('\n').ToString()));
        return new ToolCommand("wsl.exe", ["-e", "bash", "-lc", "bash " + Wsl(scriptPath)], projectDirectory);
    }

    private static string PrefixExpression(string prefix) =>
        prefix.Length > 2 && prefix[1] == ':' ? Wsl(prefix)
        : prefix.StartsWith("~/", StringComparison.Ordinal) ? "\"$HOME\"/" + Quote(prefix[2..])
        : Quote(prefix);

    private static string Wsl(string windowsPath) => "\"$(wslpath -a " + Quote(windowsPath.Replace('\\', '/')) + ")\"";

    private static string Quote(string text) => WslShell.Quote(text);
}
