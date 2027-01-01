using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using Xunit;

namespace ClassicMacIde.Core.Tests;

public sealed class PlainDataHeadersTests : IDisposable
{
    private readonly string _folder = Path.Combine(Path.GetTempPath(), "cms-data-headers-" + Guid.NewGuid().ToString("N"));

    public void Dispose()
    {
        if (Directory.Exists(_folder)) Directory.Delete(_folder, true);
    }

    [Theory]
    [InlineData("ridgefall", "ridge")]
    [InlineData("mars-conquest+gfx", "mars")]
    public void KeepsAHeaderItsGameExports(string template, string stem)
    {
        var data = Create(template, stem);
        var header = Path.Combine(_folder, GameWorkspace.SourceFolder, stem + "_data.h");
        var before = File.ReadAllText(header);

        Assert.Empty(PlainDataHeaders.Refresh(_folder, GameWorkspace.SourceFolder, [data]));
        Assert.Equal(before, File.ReadAllText(header));
    }

    [Fact]
    public void RewritesAPlainTableHeader()
    {
        var data = Create("sunset-circuit+gfx", "race");
        var set = DataSet.Load(data);
        set.Tables.Single(table => table.Name == "tuning").Rows[0][0] = "17";
        set.Save(data);

        Assert.Equal(["race_data.h"], PlainDataHeaders.Refresh(_folder, GameWorkspace.SourceFolder, [data]));
        Assert.Contains("17", File.ReadAllText(Path.Combine(_folder, GameWorkspace.SourceFolder, "race_data.h")), StringComparison.Ordinal);
    }

    private string Create(string template, string stem)
    {
        var platform = DesignerPlatforms.For("dos-x86");
        GameWorkspace.CreateProject(platform, template, platform.TargetProfiles.Single(profile => profile.Id == "dos-80386-vga"),
            Path.Combine(_folder, "Probe.cmideproj"));
        return Path.Combine(_folder, GameWorkspace.AssetsFolder, "data", stem + ".cmdata");
    }
}
