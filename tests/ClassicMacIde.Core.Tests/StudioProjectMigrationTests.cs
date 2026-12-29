using ClassicMacIde.Core;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.Core.Tests;

public sealed class ClassicMacProjectMigrationTests : IDisposable
{
    private readonly DesignerWidgetRegistry _registry =
        ClassicMacWidgetCatalog.CreateRegistry();
    private readonly string _directory = Path.Combine(
        Path.GetTempPath(), "cms-migrate-" + Guid.NewGuid().ToString("N"));

    public ClassicMacProjectMigrationTests() => Directory.CreateDirectory(_directory);

    public void Dispose() => Directory.Delete(_directory, recursive: true);

    public static IEnumerable<object[]> SampleNames() =>
    [
        ["Notepad"], ["TextAdventure"], ["SerialTerminal"], ["RetroTerm"],
    ];

    private string SamplePath(string name) =>
        Path.Combine(AppContext.BaseDirectory, "Samples", name + ".cmideproj");

    /// <summary>The samples as they were saved in schema 1, kept so that upgrading an old project stays tested.</summary>
    private static string OldPath(string name) =>
        Path.Combine(AppContext.BaseDirectory, "Fixtures", "v1", name + ".cmideproj");

    [Theory]
    [MemberData(nameof(SampleNames))]
    public void ShippedSampleProjectsAreSavedInTheCurrentSchema(string name)
    {
        var shipped = File.ReadAllText(SamplePath(name)).ReplaceLineEndings("\n").TrimEnd();
        Assert.Equal(StudioProjectSerializer.CurrentSchemaVersion, StudioProjectSerializer.DetectSchemaVersion(shipped));
        var saved = StudioProjectSerializer.Serialize(StudioProjectSerializer.Deserialize(shipped, _registry));
        Assert.Equal(shipped, saved.ReplaceLineEndings("\n").TrimEnd());
    }

    [Theory]
    [MemberData(nameof(SampleNames))]
    public void OlderProjectsMigrateAndRoundTripAsCurrentSchema(string name)
    {
        var original = File.ReadAllText(OldPath(name));
        Assert.Equal(1, StudioProjectSerializer.DetectSchemaVersion(original));
        Assert.Equal(4, StudioProjectSerializer.CurrentSchemaVersion);

        var project = StudioProjectSerializer.Deserialize(original, _registry);
        var saved = StudioProjectSerializer.Serialize(project);
        var reloaded = StudioProjectSerializer.Deserialize(saved, _registry);

        Assert.Equal(
            StudioProjectSerializer.CurrentSchemaVersion,
            StudioProjectSerializer.DetectSchemaVersion(saved));
        Assert.Equal(project.Controls.Count, reloaded.Controls.Count);
        Assert.Equal(project.Components.Count, reloaded.Components.Count);
        Assert.Equal(project.FormTitle, reloaded.FormTitle);
        Assert.Equal(project.FormProperties, reloaded.FormProperties);
        // A second save is byte-identical: the format is stable.
        Assert.Equal(saved, StudioProjectSerializer.Serialize(reloaded));
    }

    [Fact]
    public void OlderFilesMigrateToTheMacPlatformAndNewFilesKeepTheirPlatform()
    {
        var original = File.ReadAllText(OldPath("Notepad"));

        var migrated = StudioProjectSerializer.Deserialize(original, _registry);
        Assert.Equal("mac", migrated.PlatformId);
        Assert.Contains(
            "\"platformId\": \"mac\"",
            StudioProjectSerializer.Serialize(migrated),
            StringComparison.Ordinal);

        var other = new StudioProject("P", "dos-8088-hercules", "T", [], formProperties:
            new MacFormProperties { ShowTitleBar = false, Movable = false });
        Assert.Equal("dos-x86", other.PlatformId);
        var reloaded = StudioProjectSerializer.Deserialize(
            StudioProjectSerializer.Serialize(other), _registry);
        Assert.Equal("dos-x86", reloaded.PlatformId);
    }

    [Fact]
    public void SavedFileCarriesTheIdeStamp()
    {
        var project = new StudioProject("P", "mac-se-68k", "T", []);

        var json = StudioProjectSerializer.Serialize(project);

        Assert.Contains("\"ide\": \"ClassicStudio ", json, StringComparison.Ordinal);
    }

    [Fact]
    public void NewerSchemaIsRejectedWithAClearMessage()
    {
        var error = Assert.Throws<NotSupportedException>(() =>
            StudioProjectSerializer.Deserialize(
                """{"schemaVersion":99}""", _registry));

        Assert.Contains("newer ClassicStudio", error.Message, StringComparison.Ordinal);
    }

    [Theory]
    [InlineData("""{"name":"x"}""")]
    [InlineData("""{"schemaVersion":0}""")]
    public void MissingOrZeroSchemaIsRejected(string json)
    {
        Assert.Throws<NotSupportedException>(() =>
            StudioProjectSerializer.Deserialize(json, _registry));
    }

    [Fact]
    public void InvalidJsonIsReportedAsInvalidData()
    {
        Assert.Throws<InvalidDataException>(() =>
            StudioProjectSerializer.Deserialize("{ nope", _registry));
    }

    [Fact]
    public void SavingOverAnOlderFileKeepsAOneTimeBackup()
    {
        var path = Path.Combine(_directory, "Old.cmideproj");
        File.Copy(OldPath("Notepad"), path);
        var original = File.ReadAllText(path);
        var project = StudioProjectSerializer.Load(path, _registry);

        StudioProjectSerializer.Save(path, project);
        StudioProjectSerializer.Save(path, project);

        var backup = path + ".v1.bak";
        Assert.True(File.Exists(backup));
        Assert.Equal(original, File.ReadAllText(backup));
        Assert.Equal(
            StudioProjectSerializer.CurrentSchemaVersion,
            StudioProjectSerializer.DetectSchemaVersion(File.ReadAllText(path)));
    }

    [Fact]
    public void SavingOverACurrentFileMakesNoBackup()
    {
        var path = Path.Combine(_directory, "New.cmideproj");
        var project = new StudioProject("P", "mac-se-68k", "T", []);

        StudioProjectSerializer.Save(path, project);
        StudioProjectSerializer.Save(path, project);

        Assert.Empty(Directory.GetFiles(_directory, "*.bak"));
    }
}
