using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms;

/// <summary>
/// The Macintosh platform module. It wraps the existing target profile table and
/// project templates, so the wizard sees the same machines the IDE already builds for.
/// </summary>
public sealed class MacRetroPlatform : IDesignerPlatform, IMacShell, IPaletteModeChoices, IExportInstructions
{
    private static readonly string[] MonochromeFamily = ["mac-plus-68k", "mac-se-68k"];

    public string Id => StudioProject.DefaultPlatformId;
    DiskSupport IRetroPlatform.ModuleDisk => MacModule.Disk;
    PlatformEditorSet IRetroPlatform.ModuleEditors => new(Sprites: true, Tiles: false, Flow: true);
    string IRetroPlatform.BasicUnsupportedReason => "RetroBASIC has no Macintosh console yet.";
    bool IRetroPlatform.HasWideInt => true;

    public string SourceFolderName => "src";

    public Profiles.PlatformSoundProfile? SoundProfile { get; } = new("Macintosh", ["macsnd"], "macsnd", true)
    {
        ExportFormats = ["MacSndNotes", "MacSndSampled", "GameSound"],
        CardEmulator = "basilisk",
    };

    public IReadOnlyList<string> PaletteModeIds { get; } = ["mac"];

    public string ExportInstructions =>
        "Insert the disk in a Macintosh or emulator that has started from your own System disk, and open the application.";

    public IReadOnlyList<TargetProfile> TargetProfiles => MacTargetProfiles.All;

    public DesignerWidgetRegistry CreateWidgetRegistry() => ClassicMacWidgetCatalog.CreateRegistry();

    public DesignerNonVisualComponentRegistry CreateComponentRegistry() =>
        ClassicMacNonVisualComponentCatalog.CreateRegistry();

    public TemplateOutput CreateProject(string templateId, string projectName, TargetProfile profile)
    {
        if (Source.CppEditions.Handles(templateId))
        {
            var edition = CreateEdition(Source.CppEditions.BaseTemplate(templateId), projectName, profile);
            return edition with { SourceFiles = Source.CppEditions.Apply(edition.SourceFiles, templateId, Id) };
        }

        if (!Source.LinkEditions.Handles(templateId)) return CreateEdition(templateId, projectName, profile);
        var game = CreateEdition(Source.LinkEditions.BaseTemplate(templateId), projectName, profile);
        return game with { SourceFiles = Source.LinkEditions.Apply(game.SourceFiles, templateId) };
    }

    private TemplateOutput CreateEdition(string templateId, string projectName, TargetProfile profile) =>
        Source.SpreadsheetApp.IsSpreadsheet(templateId)
            ? new(new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, new MacFormProperties(), null, Id),
                Source.SpreadsheetApp.SourceFiles(Id))
            : Source.WordProcessorTemplate.Handles(templateId)
            ? Source.WordProcessorTemplate.Create(Id, templateId, projectName, profile)
            : Source.MacDesktopApps.Handles(templateId)
            ? Source.MacDesktopApps.Create(templateId, projectName, profile)
            : Source.LvglExamples.Handles(templateId)
            ? Source.MacLvglForm.CreateExample(templateId, projectName, profile)
            : templateId is Source.MacLvglForm.TemplateId or Source.MacLvglForm.FullScreenTemplateId
            ? Source.MacLvglForm.CreateProject(projectName, profile, templateId == Source.MacLvglForm.FullScreenTemplateId)
            : MacProjectTemplates.Get(templateId).Create(projectName, profile);

    public IReadOnlyList<string> WriteGeneratedSources(StudioProject project, string projectDirectory)
    {
        ArgumentNullException.ThrowIfNull(project);
        var sourceDirectory = Path.Combine(projectDirectory, SourceFolderName);
        if (Source.MacLvglForm.IsLvglProject(project))
        {
            return Source.MacLvglForm.WriteSources(project, sourceDirectory);
        }

        if (MacProjectSourceWriter.FindStandaloneBackend(sourceDirectory) is not null)
        {
            return MacProjectSourceWriter.WriteStandaloneGameBuild(sourceDirectory, "DesignerForm");
        }

        var profile = MacTargetProfiles.All.Single(item => item.Id == project.TargetProfileId);
        var generated = MacFormCodeGenerator.Generate(
            profile,
            "DesignerForm",
            project.FormTitle,
            project.FormTypeName,
            project.Controls.ToArray(),
            CreateWidgetRegistry(),
            project.Components.ToArray(),
            CreateComponentRegistry(),
            project.FormProperties,
            project.ApplicationInfo);
        return MacProjectSourceWriter.WriteGeneratedFiles(
            generated, sourceDirectory);
    }

    public string DisplayName => "Classic Macintosh";

    public string Description =>
        "Applications for the 68k Macintosh (System 6 and 7) built with Retro68, with a visual designer.";

    public string? KernelLayer => null;

    public IReadOnlyList<RetroPlatformVersion> Versions { get; } = CreateVersions();

    public IReadOnlyList<string> SupportedEditors { get; } = [RetroEditorIds.Designer];

    public IReadOnlyList<RetroSoftwareType> GetSoftwareTypes(RetroHardwareSpec hardware)
    {
        ArgumentNullException.ThrowIfNull(hardware);
        return [RetroSoftwareType.Desktop, RetroSoftwareType.Game];
    }

    public IReadOnlyList<RetroProjectTemplate> GetTemplates(
        RetroPlatformVersion version,
        RetroHardwareSpec hardware,
        RetroSoftwareType softwareType)
    {
        ArgumentNullException.ThrowIfNull(version);
        ArgumentNullException.ThrowIfNull(hardware);
        // Templates need a compiler (68k), not an emulator: the Macintosh II profiles build but have no emulator here.
        var builds = TargetProfiles.Any(profile => profile.Id == hardware.Id && profile.CanBuild);
        var lvgl = softwareType == RetroSoftwareType.Desktop && builds
            ? [new RetroProjectTemplate(
                Source.MacLvglForm.TemplateId, "LVGL form",
                "A window built from LVGL widgets (the same widget set as DOS and the Amiga), drawn through QuickDraw. " +
                "1-bit on the Plus and SE, 256 colours on colour Macs.", RetroSoftwareType.Desktop),
              new RetroProjectTemplate(
                Source.MacLvglForm.FullScreenTemplateId, "LVGL form (full screen)",
                "The same form on the whole screen, menu bar covered; Command-Q or Esc leaves.", RetroSoftwareType.Desktop),
              .. Source.LvglExamples.Templates()]
            : Array.Empty<RetroProjectTemplate>();
        if (softwareType == RetroSoftwareType.Desktop && builds)
        {
            lvgl = [.. lvgl, Source.SpreadsheetApp.Template(Id), .. Source.MacDesktopApps.Templates()];
        }

        RetroProjectTemplate[] offered = builds
            ? MacProjectTemplates.All
                .Where(template => softwareType == (Source.PortableGameTemplate.IsGame(template.Id) ? RetroSoftwareType.Game : RetroSoftwareType.Desktop))
                .Where(template => !Source.PortableGameTemplate.IsGraphics(template.Id) || Source.PortableGameTemplate.GraphicsAvailable(Id))
                .Select(template => new RetroProjectTemplate(
                    template.Id, template.DisplayName, template.Description, softwareType))
                .Concat(lvgl)
                .Concat(Source.WordProcessorTemplate.For(Id, hardware with { CanBuildAndRun = builds }, softwareType))
                .ToArray()
            : [];
        return [.. offered, .. Source.CppEditions.Variants(Id, hardware.Id, offered), .. Source.LinkEditions.Variants(Id, hardware.Id, offered)];
    }

    private static IReadOnlyList<RetroPlatformVersion> CreateVersions()
    {
        var profiles = MacTargetProfiles.All;
        var m68k = profiles.Where(profile => profile.Architecture == MacArchitecture.M68k).ToArray();
        return
        [
            new RetroPlatformVersion(
                "system-6",
                "System 6",
                m68k.Where(profile => MonochromeFamily.Contains(profile.Id)).Select(ToHardware).ToArray()),
            new RetroPlatformVersion(
                "system-7",
                "System 7",
                m68k.Select(ToHardware).ToArray()),
        ];
    }

    private static RetroHardwareSpec ToHardware(TargetProfile profile) =>
        new(
            profile.Id,
            profile.DisplayName,
            "Motorola 68000 family",
            MemoryKilobytes: profile.ColorMode == DisplayColorMode.Monochrome ? 4096 : 8192,
            GraphicsDescription:
                $"{profile.ScreenWidth}x{profile.ScreenHeight}, {profile.ColorDepthBits}-bit {profile.ColorMode.ToString().ToLowerInvariant()}",
            new GraphicsProfile(
                profile.ScreenWidth,
                profile.ScreenHeight,
                profile.ColorDepthBits,
                profile.ColorDepthBits == 1 ? PaletteModel.Fixed : PaletteModel.Clut),
            CanBuildAndRun: profile.CanBuild && profile.SupportedEmulators.Count > 0,
            Notes: profile.VerificationState != TargetVerificationState.Candidate
                ? null
                : !profile.CanBuild
                    ? "Design only: there is no compiler for this processor."
                    : profile.SupportedEmulators.Contains(MacEmulator.BasiliskII)
                        ? "Candidate target: run it in Basilisk II; it is not fully verified."
                        : "Candidate target: it builds, but no emulator here runs it.");
}
