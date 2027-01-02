using System.Reflection;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

public sealed class GccBuildAdapterTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-gcc-adapter-");

    private string Root => _root.FullName;
    private string Sources => Path.Combine(Root, "src");
    private string Build => Path.Combine(Root, "build");

    public void Dispose() => _root.Delete(recursive: true);

    [Theory]
    [InlineData(AmigaWorkbench.A500, false, false, false, true)]
    [InlineData(AmigaWorkbench.A1200, true, false, false, false)]
    [InlineData(AmigaWorkbench.A500, false, true, true, true)]
    [InlineData(AmigaWorkbench.A1200, false, true, true, false)]
    [InlineData(AmigaWorkbench.A1200, false, true, false, false)]
    public void AmigaCommandsMatchTheExistingCompiler(string profile, bool cpp, bool usesLvgl, bool hasLvglScript, bool kickstart13)
    {
        const string name = "Game Demo";
        var compiler = new AmigaGccToolchain("~/amiga/opt");
        var sources = new[] { Path.Combine(Sources, "retro_gfx_amiga.c"), Path.Combine(Sources, cpp ? "main.cpp" : "sheet.c") };
        var program = Path.Combine(Build, "gamedemo");
        var actual = AmigaBuildAdapter.Plan(compiler, name, profile, Root, Root, sources, graphics: true, fps: true,
            blitterTiles: true, usesLvgl, hasLvglScript);
        var expected = usesLvgl && hasLvglScript
            ? compiler.CreateLvglBuild(AmigaGccToolchain.LvglRuntimeDirectory(Root), Root, program, kickstart13: kickstart13)
            : compiler.CreateBuild(sources, program, Root, graphics: true, kickstart13, fps: true, blitterTiles: true);

        Assert.Equal(program, actual.ProgramPath);
        Assert.Empty(actual.Missing);
        Assert.Empty(actual.Files);
        AssertCommand(expected, Assert.Single(actual.Steps));
        Assert.False(Directory.Exists(Build));
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void PanelsCommandsMatchTheExistingZeroSourceBuild(bool hasPlayersDirectory)
    {
        if (hasPlayersDirectory)
        {
            Directory.CreateDirectory(Path.Combine(Sources, DosPanelsMusic.SourceSubfolder));
        }

        var compiler = new AmigaGccToolchain("~/amiga/opt");
        var (commands, runner, compiledProgram) = AmigaBuildAdapter.PlanPanels(compiler, "Demo Panels", Root, Root, hasPlayersDirectory);
        var objects = Path.Combine(Build, "panels");

        Assert.Equal("amiga", runner);
        Assert.Equal(Path.Combine(Build, "demopanels.adf"), commands.ProgramPath);
        Assert.Equal(Path.Combine(objects, "Panels"), compiledProgram);
        Assert.Empty(commands.Files);
        Assert.Empty(commands.Missing);
        AssertCommand(AmigaPanelsBuild.CreateBuild(compiler, Root, objects, Root), Assert.Single(commands.Steps));
        Assert.False(Directory.Exists(Build));
    }

    [Theory]
    [InlineData(AtariSt.StColor, false, false, false)]
    [InlineData(AtariSt.SteMono, true, false, false)]
    [InlineData(AtariSt.SteMono, false, true, false)]
    [InlineData(AtariSt.StColor, false, true, true)]
    public void AtariCommandsMatchTheSharedPlanner(string profile, bool cpp, bool usesLvgl, bool allObjectsFresh)
    {
        const string name = "A Long Game Demo";
        Directory.CreateDirectory(Path.Combine(Sources, AtariStPanels.CompatFolder));
        var main = Path.Combine(Sources, cpp ? "main.cpp" : "main.c");
        var graphics = Path.Combine(Sources, "retro_gfx_st.c");
        File.WriteAllText(main, usesLvgl ? "#include <lvgl.h>\nint main(void) {}" : "#include <gem.h>");
        File.WriteAllText(graphics, "#include <gem.h>");
        string[] sources = cpp ? [graphics, main] : [main, graphics];

        var gccHome = Path.Combine(Root, "gcc");
        var compiler = new AtariStToolchain(gccHome);
        var bin = Path.GetDirectoryName(compiler.Compiler)!;
        Directory.CreateDirectory(bin);
        File.WriteAllBytes(compiler.Compiler, []);
        File.WriteAllBytes(Path.Combine(bin, "libgcc_s_seh-1.dll"), []);
        var sysroot = Path.Combine(gccHome, "m68k-atari-mintelf", "sys-root", "usr");
        Directory.CreateDirectory(sysroot);
        var inputs = new AtariStCompilerInputs(compiler.Compiler, sysroot, null, LacksRuntime: false);
        AtariStLvglInputs? lvgl = null;
        if (usesLvgl)
        {
            var library = Path.Combine(LvglForms.LvglDirectory(Root), "src");
            var runtime = LvglForms.RuntimeDirectory(Root);
            var objects = Path.Combine(Build, AtariSt.IsMono(profile) ? "lvgl-mono" : "lvgl-colour");
            Directory.CreateDirectory(library);
            Directory.CreateDirectory(runtime);
            Directory.CreateDirectory(objects);
            var header = Path.Combine(runtime, "lv_conf.h");
            File.WriteAllBytes(header, []);
            var old = new DateTime(2026, 1, 1, 0, 0, 0, DateTimeKind.Utc);
            File.SetLastWriteTimeUtc(header, old);
            File.WriteAllBytes(Path.Combine(library, "fresh.c"), []);
            File.WriteAllBytes(Path.Combine(library, "other.c"), []);
            var librarySources = LvglForms.LvglSources(Root);
            var stamps = new List<AtariStLvglSource>();
            foreach (var source in librarySources)
            {
                var obj = Path.Combine(objects, Path.GetFileNameWithoutExtension(source) + ".o");
                var built = allObjectsFresh || Path.GetFileName(source) == "fresh.c" ? old.AddDays(1) : old;
                File.WriteAllBytes(obj, []);
                File.SetLastWriteTimeUtc(source, old);
                File.SetLastWriteTimeUtc(obj, built);
                stamps.Add(new(source, File.GetLastWriteTimeUtc(source), File.GetLastWriteTimeUtc(obj)));
            }

            lvgl = new(stamps, LvglForms.DriverSources(AtariSt.Id, sources, Root), File.GetLastWriteTimeUtc(header));
        }

        var expected = SourceBuildPlan.Create(AtariSt.Id, profile, name, Root, Root,
            key => key == AtariStToolchain.EnvironmentVariable ? gccHome : key == "RETRO_FPS" ? "1" : null);
        var (actual, objectDirectory) = AtariStBuildAdapter.Plan(inputs, name, profile, Root, Root, sources,
            hasCpp: cpp, graphics: true, fps: true, hasCompatDirectory: true, gem: true, usesLvgl, lvgl);

        AssertPlan(expected, actual);
        Assert.Equal(usesLvgl ? Path.Combine(Build, AtariSt.IsMono(profile) ? "lvgl-mono" : "lvgl-colour")
            : cpp ? Path.Combine(Build, "obj") : null, objectDirectory);
    }

    [Fact]
    public void AtariMissingLvglSourcesMatchTheSharedPlanner()
    {
        Directory.CreateDirectory(Sources);
        var source = Path.Combine(Sources, "main.c");
        File.WriteAllText(source, "#include <lvgl.h>");
        var compiler = new AtariStToolchain(Path.Combine(Root, "gcc"));
        Directory.CreateDirectory(Path.GetDirectoryName(compiler.Compiler)!);
        File.WriteAllBytes(compiler.Compiler, []);
        var expected = SourceBuildPlan.Create(AtariSt.Id, AtariSt.StColor, "Game", Root, Root,
            key => key == AtariStToolchain.EnvironmentVariable ? compiler.Home : null);

        var (actual, directory) = AtariStBuildAdapter.Plan(new(compiler.Compiler, null, null, LacksRuntime: false),
            "Game", AtariSt.StColor, Root, Root, [source], hasCpp: false, graphics: false, fps: false,
            hasCompatDirectory: false, gem: false, usesLvgl: true, lvgl: null);

        AssertPlan(expected, actual);
        Assert.Null(directory);
        Assert.False(Directory.Exists(Build));
    }

    [Theory]
    [InlineData(AcornComputers.ArchimedesId, AcornComputers.A3000, false, false)]
    [InlineData(AcornComputers.ArchimedesId, AcornComputers.A440, false, true)]
    [InlineData(AcornComputers.ArchimedesId, AcornComputers.A440Vga, true, false)]
    [InlineData(AcornComputers.RiscPcId, AcornComputers.RiscPcHires, false, true)]
    [InlineData(AcornComputers.RiscPcId, AcornComputers.A7000, true, false)]
    public void AcornCommandsMatchGccSdkForBothCallingStandards(string platform, string profile, bool usesLvgl, bool cpp)
    {
        const string name = "A RISC Game";
        const string normalizedName = "ARISCGame";
        const string prefix = "~/riscos gcc";
        Directory.CreateDirectory(Sources);
        var main = Path.Combine(Sources, cpp ? "main.cpp" : "main.c");
        var wimp = Path.Combine(Sources, "riscos_wimp.c");
        File.WriteAllText(main, usesLvgl ? "#include <lvgl.h>\nint main(void) {}" : "int main(void) {}");
        File.WriteAllBytes(wimp, []);
        if (cpp)
        {
            File.WriteAllBytes(Path.Combine(Sources, "cms_main.h"), []);
        }

        string[] sources = cpp ? [wimp, main] : [main, wimp];
        var library = LvglForms.LvglDirectory(Root);
        var runtime = LvglForms.RuntimeDirectory(Root);
        var startup = Path.Combine(Build, "crt0.s");
        var linkOutput = Path.Combine(Build, "RunImage");
        var objects = Path.Combine(Build, "obj");
        var lvglFile = Path.Combine(library, "src", "lv_init.c");
        AcornLvglInputs? lvgl = null;
        if (usesLvgl)
        {
            Directory.CreateDirectory(Path.GetDirectoryName(lvglFile)!);
            File.WriteAllBytes(lvglFile, []);
            lvgl = new(LvglForms.LvglSources(Root), LvglForms.DriverSources(platform, sources, Root));
        }

        // Instantiate the existing renderer without its WSL availability check, so these command comparisons also run without WSL.
        var compiler = Assert.IsType<AcornToolchain>(Activator.CreateInstance(typeof(AcornToolchain),
            BindingFlags.Instance | BindingFlags.NonPublic, binder: null, args: [prefix], culture: null));
        var expectedFiles = new List<BuildFile> { new(startup, AcornComputers.StartupAssembler(platform).ReplaceLineEndings("\n")) };
        var expected = lvgl is null
            ? compiler.CreateBuild(platform, profile, sources, startup, objects, linkOutput, Root, graphics: true)
            : compiler.CreateLvglBuild(platform, profile, library, runtime, lvgl.Sources, [.. sources, .. lvgl.Drivers],
                startup, objects, linkOutput, Root, ["-DCS_GUI_WIDTH=320", "-DCS_GUI_HEIGHT=256"], expectedFiles);
        var (actual, runPath, package) = AcornBuildAdapter.Plan(prefix, platform, profile, name, Root, Root,
            sources, graphics: true, hasCppEntryHeader: cpp, usesLvgl, lvgl);

        Assert.Equal(Path.Combine(Build, "!ARISCGame", "!RunImage,ff8"), actual.ProgramPath);
        Assert.Equal(Path.Combine(Build, "ariscgame.adf"), runPath);
        Assert.Equal(new AcornPackageInputs(normalizedName, linkOutput, Desktop: true,
            usesLvgl || profile == AcornComputers.RiscPcHires ? AcornPackage.LvglSlotKb : AcornPackage.DefaultSlotKb), package);
        Assert.Equal(expectedFiles, actual.Files);
        Assert.Empty(actual.Missing);
        AssertCommand(expected, Assert.Single(actual.Steps));
        Assert.False(Directory.Exists(Build));
    }

    private static void AssertPlan(SourceBuildPlan expected, GccBuildCommands actual)
    {
        Assert.Equal(expected.ProgramPath, actual.ProgramPath);
        Assert.Equal(expected.Files, actual.Files);
        Assert.Equal(expected.Missing, actual.Missing);
        Assert.Equal(expected.Steps.Count, actual.Steps.Count);
        for (var index = 0; index < expected.Steps.Count; index++)
        {
            AssertCommand(expected.Steps[index], actual.Steps[index]);
        }
    }

    private static void AssertCommand(ToolCommand expected, ToolCommand actual)
    {
        Assert.Equal(expected.FileName, actual.FileName);
        Assert.Equal(expected.Arguments, actual.Arguments);
        Assert.Equal(expected.WorkingDirectory, actual.WorkingDirectory);
        Assert.Equal(expected.Environment, actual.Environment);
        Assert.Equal(expected.StdinFile, actual.StdinFile);
    }
}
