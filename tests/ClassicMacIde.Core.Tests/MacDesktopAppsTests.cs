using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Tests;

/// <summary>The Macintosh Tracker and Tune Deck, and RetroLink, as New Project wizard templates.</summary>
public sealed class MacDesktopAppsTests
{
    private static readonly MacRetroPlatform Mac = new();

    private static string RepositoryRoot()
    {
        var directory = new DirectoryInfo(AppContext.BaseDirectory);
        while (directory is not null && !File.Exists(Path.Combine(directory.FullName, "ClassicMacIde.slnx"))) directory = directory.Parent;
        return directory?.FullName ?? throw new DirectoryNotFoundException("Repository root not found.");
    }

    private static TargetProfile Profile(string id) => MacTargetProfiles.All.Single(profile => profile.Id == id);

    private static string Create(string directory, string templateId, string profileId) =>
        GameWorkspace.CreateProject(Mac, templateId, Profile(profileId), Path.Combine(directory, "Deck.cmideproj"));

    [Theory]
    [InlineData("mac-plus-68k")]
    [InlineData("mac-se-68k")]
    [InlineData("mac-color-classic-68k")]
    [InlineData("mac-lc-iii-68k")]
    public void TheWizardOffersBothAsDesktopApplications(string profileId)
    {
        var hardware = Mac.Versions.SelectMany(version => version.Hardware).First(item => item.Id == profileId);
        var version = Mac.Versions.Last();
        var desktop = Mac.GetTemplates(version, hardware, RetroSoftwareType.Desktop).Select(template => template.Id).ToList();
        Assert.Contains(MacDesktopApps.TuneDeckId, desktop);
        Assert.Contains(MacDesktopApps.RetroLinkId, desktop);
        Assert.DoesNotContain(Mac.GetTemplates(version, hardware, RetroSoftwareType.Game),
            template => MacDesktopApps.Handles(template.Id));
    }

    [Fact]
    public void ATuneDeckProjectWritesItsSongsIntoTheResources()
    {
        var directory = Directory.CreateTempSubdirectory();
        try
        {
            Create(directory.FullName, MacDesktopApps.TuneDeckId, "mac-plus-68k");
            var source = Path.Combine(directory.FullName, "src");
            var songs = Directory.GetFiles(Path.Combine(directory.FullName, "assets", "sound"), "*" + SoundProject.Extension);
            Assert.Equal(SoundExamples.All.Count, songs.Length);

            var resources = File.ReadAllText(Path.Combine(source, MacDesktopApps.SongsResourceFile));
            Assert.Equal(songs.Length, resources.Split("data 'CtsS'").Length - 1);
            Assert.Contains("$\"43545331", resources);                              // "CTS1"
            var cmake = File.ReadAllText(Path.Combine(source, "CMakeLists.txt"));
            Assert.Contains("md_main.c", cmake);
            Assert.Contains("songs.r", cmake);

            // The workspace is not taken for a DOS tracker, and the Sound editor edits the songs.
            Assert.False(DosTrackerProject.IsSoundProject(source));
            Assert.Contains(EditorIds.Sound, EditorLayouts.ProjectEditors(directory.FullName));
            Assert.Equal(MacDesktopApps.TuneDeckBackend, MacProjectSourceWriter.FindStandaloneBackend(source));

            // A second build changes nothing; a song that is removed leaves the application.
            Assert.Empty(MacProjectSourceWriter.WriteStandaloneGameBuild(source, "DesignerForm"));
            File.Delete(songs[0]);
            Assert.Contains(MacDesktopApps.SongsResourceFile, MacProjectSourceWriter.WriteStandaloneGameBuild(source, "DesignerForm"));
        }
        finally { directory.Delete(recursive: true); }
    }

    [Fact]
    public void ARetroLinkProjectUsesTheSharedAgentCore()
    {
        var sources = Mac.CreateProject(MacDesktopApps.RetroLinkId, "Link", Profile("mac-plus-68k")).SourceFiles;
        Assert.Contains("retrolink.c", sources.Keys);
        Assert.Contains("retrolink.h", sources.Keys);
        Assert.Contains("rl_agent_feed", sources[MacDesktopApps.RetroLinkBackend]);
    }

    /// <summary>Builds both with Retro68; CMS_MACAPPS_BUILD names a folder to keep the results in.</summary>
    [RetroFact]
    public void BothCompileWithRetro68()
    {
        var keep = Environment.GetEnvironmentVariable("CMS_MACAPPS_BUILD");
        var root = string.IsNullOrEmpty(keep) ? Directory.CreateTempSubdirectory().FullName : keep;
        try
        {
            foreach (var template in new[] { MacDesktopApps.TuneDeckId, MacDesktopApps.RetroLinkId })
            {
                var folder = Path.Combine(root, template);
                Create(folder, template, "mac-plus-68k");
                var (code, output) = RetroToolchain.Bash(
                    "bash '" + RetroToolchain.ToWslPath(Path.Combine(RepositoryRoot(), "scripts", "wsl", "build-hello-mac.sh")) +
                    "' '" + RetroToolchain.ToWslPath(Path.Combine(folder, "src")) + "' '" +
                    RetroToolchain.ToWslPath(Path.Combine(folder, "build", "out")) + "' DesignerForm");
                File.WriteAllText(Path.Combine(folder, "build.log"), output);
                Assert.True(code == 0, template + ": " + output[Math.Max(0, output.Length - 3000)..]);
            }
        }
        finally
        {
            if (string.IsNullOrEmpty(keep)) Directory.Delete(root, recursive: true);
        }
    }
}
