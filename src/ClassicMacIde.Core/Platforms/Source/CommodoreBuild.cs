using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The cc65 build of the Commodore 64, the Commodore 128 and the Commodore 64 Ultimate: a PRG file, with a cartridge
/// image for the programs that have one.
/// </summary>
internal static class CommodoreBuild
{
    internal static string Plan(SourceBuildPlan.BuildRequest request, SourceBuildPlan.BuildActions actions, bool ultimate)
    {
        var profileId = request.ProfileId;
        var name = request.Name;
        var projectDirectory = request.ProjectDirectory;
        var repositoryRoot = request.RepositoryRoot;
        var sourceDirectory = request.SourceDirectory;
        var buildDirectory = request.BuildDirectory;
        var sources = request.Sources;
        var graphics = request.Graphics;
        var fps = request.Fps;
        var environment = request.Environment;
        var settings = request.Settings;
        var files = actions.Files;
        var steps = actions.Steps;
        var missing = actions.Missing;
        var post = actions.Post;
        string program;
        string? runPath = null;
        string? cartridge = null;

        if (ultimate)
        {
            // Only the runtime modules the program includes are compiled and linked.
            sources = [.. UltimateRuntime.SelectSources(sources, File.ReadAllText)];
        }

        // A sound project links its assembler player; cl65 takes .s files next to the C sources.
        if (SidTrackerProject.IsSoundProject(sourceDirectory))
        {
            sources = [.. sources, Path.Combine(sourceDirectory, SidTrackerProject.PlayerFile)];
        }

        // A split screen program links the raster interrupt of the splitscreen library.
        if (File.Exists(Path.Combine(sourceDirectory, SplitScreenProject.InterruptFile)))
        {
            sources = [.. sources, Path.Combine(sourceDirectory, SplitScreenProject.InterruptFile)];
        }

        program = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".prg");
        // A c64gfx program keeps its screen and bitmap from $8C00 up: program and C stack stay below.
        var bitmapGraphics = File.Exists(Path.Combine(sourceDirectory, C64BitmapLibrary.MarkerFile));
        // A dual screen program (C128D / DCR) is built into a cartridge that also carries its manual.
        var dualConfig = Path.Combine(sourceDirectory, DualScreenEditions.ConfigName);
        var dual = !ultimate && DualScreenEditions.IsDual(profileId) && File.Exists(dualConfig);
        var cartridgeBinary = Path.Combine(sourceDirectory, "cartridge.bin");
        if (ultimate && File.Exists(cartridgeBinary))
        {
            // A program that ships a prebuilt cartridge binary gets an EasyFlash image next to the PRG (CrtWriter).
            cartridge = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".crt");
            var crtPath = cartridge;
            var crtName = name.ToUpperInvariant();
            post.Add(() => File.WriteAllBytes(crtPath, CrtWriter.EasyFlash(crtName, File.ReadAllBytes(cartridgeBinary), subType: 1)));
        }

        if (!ultimate && Petwin.C128Native.IsNative(profileId)) actions.Runner = "c128";

        if (Cc65Toolchain.Locate(repositoryRoot, environment) is { } cc65)
        {
            steps.Add(cc65.CreateBuild(
                Petwin.C128Native.IsNative(profileId) ? "c128" : C64Machine.Cc65TargetName, sources, program, projectDirectory, graphics,
                fps: fps, c64Spans: graphics && settings("RETRO_C64_SPANS") == "1",
                defines: bitmapGraphics
                    ? [.. ultimate ? Cc65Toolchain.UltimateDefines(profileId) : [], .. C64BitmapLibrary.LinkDefines]
                    : ultimate
                    // The large tile edition keeps its screen and bitmap at $C800 and above: the C stack moves below.
                    ? IsLargeMars(sourceDirectory)
                        ? [.. Cc65Toolchain.UltimateDefines(profileId), "-Wl", "-D,__HIMEM__=0xC800,-D,__STACKSIZE__=0x0500"]
                        : Cc65Toolchain.UltimateDefines(profileId)
                    // The 80 column profile of the plain C128: the terminal programs switch to that screen themselves.
                    : !dual ? profileId == Petwin.C128Native.Vdc80 &&
                        sources.Any(source => Path.GetFileName(source) == "ss_term_cc65.c") ? ["-DTERM_C128_80"] : null
                    // A game's screen and bitmap start at $8800: the C stack moves below them.
                    : graphics ? ["-DDUAL_SCREEN", "-Wl", "-D,__HIMEM__=0x8800,-D,__STACKSIZE__=0x0300"]
                    : ["-DDUAL_SCREEN"]));
            if (dual)
            {
                if (GameWorkspace.FindData(projectDirectory, "src", DualScreenEditions.ManualName) is not { } manualPath)
                {
                    missing.Add("the manual (assets/manual/" + DualScreenEditions.ManualName + ")");
                }
                else
                {
                    var config = File.ReadAllText(dualConfig);
                    var columns = DualScreenEditions.ManualColumnsOfConfig(config);
                    var document = Assets.ManualDocument.Parse(File.ReadAllText(manualPath));
                    var manual = document.Export(columns);
                    // The C128DCR's manual on the VDC is also drawn as bitmap pages, with its pictures.
                    byte[]? bitmap = null;
                    if (columns == 80 && DualScreenEditions.HasBitmapManual(config))
                    {
                        var art = GameWorkspace.FindData(projectDirectory, "src", Assets.ManualBitmap.PictureFileName);
                        bitmap = Assets.ManualBitmap.Export(document,
                            art is null ? null : Assets.SpriteDataset.FromJson(File.ReadAllText(art)));
                    }

                    var loader = Path.Combine(buildDirectory, "dual-cartridge.s");
                    var image = Path.Combine(buildDirectory, "dual-cartridge.bin");
                    cartridge = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".crt");
                    var crtPath = cartridge;
                    var crtName = name.ToUpperInvariant();
                    files.Add(new BuildFile(loader,
                        ReuCartridge.C128Loader(program, manual, bitmap, ReuCartridge.BitmapManualAddress)));
                    steps.Add(MarsBoot.Assemble(cc65, projectDirectory, loader, image, "0x8000"));
                    post.Add(() => File.WriteAllBytes(crtPath, ReuCartridge.C128Crt(crtName, File.ReadAllBytes(image))));
                    runPath = crtPath;
                }
            }

            var edition = Path.Combine(sourceDirectory, "mars_edition.h");
            if (ultimate && File.Exists(edition) && File.ReadAllText(edition).Contains("#define MARS_EDITION_ULTIMATE 1", StringComparison.Ordinal))
            {
                var loader = Path.Combine(buildDirectory, "mars-cartridge.s");
                var image = Path.Combine(buildDirectory, "mars-cartridge.bin");
                cartridge = Path.Combine(buildDirectory, name.ToLowerInvariant() + ".crt");
                var crtPath = cartridge;
                var art = IsLargeMars(sourceDirectory) ? Path.Combine(sourceDirectory, "mars_large_art.inc") : null;
                if (art is not null && !File.Exists(art)) missing.Add("the large tile art (mars_large_art.inc)");
                // ca65 does not open an absolute include path on Windows: it is given relative to the loader.
                files.Add(new BuildFile(loader, MarsBoot.Ultimate(program, art is null ? null : Path.GetRelativePath(buildDirectory, art))));
                // The large tile edition only runs from the cartridge: it brings the tiles.
                if (art is not null) runPath = cartridge;
                steps.Add(MarsBoot.Assemble(cc65, projectDirectory, loader, image, "0x8000"));
                post.Add(() => File.WriteAllBytes(crtPath, CrtWriter.MagicDesk("MARS CONQUEST", File.ReadAllBytes(image))));
            }
        }
        else
        {
            missing.Add("cc65 (extract it to .local-tools/cc65 or set CC65_HOME)");
        }

        (actions.RunPath, actions.Cartridge) = (runPath, cartridge);
        return program;
    }

    private static bool IsLargeMars(string sourceDirectory)
    {
        var edition = Path.Combine(sourceDirectory, "mars_edition.h");
        return File.Exists(edition) && File.ReadAllText(edition).Contains("#define MARS_LARGE 1", StringComparison.Ordinal);
    }
}
