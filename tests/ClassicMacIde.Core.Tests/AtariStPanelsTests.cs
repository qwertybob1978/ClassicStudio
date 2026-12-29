using System.Diagnostics;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

/// <summary>The Tracker, Tune Deck and RetroLink windows on the Atari ST: wizard, project, songs, editors, disk and build.</summary>
public sealed class AtariStPanelsTests : IDisposable
{
    private readonly DirectoryInfo _root = Directory.CreateTempSubdirectory("cms-stpanels-");

    public void Dispose()
    {
        if (Environment.GetEnvironmentVariable("CMS_ST_PANELS_OUT") is null) _root.Delete(recursive: true);
    }

    private static TargetProfile Profile(string id) => TargetProfileCatalog.Find(id)!;

    private string Create(string profileId)
    {
        var folder = Environment.GetEnvironmentVariable("CMS_ST_PANELS_OUT") is { Length: > 0 } keep
            ? Path.Combine(keep, profileId) : _root.FullName;
        Directory.CreateDirectory(folder);
        GameWorkspace.CreateProject(DesignerPlatforms.For(AtariSt.Id), AtariStPanels.TemplateId, Profile(profileId),
            Path.Combine(folder, "Panels.cmideproj"));
        return folder;
    }

    [Theory]
    [InlineData(AtariSt.StMono, true)]
    [InlineData(AtariSt.SteMono, true)]
    [InlineData(AtariSt.StColor, false)]
    [InlineData(AtariSt.SteColor, false)]
    public void TheWizardOffersTheWindowsOnTheMonochromeProfiles(string profileId, bool offered)
    {
        var platform = (SourceRetroPlatform)DesignerPlatforms.For(AtariSt.Id);
        var meta = RetroPlatformCatalog.CreateDefault().Get(AtariSt.Id);
        var (version, hardware) = meta.Versions.SelectMany(v => v.Hardware.Select(h => (v, h))).Single(item => item.h.Id == profileId);

        var ids = platform.GetTemplates(version, hardware, RetroSoftwareType.Desktop).Select(t => t.Id);

        Assert.Equal(offered, ids.Contains(AtariStPanels.TemplateId));
    }

    [Fact]
    public void TheProjectHoldsTheProgramAndEveryBundledSongAsAnAssetAndAsASongFile()
    {
        var directory = Create(AtariSt.StMono);
        var source = Path.Combine(directory, "src");

        foreach (var file in new[] { "main.c", "tracker.c", "deck.c", "link.c", "sequencer.c", "songfile.c", "retrolink.c", "compat/dos.h" })
        {
            Assert.True(File.Exists(Path.Combine(source, file)), file);
        }

        var assets = Directory.GetFiles(Path.Combine(directory, "assets", "sound"), "*.cmsound");
        var songs = Directory.GetFiles(Path.Combine(directory, "build"), "*.CTS");
        Assert.Equal(Math.Min(SoundExamples.All.Count, AtariStPanelsMusic.MaxSongs), assets.Length);
        Assert.Equal(assets.Length, songs.Length);
        Assert.All(songs, song => Assert.Equal("CTS1"u8.ToArray(), File.ReadAllBytes(song)[..4]));
        Assert.All(songs, song => Assert.InRange(File.ReadAllBytes(song)[4], 1, AtariStPanelsMusic.ArrangedTracks));
        // Without samples the whole library fits beside the program on one floppy.
        Assert.True(songs.Sum(song => new FileInfo(song).Length) < 500_000);

        var editors = EditorLayouts.Resolve(AtariSt.Id, EditorLayouts.KindOf(directory, "src", AtariSt.Id), null,
            new EditorPrefs([], []), AtariSt.StMono, EditorLayouts.ProjectEditors(directory));
        Assert.Contains(EditorIds.Sound, editors.Ids);
        Assert.DoesNotContain(EditorIds.Designer, editors.Ids);
    }

    [Fact]
    public void TheFloppyHoldsTheProgramAndTheSongsInTheRootFolder()
    {
        var program = new byte[3000];
        var image = AtariStDisk.Create("PANELS", program, autoStart: false, [("ONE.CTS", "CTS1x"u8.ToArray()), ("TWO.CTS", new byte[2000])]);

        var root = 512 * 7;
        Assert.Equal("PANELS  PRG", System.Text.Encoding.ASCII.GetString(image, root, 11));
        Assert.Equal("ONE     CTS", System.Text.Encoding.ASCII.GetString(image, root + 32, 11));
        Assert.Equal("TWO     CTS", System.Text.Encoding.ASCII.GetString(image, root + 64, 11));
        Assert.Equal(5, BitConverter.ToInt32(image, root + 32 + 28));
    }

    [Theory]
    [InlineData(AtariSt.StMono)]
    public async Task TheProgramBuildsWithTheRealCompiler(string profileId)
    {
        if (Environment.GetEnvironmentVariable(AtariStToolchain.EnvironmentVariable) is not { Length: > 0 }) return;
        var directory = Create(profileId);
        var plan = SourceBuildPlan.Create(AtariSt.Id, profileId, "Panels", directory, _root.FullName);
        Assert.True(plan.CanBuild, string.Join(", ", plan.Missing));
        Directory.CreateDirectory(Path.GetDirectoryName(plan.ProgramPath)!);
        foreach (var step in plan.Steps)
        {
            var start = new ProcessStartInfo(step.FileName) { WorkingDirectory = step.WorkingDirectory, RedirectStandardError = true, RedirectStandardOutput = true };
            foreach (var argument in step.Arguments) start.ArgumentList.Add(argument);
            using var process = Process.Start(start)!;
            var error = process.StandardError.ReadToEndAsync();
            var output = process.StandardOutput.ReadToEndAsync();
            await process.WaitForExitAsync();
            Assert.True(process.ExitCode == 0, await output + await error);
            if (Environment.GetEnvironmentVariable("CMS_ST_PANELS_OUT") is { } keep) File.WriteAllText(Path.Combine(keep, "compiler.txt"), await error);
        }

        Assert.True(File.Exists(plan.ProgramPath));
    }
}
