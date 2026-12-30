using System.Text;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class PlatformAdaptationRawSnapshotTests
{
    private static readonly string[] SpreadsheetPlatforms = ["amiga", "dos-x86"];

    [Theory]
    [InlineData("mac-plus-68k")]
    [InlineData("amiga-1200")]
    public void LvglDrawsTheSameFormOnPaperAndInColour(string profileId)
    {
        GeneratorRawRecord.Verify("lvgl-adaptation-" + profileId, _ =>
        {
            var profile = TargetProfileCatalog.Find(profileId)!;
            var registry = AmigaLvglForm.CreateRegistry();
            var controls = new[]
            {
                registry.CreateControl("White", "static-text", 12, 12, "lv_color_hex(0xFFFFFF)"),
                registry.CreateControl("Black", "button", 12, 42, "lv_color_black()")
                    .WithProperty("color", "#000000").WithEvent("OnClick", "lv_color_black"),
                registry.CreateControl("Slider", "lvgl-slider", 12, 82, "lv_color_hex(0x00000F)")
                    .WithProperty("color", "#00000F").WithProperty("backgroundColor", "#123456"),
                registry.CreateControl("Choices", "lvgl-dropdown", 12, 112)
                    .WithProperty("items", "lv_color_hex(0x000000)\nlv_color_hex(0xFFFFFF)"),
                registry.CreateControl("List", "lvgl-list", 12, 156)
                    .WithProperty("items", "lv_color_black()\nlv_color_hex(0x00000F)"),
                registry.CreateControl("Matrix", "lvgl-button-matrix", 12, Math.Min(232, profile.ScreenHeight - 100))
                    .WithProperty("items", "lv_color_black()\nOther"),
            };
            return
            [
                Record("weak/form.c", AmigaLvglForm.GenerateForm(profile, controls, registry)),
                Record("external/form.c", AmigaLvglForm.GenerateForm(profile, controls, registry, weakHandlers: false)),
            ];
        });
    }

    [Fact]
    public void BothWimpProgramsKeepTheirSourceFiles()
    {
        GeneratorRawRecord.Verify("wimp-adaptation", _ =>
        {
            var lines = new List<string>();
            foreach (var platformId in new[] { AcornComputers.ArchimedesId, AcornComputers.RiscPcId })
            {
                var platform = DesignerPlatforms.For(platformId);
                foreach (var profile in platform.TargetProfiles)
                {
                    foreach (var template in new[] { RiscOsWimpApps.MusicTemplateId, RiscOsWimpApps.RetroLinkTemplateId })
                    {
                        var project = platform.CreateProject(template, "Wimp sample", profile);
                        lines.AddRange(project.SourceFiles.Select(file => Record($"{profile.Id}/{template}/{file.Key}", file.Value)));
                    }
                }
            }

            return lines;
        });
    }

    [Fact]
    public void SpreadsheetHeadersKeepEveryDisplayVariant()
    {
        GeneratorRawRecord.Verify("spreadsheet-adaptation", _ =>
        {
            var lines = new List<string>
            {
                Record("text/ss_config.h", SpreadsheetApp.TextConfig()),
                Record("amiga-default/ss_config.h", SpreadsheetApp.AmigaConfig(null)),
            };
            foreach (var platformId in SpreadsheetPlatforms)
            {
                foreach (var profile in DesignerPlatforms.For(platformId).TargetProfiles)
                {
                    var files = SpreadsheetApp.SourceFiles(platformId, profile);
                    lines.Add(Record($"{profile.Id}/ss_config.h", files["ss_config.h"]));
                }
            }

            return lines;
        });
    }

    private static string Record(string file, string content) => GeneratorRawRecord.Bytes(file, Encoding.UTF8.GetBytes(content));
}
