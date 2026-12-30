using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Starter <c>main.c</c> programs for the source-only platforms (each compiles with its toolchain).</summary>
public static class SourceTemplates
{
    internal static RetroProjectTemplate C64GraphicalForm =>
        new(Gfxwin.GfxWinForm.TemplateId, "Graphical form (gfxwin)",
            "A GEOS-like pixel-graphics form built in the designer: title-barred windows, buttons, check boxes, " +
            "text fields, lists, sliders, menu bar, icons and a pointer, in a proportional bitmap font " +
            "(VIC-II hires; C128 VDC 640 x 200).", RetroSoftwareType.Desktop);

    public static string Commodore64(string templateId, string projectName) => templateId == Gfxwin.GfxWinForm.TemplateId
        ? Gfxwin.GfxWinForm.CreateMainSource(projectName)
        : templateId == "petwin-form"
        ? SourceTemplate.Render("c64_petwin_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        })
        : templateId == "sprite-game"
        ? SourceTemplate.Render("c64_sprite_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        })
        : SourceTemplate.Render("c64_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
            ["UPPER_PROJECT_NAME"] = projectName.ToUpperInvariant(),
        });

    public static string AppleII(string templateId, string projectName) => templateId == "hires-game"
        ? SourceTemplate.Render("apple2_hires_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        })
        : SourceTemplate.Render("apple2_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
            ["UPPER_PROJECT_NAME"] = projectName.ToUpperInvariant(),
        });

    public static string Amiga(string templateId, string projectName) => templateId == "game-loop"
        ? SourceTemplate.Render("amiga_game_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        })
        : SourceTemplate.Render("amiga_window_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["PROJECT_NAME"] = projectName,
        });

    public static string Cpm(string templateId, string projectName) => SourceTemplate.Render("cpm_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
    {
        ["PROJECT_NAME"] = projectName,
        ["UPPER_PROJECT_NAME"] = projectName.ToUpperInvariant(),
    });
}
