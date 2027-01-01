using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests;

/// <summary>A project the wizard creates has to open again: the IDE loads the file it has just written.</summary>
public sealed class WizardProjectTests : IDisposable
{
    private readonly string _folder = Path.Combine(Path.GetTempPath(), "cms wizard " + Guid.NewGuid().ToString("N"));

    public void Dispose()
    {
        if (Directory.Exists(_folder)) Directory.Delete(_folder, recursive: true);
    }

    [Theory]
    [InlineData("dos-desktop", "dos-desktop-8088-hercules", "desktop-music")]
    [InlineData("amiga-desktop", "amiga-panels-a500", "desktop-music")]
    [InlineData("atari-st", "atari-st-color", "spreadsheet+win")]
    [InlineData("riscpc", "riscpc-610", "word-processor+win")]
    [InlineData("apple2", "apple-iie-lores", "text-app")]
    [InlineData("apple2", "apple-iie-dlores", "text-app")]
    public void CreatedProjectOpens(string platformId, string profileId, string templateId)
    {
        var platform = DesignerPlatforms.For(platformId);
        var profile = platform.TargetProfiles.Single(item => item.Id == profileId);
        Directory.CreateDirectory(_folder);
        var file = Path.Combine(_folder, "My Project.cmideproj");

        GameWorkspace.CreateProject(platform, templateId, profile, file);

        var project = StudioProjectSerializer.Load(file, platform.CreateWidgetRegistry(), platform.CreateComponentRegistry());
        Assert.Equal(profileId, project.TargetProfileId);
    }

    [Fact]
    public void GameBoyBuildNamesFilesFromTheProjectFolder()
    {
        var folder = Path.Combine(_folder, "My Project");
        var step = new GbdkToolchain("lcc.exe").CreateBuild(
            [Path.Combine(folder, "src", "main.c")], Path.Combine(folder, "build", "game.gb"), folder, "GAME", false, false, false);

        Assert.DoesNotContain(step.Arguments, argument => argument.Contains("My Project", StringComparison.Ordinal));
        Assert.Contains(Path.Combine("src", "main.c"), step.Arguments);
    }
}

public sealed class WizardTemplateValidationTests
{
    [Fact]
    public void EveryOfferedTemplateHasAFormItsTargetAccepts()
    {
        var problems = new List<string>();
        foreach (var platform in RetroPlatformCatalog.CreateDefault().All.OfType<IDesignerPlatform>())
        {
            var retro = (IRetroPlatform)platform;
            foreach (var version in retro.Versions)
                foreach (var hardware in version.Hardware)
                {
                    var profile = platform.TargetProfiles.FirstOrDefault(item => item.Id == hardware.Id);
                    if (profile is null) continue;
                    foreach (var type in retro.GetSoftwareTypes(hardware))
                        foreach (var template in retro.GetTemplates(version, hardware, type))
                        {
                            try
                            {
                                platform.CreateProject(template.Id, "Check", profile).Project.FormProperties.ValidateFor(profile);
                            }
                            catch (Exception error)
                            {
                                problems.Add($"{retro.Id} {hardware.Id} {template.Id}: {error.Message}");
                            }
                        }
                }
        }

        Assert.True(problems.Count == 0, string.Join(Environment.NewLine, problems.Distinct()));
    }
}
