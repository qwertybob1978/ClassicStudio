using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests;

public sealed class CppEditionTests
{
    private static readonly string[] Platforms = ["dos-x86", "amiga", "atari-st", "mac", "archimedes", "riscpc"];

    private static IEnumerable<(IDesignerPlatform Platform, TargetProfile Profile, RetroProjectTemplate Template)> Offered(string platformId)
    {
        var platform = DesignerPlatforms.For(platformId);
        foreach (var version in platform.Versions)
            foreach (var hardware in version.Hardware)
                if (platform.TargetProfiles.FirstOrDefault(profile => profile.Id == hardware.Id) is { } profile)
                    foreach (var template in platform.GetTemplates(version, hardware, RetroSoftwareType.Game))
                        if (CppEditions.Handles(template.Id))
                            yield return (platform, profile, template);
    }

    [Theory]
    [InlineData("dos-x86")]
    [InlineData("amiga")]
    [InlineData("atari-st")]
    [InlineData("mac")]
    [InlineData("archimedes")]
    [InlineData("riscpc")]
    public void EveryOfferedEditionHasItsSourcesAndNoCMain(string platformId)
    {
        var offered = Offered(platformId).DistinctBy(item => (item.Profile.Id, item.Template.Id)).ToArray();
        Assert.NotEmpty(offered);
        foreach (var (platform, profile, template) in offered)
        {
            var files = platform.CreateProject(template.Id, "Game", profile).SourceFiles;
            Assert.Contains("main.cpp", files.Keys);
            Assert.DoesNotContain("main.c", files.Keys);
            // Every C++ header the sources include is in the project (the C headers depend on #if: compiling checks those).
            foreach (var (name, content) in files.Where(file => file.Key.EndsWith(".cpp") || file.Key.EndsWith(".hpp")))
                foreach (System.Text.RegularExpressions.Match include in
                         System.Text.RegularExpressions.Regex.Matches(content, "#include \"([^\"]+[.]hpp)\""))
                    Assert.True(files.ContainsKey(include.Groups[1].Value),
                        $"{platformId} {profile.Id} {template.Id}: {name} includes the missing {include.Groups[1].Value}");
        }
    }

    [Theory]
    [InlineData("dos-x86", "dos-8088-hercules")]
    [InlineData("amiga", "amiga-500")]
    [InlineData("atari-st", "atari-st-color")]
    [InlineData("mac", "mac-plus-68k")]
    [InlineData("archimedes", "arc-a3000")]
    [InlineData("riscpc", "riscpc-610")]
    public void ASavedProjectStaysWithoutACMain(string platformId, string profileId)
    {
        var directory = Directory.CreateTempSubdirectory("cms-cpp-").FullName;
        try
        {
            var platform = DesignerPlatforms.For(platformId);
            var profile = platform.TargetProfiles.Single(item => item.Id == profileId);
            var path = GameWorkspace.CreateProject(platform, "cpp-cellar-chase+gfx", profile, Path.Combine(directory, "Game.cmideproj"));
            platform.WriteGeneratedSources(StudioProjectSerializer.Load(path, platform.CreateWidgetRegistry(), platform.CreateComponentRegistry()), directory);
            var source = Path.Combine(directory, GameWorkspace.SourceFolder);
            Assert.True(File.Exists(Path.Combine(source, "main.cpp")));
            Assert.False(File.Exists(Path.Combine(source, "main.c")));
        }
        finally
        {
            Directory.Delete(directory, true);
        }
    }

    [Fact]
    public void EveryGameFolderBelongsToAnEdition()
    {
        var folders = Directory.GetDirectories(Path.Combine(RepositoryRoot(), "platforms", "cpp", "games"))
            .Select(Path.GetFileName).ToArray();
        var assembly = typeof(CppEditions).Assembly;
        var used = Offered("dos-x86").Select(item => item.Template.Id).Distinct().ToArray();
        Assert.Equal(folders.Length - 3 /* the shared folders: expedition, expedition-grid, flight */, CppEditions.GameIds.Count);
        Assert.Equal(CppEditions.GameIds.Count, used.Select(id => LinkEditions.BaseTemplate(CppEditions.BaseTemplate(id)).Replace("+gfx", "")).Distinct().Count());
    }

    [Theory]
    [InlineData("atari-st", "atari-st-color")]
    [InlineData("archimedes", "arc-a3000")]
    public void TheTextSpreadsheetHasACppEdition(string platformId, string profileId)
    {
        var platform = DesignerPlatforms.For(platformId);
        var version = platform.Versions.First(v => v.Hardware.Any(h => h.Id == profileId));
        var offered = platform.GetTemplates(version, version.Hardware.First(h => h.Id == profileId), RetroSoftwareType.Desktop);
        Assert.Contains(offered, template => template.Id == "cpp-spreadsheet");
        var files = platform.CreateProject("cpp-spreadsheet", "Sheet", platform.TargetProfiles.Single(p => p.Id == profileId)).SourceFiles;
        Assert.Contains("main.cpp", files.Keys);
        Assert.Contains("sheet_screen.cpp", files.Keys);
        Assert.Contains("sheet.c", files.Keys);
        Assert.DoesNotContain("main.c", files.Keys);
        Assert.DoesNotContain("ss_text.c", files.Keys);
    }

    [Fact]
    public void TheAtariStWordProcessorHasACppEdition()
    {
        var platform = DesignerPlatforms.For("atari-st");
        var files = platform.CreateProject("cpp-word-processor", "Words", platform.TargetProfiles.Single(p => p.Id == "atari-st-color")).SourceFiles;
        Assert.Contains("main.cpp", files.Keys);
        Assert.Contains("editor.cpp", files.Keys);
        Assert.Contains("wp_core.c", files.Keys);
        Assert.DoesNotContain("main.c", files.Keys);
    }

    [Fact]
    public void RidgefallIsOfferedInBothLanguagesOnThe386VgaProfile()
    {
        var platform = DesignerPlatforms.For("dos-x86");
        var version = platform.Versions.First(v => v.Hardware.Any(h => h.Id == "dos-80386-vga"));
        var offered = platform.GetTemplates(version, version.Hardware.First(h => h.Id == "dos-80386-vga"), RetroSoftwareType.Game)
            .Select(template => template.Id).ToList();
        Assert.Contains("ridgefall", offered);
        Assert.Contains("cpp-ridgefall", offered);
    }

    [Fact]
    public void PlatformsWithoutACppCompilerOfferNoEdition() =>
        Assert.All(new[] { "c64", "apple2", "cpm-z80" }, id => Assert.Empty(Offered(id)));

    private static string RepositoryRoot()
    {
        for (var directory = new DirectoryInfo(AppContext.BaseDirectory); directory is not null; directory = directory.Parent)
            if (File.Exists(Path.Combine(directory.FullName, "ClassicMacIde.slnx"))) return directory.FullName;
        throw new InvalidOperationException("The repository root was not found.");
    }
}
