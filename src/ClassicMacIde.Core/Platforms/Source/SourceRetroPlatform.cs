using System.Text;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms.Source.Petwin;
using ClassicMacIde.Core.Platforms.Source.Gfxwin;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// A platform whose projects are plain C source (no widget designer yet): Commodore 64, Commodore 128 CP/M,
/// Apple II and Amiga. It wraps the wizard metadata of a <see cref="DescribedRetroPlatform"/> and adds target
/// profiles plus new-project templates, so the wizard can create a project and the shell can build and run it.
/// </summary>
public partial class SourceRetroPlatform : IDesignerPlatform
{
    private static readonly UTF8Encoding Utf8NoBom = new(false);
    private readonly DescribedRetroPlatform _meta;
    private readonly Func<string, string, string> _mainSource;
    private readonly ISourceFormSupport? _form;
    private readonly bool _lvgl;

    public SourceRetroPlatform(
        DescribedRetroPlatform meta,
        IReadOnlyList<TargetProfile> profiles,
        Func<string, string, string> mainSource,
        ISourceFormSupport? form = null,
        bool lvgl = false)
    {
        _meta = meta;
        _form = form;
        TargetProfiles = profiles;
        _mainSource = mainSource;
        _lvgl = lvgl;
    }

    public string Id => _meta.Id;

    public string DisplayName => _meta.DisplayName;

    public string Description => _meta.Description;

    public string? KernelLayer => _meta.KernelLayer;

    public IReadOnlyList<RetroPlatformVersion> Versions => _meta.Versions;

    public IReadOnlyList<string> SupportedEditors => _meta.SupportedEditors;

    public IReadOnlyList<TargetProfile> TargetProfiles { get; }

    public string SourceFolderName => "src";
    public bool UsesSourceBuildPlan => true;

    public virtual ISourceBuildPlanner? BuildPlanner => null;

    public virtual PlatformSoundProfile? SoundProfile => null;

    public virtual bool UsesCartridgeImage => false;

    SourceModuleBuild? IDesignerPlatform.ModuleBuild => ModuleBuild;
    DiskSupport? IRetroPlatform.ModuleDisk => Disk;
    PlatformEditorSet? IRetroPlatform.ModuleEditors => EditorSet;
    bool IRetroPlatform.HasWideInt => HasWideInt;
    string? IRetroPlatform.BasicUnsupportedReason => BasicUnsupportedReason;

    internal virtual SourceModuleBuild? ModuleBuild => null;

    internal virtual SourceAssetOptions AssetOptions => SourceAssetOptions.Default;

    internal virtual (PaletteCapabilities Value, string? Before)? DefaultPalette => null;

    internal virtual PortableGameSupport? PortableGame => null;

    /// <summary>Gets whether the module uses the shared portable game templates.</summary>
    public bool UsesPortableGameTemplates => PortableGame is not null;

    internal virtual (RetroArchCore Value, string? Before)? RetroArch => null;

    internal virtual IReadOnlyList<string> SharedEmulatorIds => [];

    public virtual IReadOnlyList<SpriteEditorFormat> SpriteFormats => [];

    public virtual IReadOnlyList<TileEditorFormat> TileFormats => [];

    public virtual Func<string, IReadOnlyList<IndexedBitmap>, string>? ExportTileArt => null;

    public virtual IReadOnlyList<PlatformPaletteMode> PaletteModes => [];

    internal virtual int? StaticAssetBudget => null;

    /// <summary>Gets whether the platform's compiler has a 32-bit <c>int</c> (used by the code checkers).</summary>
    internal virtual bool HasWideInt => false;

    internal static IEnumerable<PlatformPaletteMode> RegisteredPaletteModes => RetroPlatformCatalog.BuiltIn.All
        .OfType<SourceRetroPlatform>().SelectMany(platform => platform.PaletteModes);

    internal static SourceRetroPlatform? Find(string? platformId) => RetroPlatformCatalog.FindBuiltIn(platformId) as SourceRetroPlatform;

    internal static IEnumerable<SourceRetroPlatform> Registered => RetroPlatformCatalog.BuiltIn.All.OfType<SourceRetroPlatform>();

    internal static IEnumerable<(T Value, string? Before)> RegisteredEntries<T>(
        Func<SourceRetroPlatform, (T Value, string? Before)?> select)
    {
        foreach (var platform in Registered)
        {
            if (select(platform) is { } entry)
            {
                yield return entry;
            }
        }
    }

    // Preserve established list positions while built-in data moves out of shared tables.
    internal static IReadOnlyList<T> IncludeModuleEntries<T>(
        IReadOnlyList<T> entries, IEnumerable<(T Value, string? Before)> contributions, Func<T, string> key)
    {
        var result = entries.ToList();
        foreach (var (value, before) in contributions)
        {
            var index = before is null ? -1 : result.FindIndex(entry => key(entry) == before);
            result.Insert(index < 0 ? result.Count : index, value);
        }

        return result.AsReadOnly();
    }

    internal virtual Func<string, string, GameProfile?>? GameDetector => null;

    internal virtual EditorLayout? GetEditorLayout(string? hardwareId) => null;

    internal virtual PlatformEditorSet? EditorSet => null;

    internal virtual string? BasicUnsupportedReason => null;

    internal static IEnumerable<string> BasicUnsupportedPlatformIds => RetroPlatformCatalog.BuiltIn.All
        .Where(platform => platform.BasicUnsupportedReason is not null).Select(platform => platform.Id);

    internal virtual Func<string, string?>? TemplatePreview => null;

    internal virtual SmallComputer? SmallComputer => null;

    /// <summary>The graphics backend source of a module whose games do not use <see cref="PortableGame"/>.</summary>
    internal virtual string? GraphicsBackendFile => null;

    /// <summary>The graphics backend of one hardware profile; null where the profile has none.</summary>
    internal virtual string? GraphicsBackendFor(string? hardwareId) => GraphicsBackendFile;

    /// <summary>The text-game backend source of the module.</summary>
    internal virtual string? TextBackendFile => null;

    /// <summary>A shared text-game backend whose games are this module's when no module has the hardware profile.</summary>
    internal virtual string? DefaultTextBackendFile => null;

    /// <summary>The text-game backend the module's projects are made with.</summary>
    internal virtual string? ProjectTextBackendFile => TextBackendFile ?? SharedTextBackendFile;

    internal static SourceRetroPlatform? ForDefaultTextBackend(string backend) =>
        Registered.FirstOrDefault(platform => platform.DefaultTextBackendFile == backend);

    /// <summary>Gets whether a RetroLink agent runs on the machine.</summary>
    public virtual bool HasRetroLinkAgent => false;

    /// <summary>Gets whether the IDE runs programs on the real machine.</summary>
    public virtual bool RunsOnHardware => false;

    /// <summary>Gets what to tell the user when the emulator starts, or null.</summary>
    public virtual string? EmulatorNote => null;

    /// <summary>Gets whether the machine's forms are drawn on the VIC-II character screen, with gfxwin as a second toolkit.</summary>
    public virtual bool UsesVicDesktop => false;

    /// <summary>Gets whether the profile has the Split screen editor.</summary>
    internal virtual bool HasRasterSplit(string? hardwareId) => false;

    /// <summary>Gets whether projects can have manual pages.</summary>
    internal virtual bool HasManualPages => false;

    /// <summary>Gets whether the character set is a Commodore one, with multicolour characters.</summary>
    internal virtual bool HasCommodoreCharset => false;

    /// <summary>Gets whether the profile runs the native hex tactics games.</summary>
    internal virtual bool HasTacticsGames(string? hardwareId) => false;

    /// <summary>Gets whether the graphical edition of Mars Conquest runs.</summary>
    internal virtual bool RunsMarsConquest => false;

    /// <summary>Gets whether a portable game's code and tables exceed the machine.</summary>
    internal virtual bool LeavesOut(string gameId) => false;

    /// <summary>The text-mode profiles petwin forms run on, for a module that is not a <see cref="SmallComputer"/>.</summary>
    internal virtual Func<TargetProfile, bool>? SupportsPetwin => null;

    /// <summary>The VICE options of a profile that needs expansion hardware; such a machine also starts cartridges.</summary>
    internal virtual Func<string, IReadOnlyList<string>>? ViceHardwareArguments => null;

    internal virtual ClassicGameArt? ClassicArt => PortableGame?.Art;

    internal virtual BasicTargetSupport? BasicTarget => null;

    internal virtual CodeAssistTraits CodeAssist => new();

    internal virtual DiskSupport? Disk => null;

    /// <summary>Plans the build of a module that needs more than <see cref="BuildPlanner"/> is given.</summary>
    internal virtual Func<SourceBuildPlan.BuildRequest, SourceBuildPlan.BuildActions, string>? PlanProgram => null;

    internal virtual CharsetTraits? Charset => null;

    internal virtual LinkSupport? Link => null;

    /// <summary>Which portable games fit the hardware, for a module that does not use <see cref="PortableGame"/>.</summary>
    internal virtual Func<string, string?, bool>? GameFit => null;

    /// <summary>A text-game backend the module shares with another platform.</summary>
    internal virtual string? SharedTextBackendFile => null;

    /// <summary>Gets whether a project with only a <c>main.c</c> is a program written in C.</summary>
    internal virtual bool HasPlainSourceProjects => false;

    /// <summary>Keeps the module's place in the platforms with example games; null when it has none.</summary>
    internal virtual string? ExampleGamesListedBefore => null;

    /// <summary>Gets whether the editors shown depend on the selected hardware profile.</summary>
    public virtual bool EditorsDependOnProfile => false;

    /// <summary>Gets whether the IDE's editor self tests include the module.</summary>
    public virtual bool SelfTestsEditors => false;

    /// <summary>Gets whether the IDE's sound self test loads an imported tune for the module.</summary>
    public virtual bool PlaysImportedTunes => false;

    /// <summary>Gets whether an exported disk is a data disk that needs the user's own system.</summary>
    public virtual bool DiskNeedsUserSystem => false;


    internal virtual ApplicationExamples? Examples => null;

    /// <summary>The module's VICE program, whose runner is listed before the runner it names.</summary>
    internal virtual (ViceMachine Value, string? Before)? Vice => null;

    /// <summary>Gets a screenshot of the module whose file name does not follow the usual pattern.</summary>
    public virtual string? Screenshot(string templateSlug) => null;

    /// <summary>Gets the project the IDE smoke test creates and builds for the module, when it has one of its own.</summary>
    public virtual (string ProfileId, string TemplateId, string File)? SmokeSample => null;

    /// <summary>Gets how to run the module's exported disk, or null when the general text fits.</summary>
    public virtual string? RunInstructions => Disk?.RunInstructions;

    /// <summary>Gets how to run the exported files, when that depends on which files there are.</summary>
    public virtual string? RunInstructionsFor(IReadOnlyList<string> files) => RunInstructions;

    /// <summary>Gets a screenshot to use when none follows the usual pattern.</summary>
    public virtual string? FallbackScreenshot(string templateSlug) => null;

    /// <summary>Gets the prefix of the platform's screenshot file names.</summary>
    public virtual string ImagePrefix => Id;

    /// <summary>Gets another prefix some of the platform's screenshots use, or null.</summary>
    public virtual string? SecondImagePrefix => null;

    /// <summary>The modules whose code assistance has a trait.</summary>
    internal static IEnumerable<string> ModuleIds(Func<CodeAssistTraits, bool> has) =>
        Registered.Where(platform => has(platform.CodeAssist)).Select(platform => platform.Id);

    // Null while the catalog is being built: the modules are made before it exists.
    internal static SourceRetroPlatform? ForBackend(string backend) => Registered.FirstOrDefault(platform =>
        platform.GraphicsBackendFile == backend || platform.TextBackendFile == backend);

    /// <summary>The module that shares the text backend and has the hardware profile.</summary>
    internal static SourceRetroPlatform? ForSharedBackend(string backend, string? hardwareId) => Registered.FirstOrDefault(platform =>
        platform.SharedTextBackendFile == backend && platform.TargetProfiles.Any(profile => profile.Id == hardwareId));

    internal virtual IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions => [];

    internal virtual string? ToolDefinitionsBefore => null;

    protected virtual void AddProgramRuntime(Dictionary<string, string> files) { }

    /// <summary>Adds the runtime files one edition of a template needs.</summary>
    protected virtual void AddEditionRuntime(Dictionary<string, string> files, string templateId, TargetProfile profile) { }

    protected virtual bool OffersTemplate(string templateId) => PortableGame?.Offers(templateId) ?? true;

    protected virtual IReadOnlyDictionary<string, string>? CreatePlatformSources(
        string templateId, string projectName, TargetProfile profile) => null;

    protected virtual IReadOnlyList<string>? RefreshPlatformSources(StudioProject project, string projectDirectory) => null;

    /// <summary>
    /// Rewrites, after a save in the IDE, what a module with an exporter of its own compiles from the editor documents.
    /// False when the module has no such exporter: the shared ones run.
    /// </summary>
    internal virtual bool RefreshSavedSources(string projectDirectory, string sourceFolder) => false;

    public IReadOnlyList<RetroSoftwareType> GetSoftwareTypes(RetroHardwareSpec hardware)
    {
        var types = _meta.GetSoftwareTypes(hardware);
        // The games are appended by the described platform, not listed in it: a platform whose own list holds only
        // programs must still offer the Game type.
        return !types.Contains(RetroSoftwareType.Game) && PortableGameTemplate.GraphicsTemplatesFor(Id, hardware.Id).Count > 0
            ? [.. types, RetroSoftwareType.Game]
            : types;
    }

    public IReadOnlyList<RetroProjectTemplate> GetTemplates(
        RetroPlatformVersion version, RetroHardwareSpec hardware, RetroSoftwareType softwareType)
    {
        var templates = _meta.GetTemplates(version, hardware, softwareType)
            .Where(template => _form?.OffersTemplate(template.Id, hardware.Id) ?? true)
            .Where(template => RetroMachines.Offers(Id, hardware.Id, template.Id))
            .Where(template => template.Id != AtariStPanels.TemplateId || AtariStPanels.Offers(hardware.Id))
            .Where(template => OffersTemplate(template.Id))
            // The MOD tracker draws its own 640-wide hires screen: offered for the two machines, not for single display modes.
            .Where(template => template.Id != Sound.ModTrackerProject.TemplateId || hardware.Id is "amiga-500" or "amiga-1200")
            // The Atari, Spectrum and VIC-20 offer only the games that work on the selected machine.
            .Where(template => !ClassicComputers.Includes(Id) || template.SoftwareType != RetroSoftwareType.Game ||
                ClassicComputers.Offers(Id, template.Id, hardware.Id))
            .Concat(WordProcessorTemplate.For(Id, hardware, softwareType))
            .Concat(AmigaWorkbench.IsWorkbench(hardware.Id) ? [] : Basic.BasicTemplates.For(Id, hardware.Id, softwareType))
            .Where(template => !AmigaWorkbench.IsWorkbench(hardware.Id) || AmigaWorkbench.Offers(template.Id))
            .Where(template => !AmigaWorkbench.IsHires(hardware.Id) || AmigaWorkbench.OffersHires(template.Id))
            .Where(template => template.Id != SplitScreenProject.TemplateId || SplitScreenProject.Offers(hardware.Id)).ToArray();
        if (softwareType == RetroSoftwareType.Game && FordProjectAssets.Offers(Id, hardware.Id))
            templates = [.. templates, PortableGameTemplate.Ford];
        if (softwareType == RetroSoftwareType.Desktop && ((SpreadsheetApp.AppliesTo(Id) && (Id != Msx.Id || Msx.IsDisk(hardware.Id))) || RetroMachines.Spreadsheet(Id, hardware.Id)))
        {
            templates = [.. templates, SpreadsheetApp.Template(Id)];
        }

        if (softwareType == RetroSoftwareType.Desktop && AmigaWorkbench.IsWorkbench(hardware.Id))
        {
            templates = [.. templates, .. AmigaWorkbench.WindowTemplates];
        }

        // Desktop-window editions (GEM, Wimp) of the games and applications offered above.
        templates = [.. templates, .. DesktopEditions.Variants(Id, hardware.Id, templates, softwareType)];

        if (softwareType == RetroSoftwareType.Desktop)
        {
            templates = [.. templates, .. LvglForms.Templates(Id, hardware.Id)];
        }

        if (DualScreenEditions.IsDual(hardware.Id))
        {
            // The dual screen profiles offer the programs that have a dual screen edition and nothing else.
            return templates.Where(template => DualScreenEditions.Offers(template.Id)).ToArray();
        }

        if (softwareType == RetroSoftwareType.Game && hardware.Id is PlatformFamily.UltimateU64 or PlatformFamily.UltimateElite2 &&
            templates.Any(template => template.Id == PortableGameTemplate.MarsId + PortableGameTemplate.GraphicsSuffix))
        {
            templates = [.. templates, MarsProjectAssets.LargeTemplate];
        }

        if (softwareType == RetroSoftwareType.Desktop)
        {
            // The music program and the RetroLink agent of the RISC OS desktop.
            templates = [.. templates, .. RiscOsWimpApps.Templates(Id)];
        }

        if (HiResEditions.IsHiResRiscOs(hardware.Id))
        {
            // Games with native art, and the two applications as tasks of the (high-resolution) Wimp desktop.
            return templates.Where(template => softwareType == RetroSoftwareType.Game
                ? !DesktopEditions.IsWindowed(template.Id) && HiResEditions.OffersGame(template.Id)
                : DesktopEditions.IsWindowed(template.Id)).ToArray();
        }

        var links = LinkEditions.Variants(Id, hardware.Id, templates).ToArray();
        templates = [.. templates, .. CppEditions.Variants(Id, hardware.Id, [.. templates, .. links]), .. links];

        return _lvgl && softwareType == RetroSoftwareType.Desktop && !AmigaWorkbench.IsHires(hardware.Id)
            ? [.. templates, new RetroProjectTemplate(
                AmigaLvglForm.TemplateId, "LVGL form",
                AmigaWorkbench.IsWorkbench(hardware.Id)
                    ? "An LVGL form designed with the widget toolbar, in a Workbench window."
                    : "An LVGL window designed with the widget toolbar (OCS/ECS 32 colours, AGA 256 colours).",
                RetroSoftwareType.Desktop),
                // The full-screen driver needs Kickstart 2.0, which the Amiga 500 profile does not boot.
                .. hardware.Id == "amiga-500" ? [] : LvglExamples.Templates()]
            : templates;
    }

    public DesignerWidgetRegistry CreateWidgetRegistry() =>
        _lvgl ? AmigaLvglForm.CreateRegistry() : _form?.CreateRegistry() ?? new([]);

    public DesignerNonVisualComponentRegistry CreateComponentRegistry() => new([]);

    public TemplateOutput CreateProject(string templateId, string projectName, TargetProfile profile)
    {
        ArgumentNullException.ThrowIfNull(profile);
        if (CppEditions.Handles(templateId))
        {
            var game = CreateProject(CppEditions.BaseTemplate(templateId), projectName, profile);
            return game with { SourceFiles = CppEditions.Apply(game.SourceFiles, templateId, Id) };
        }

        if (LinkEditions.Handles(templateId))
        {
            var game = CreateProject(LinkEditions.BaseTemplate(templateId), projectName, profile);
            return game with { SourceFiles = LinkEditions.Apply(game.SourceFiles, templateId) };
        }

        var large = templateId == MarsProjectAssets.LargeTemplateId;
        var output = CreateEdition(large ? PortableGameTemplate.MarsId + PortableGameTemplate.GraphicsSuffix : templateId, projectName, profile);
        if (large)
        {
            var edition = output.SourceFiles.ToDictionary(file => file.Key, file => file.Value);
            MarsProjectAssets.MakeLarge(edition);
            return output with { SourceFiles = edition };
        }

        if (!DualScreenEditions.IsDual(profile.Id))
        {
            return output;
        }

        // The wizard only offers the templates with a dual screen edition; any other builds as on the plain C128.
        if (!DualScreenEditions.Offers(templateId))
        {
            return output;
        }

        var files = output.SourceFiles.ToDictionary(file => file.Key, file => file.Value);
        DualScreenEditions.Add(files, templateId, profile.Id);
        return output with { SourceFiles = files };
    }

    private TemplateOutput CreateEdition(string templateId, string projectName, TargetProfile profile)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectName);
        ArgumentNullException.ThrowIfNull(profile);
        if (profile.PlatformId != Id)
        {
            throw new ArgumentException($"Profile '{profile.Id}' does not belong to platform '{Id}'.", nameof(profile));
        }

        if (CreateSpecialEdition(templateId, projectName, profile) is { } special)
        {
            return special;
        }

        var form = new MacFormProperties
        {
            ShowTitleBar = false,
            CenterOnScreen = true,
            Movable = false,
            Resizable = false,
            HasCloseBox = false,
            HasZoomBox = false,
            Width = profile.ScreenWidth,
            Height = profile.ScreenHeight,
        };
        if (CreateStarterEdition(templateId, projectName, profile, form) is { } starter)
        {
            return starter;
        }

        var controls = _form?.CreateTemplateControls(templateId, profile) ?? [];
        if (_lvgl && (templateId == AmigaLvglForm.TemplateId || LvglExamples.Handles(templateId)))
        {
            // The form is generated into src/form.c and the runtime supplies main(): no main.c.
            var registry = AmigaLvglForm.CreateRegistry();
            var formProject = new StudioProject(
                projectName, profile.Id, projectName,
                (LvglExamples.Handles(templateId) ? LvglExamples.Controls(templateId, registry) : AmigaLvglForm.CreateSampleControls(registry)).ToList(),
                "MainForm", null, form, null, Id);
            var formFiles = AmigaWorkbench.IsWorkbench(profile.Id)
                ? AmigaWorkbench.Library().ToDictionary(file => file.Name, file => file.Content)
                : new Dictionary<string, string>();
            if (LvglExamples.Handles(templateId)) formFiles[LvglExamples.SourceFile] = LvglExamples.Source(templateId);
            return new TemplateOutput(formProject, formFiles);
        }

        var project = new StudioProject(
            projectName, profile.Id, projectName, controls,
            templateId == GfxWinForm.TemplateId ? GfxWinForm.FormTypeName : "MainForm", null, form, null, Id);
        var gameBackend = PortableGameTemplate.IsGraphics(templateId)
            ? PortableGameTemplate.GraphicsBackend(Id)
            : ProjectTextBackendFile ?? Id switch
            {
                "cpm-z80" => "retro_game_cpm.c",
                "amiga" => "retro_game_amiga.c",
                "atari-st" => "retro_game_atarist.c",
                "zx-spectrum" => "retro_game_spectrum.c",
                AcornComputers.ArchimedesId or AcornComputers.RiscPcId => "retro_game_riscos.c",
                Msx.Id => "retro_game_msx.c",
                _ => RetroMachines.Find(Id)?.TextBackend,
            };
        var sourceFiles = PortableGameTemplate.IsGame(templateId) && gameBackend is not null
            ? PortableGameTemplate.ReadSourceFiles(gameBackend, templateId, profile.Id)
            : new Dictionary<string, string>(_form?.CreateTemplateFiles(templateId) ?? new Dictionary<string, string>())
            {
                ["main.c"] = _mainSource(templateId, projectName),
            };
        AddRuntimeFiles(sourceFiles, templateId, profile);

        return new TemplateOutput(project, sourceFiles);
    }

    private void AddRuntimeFiles(Dictionary<string, string> sourceFiles, string templateId, TargetProfile profile)
    {
        if (AmigaWorkbench.IsWorkbench(profile.Id))
        {
            AmigaWorkbench.ConvertGame(sourceFiles, profile.Id, templateId);
        }

        if (Id == Msx.Id && !PortableGameTemplate.IsGame(templateId))
        {
            foreach (var (fileName, content) in PortableGameTemplate.MsxTextRuntime())
            {
                sourceFiles[fileName] = content;
            }
        }

        if (Id == RetroMachines.SorcererId && !PortableGameTemplate.IsGame(templateId))
        {
            foreach (var (fileName, content) in PortableGameTemplate.Resources("sorcerer_screen.h"))
            {
                sourceFiles[fileName] = content;
            }

            RetroMachines.AddSorcererGlyphs(sourceFiles);
        }

        if (!PortableGameTemplate.IsGame(templateId))
        {
            AddProgramRuntime(sourceFiles);
        }

        AddEditionRuntime(sourceFiles, templateId, profile);

        if (HiResEditions.IsHiResRiscOs(profile.Id) && PortableGameTemplate.IsGraphics(templateId))
        {
            HiResEditions.ConvertRiscOsGame(sourceFiles, templateId);
        }

        if (Id == AtariSt.Id)
        {
            AtariSt.AddRuntime(sourceFiles, templateId);
        }

        if (AcornComputers.Includes(Id) && !PortableGameTemplate.IsGame(templateId))
        {
            foreach (var (fileName, content) in AcornComputers.RuntimeFiles(wimp: templateId == AcornComputers.HelloWindowTemplateId))
            {
                sourceFiles[fileName] = content;
            }
        }

        foreach (var (fileName, content) in RetroMachines.Runtime(Id))
        {
            sourceFiles[fileName] = content;
        }
    }

    private TemplateOutput? CreateSpecialEdition(string templateId, string projectName, TargetProfile profile)
    {
        if (LvglForms.Includes(Id) && LvglForms.Handles(templateId))
        {
            if (!LvglForms.Supports(Id, profile.Id))
            {
                throw new NotSupportedException($"'{profile.DisplayName}' has too little memory for LVGL.");
            }

            return LvglForms.CreateProject(Id, templateId, projectName, profile);
        }

        if (RiscOsWimpApps.Handles(templateId) && AcornComputers.Includes(Id))
        {
            var window = new MacFormProperties { Width = profile.ScreenWidth, Height = profile.ScreenHeight, ShowTitleBar = !profile.IsFullScreen };
            return new TemplateOutput(
                new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, window, null, Id),
                RiscOsWimpApps.SourceFiles(Id, templateId));
        }

        if (DesktopEditions.Supports(Id) && DesktopEditions.IsWindowed(templateId))
        {
            return DesktopEditions.Create(this, templateId, projectName, profile);
        }

        if (templateId == AtariStPanels.TemplateId && AtariStPanels.Offers(profile.Id))
        {
            return AtariStPanels.CreateProject(projectName, profile);
        }

        if (Basic.BasicTemplates.Handles(templateId))
        {
            return Basic.BasicTemplates.Create(Id, templateId, projectName, profile);
        }

        if (WordProcessorTemplate.Handles(templateId))
        {
            return WordProcessorTemplate.Create(Id, templateId, projectName, profile);
        }

        return null;
    }

    private TemplateOutput? CreateStarterEdition(
        string templateId, string projectName, TargetProfile profile, MacFormProperties form)
    {
        if (SpreadsheetApp.IsSpreadsheet(templateId))
        {
            var sheet = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, Id);
            var sheetFiles = SpreadsheetApp.SourceFiles(Id, profile);
            foreach (var (fileName, content) in RetroMachines.Runtime(Id))
            {
                sheetFiles[fileName] = content;
            }

            return new TemplateOutput(sheet, sheetFiles);
        }

        if (Sound.SidTrackerProject.Supports(Id) && templateId == Sound.SidTrackerProject.TemplateId)
        {
            // A sound project: the tracker and its player only. The song data is generated with the other sources.
            var tracker = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, Id);
            return new TemplateOutput(tracker, Sound.SidTrackerProject.SourceFiles());
        }

        if (Sound.ModTrackerProject.Supports(Id) && templateId == Sound.ModTrackerProject.TemplateId)
        {
            var player = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, Id);
            return new TemplateOutput(player, Sound.ModTrackerProject.SourceFiles());
        }

        if (CreatePlatformSources(templateId, projectName, profile) is { } platformSources)
        {
            var platformProject = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, Id);
            return new TemplateOutput(platformProject, platformSources);
        }

        if (AmigaWorkbench.IsWorkbench(profile.Id) && AmigaWorkbench.IsWindowTemplate(templateId))
        {
            var window = new StudioProject(projectName, profile.Id, projectName, [], "MainForm", null, form, null, Id);
            return new TemplateOutput(window, AmigaWorkbench.WindowSources(templateId, profile.Id));
        }

        return null;
    }

    /// <summary>Source projects have no generated code; only a missing <c>main.c</c> is created.</summary>
    public IReadOnlyList<string> WriteGeneratedSources(StudioProject project, string projectDirectory)
    {
        ArgumentNullException.ThrowIfNull(project);
        var directory = Path.Combine(projectDirectory, SourceFolderName);
        Directory.CreateDirectory(directory);
        if (project.Language == StudioProject.BasicLanguage)
        {
            // The BASIC sources are the user's; the C they become is made in build/ when the project is built.
            return [];
        }

        if (LvglForms.Includes(Id) && project.FormTypeName == MacLvglForm.FormTypeName)
        {
            var target = TargetProfiles.FirstOrDefault(item => item.Id == project.TargetProfileId) ?? TargetProfiles[0];
            return LvglForms.WriteSources(project, target, directory);
        }

        if (_lvgl && project.Controls.Count > 0)
        {
            var lvglProfile = TargetProfiles.FirstOrDefault(item => item.Id == project.TargetProfileId) ?? TargetProfiles[0];
            var lvglForm = AmigaLvglForm.GenerateForm(lvglProfile, project.Controls.ToArray(), CreateWidgetRegistry());
            return MacProjectSourceWriter.WriteIfChanged(Path.Combine(directory, "form.c"), lvglForm) ? ["form.c"] : [];
        }

        if (RefreshPlatformSources(project, projectDirectory) is { } generated)
        {
            return generated;
        }

        var written = new List<string>(WorkshopGameAssets.Refresh(projectDirectory, SourceFolderName, RetroMachines.Includes(Id) ? "cpm-z80" : PlatformFamily.Base(Id)));
        written.AddRange(Sound.SidTrackerProject.Refresh(projectDirectory, SourceFolderName, Id));
        written.AddRange(Sound.ModTrackerProject.Refresh(projectDirectory, SourceFolderName, Id));
        written.AddRange(RiscOsWimpApps.Refresh(projectDirectory, SourceFolderName));
        if (Id == AtariSt.Id)
        {
            written.AddRange(Sound.AtariStPanelsMusic.Refresh(projectDirectory, SourceFolderName));
        }

        written.AddRange(MarsProjectAssets.Refresh(projectDirectory, SourceFolderName));
        written.AddRange(CraterProjectAssets.Refresh(projectDirectory, SourceFolderName));
        written.AddRange(FordProjectAssets.Refresh(projectDirectory, SourceFolderName, Id));
        written.AddRange(SplitScreenProject.Refresh(projectDirectory, SourceFolderName));
        if (RetroMachines.Find(Id) is { } machine)
        {
            written.AddRange(RetroMachineAssets.Refresh(projectDirectory, SourceFolderName, machine));
        }

        written.AddRange(MonoGameArt.Refresh(projectDirectory, SourceFolderName));
        written.AddRange(MonoGameArt.RefreshHires(projectDirectory, SourceFolderName));
        written.AddRange(LevelProjectAssets.Refresh(projectDirectory, SourceFolderName, PlatformFamily.Base(Id)));
        written.AddRange(ClassicGameAssets.Refresh(projectDirectory, SourceFolderName, Id));
        written.AddRange(FlightGameAssets.Refresh(projectDirectory, SourceFolderName, Id));
        if (_form is not null && _form.AppliesTo(project, directory) &&
            TargetProfiles.FirstOrDefault(item => item.Id == project.TargetProfileId) is { } formProfile)
        {
            written.AddRange(_form.WriteSources(project, formProfile, directory));
        }

        var main = Path.Combine(directory, "main.c");
        if (!File.Exists(Path.Combine(directory, "main.cpp")))   // a C++ program has its own
        {
            WriteMissingMain(main, project, written);
        }

        return written;
    }

    protected void WriteMissingMain(string path, StudioProject project, List<string> written)
    {
        if (!File.Exists(path))
        {
            File.WriteAllText(path, LicenseHeader.Apply(path, _mainSource("hello", project.Name)), Utf8NoBom);
            written.Add("main.c");
        }
    }

    internal static TargetProfile Profile(
        string id, string name, MacArchitecture architecture, int width, int height,
        DisplayColorMode color, int depth, string platformId) =>
        new(id, name, architecture, width, height, color, depth, TargetVerificationState.Candidate,
            graphicsBackendId: "text", isFullScreen: true)
        { PlatformId = platformId };

    /// <summary>The target profiles of every source platform (used by the profile catalog).</summary>
    public static IReadOnlyList<TargetProfile> AllProfiles => Profiles.Value;

    private static readonly Lazy<IReadOnlyList<TargetProfile>> Profiles = new(() =>
        Array.AsReadOnly(RetroPlatformCatalog.BuiltIn.InSourceProfileOrder.SelectMany(platform => platform.TargetProfiles).ToArray()));

    public static SourceRetroPlatform CreateAppleII() => AppleII.Create();

    public static SourceRetroPlatform CreateAmiga() => new(
        DescribedRetroPlatform.CreateAmiga(),
        [
            Profile("amiga-500", "Amiga 500 (OCS) — 320 × 256", MacArchitecture.M68k, 320, 256, DisplayColorMode.Color, 5, "amiga"),
            Profile("amiga-1200", "Amiga 1200 (AGA) — 320 × 256", MacArchitecture.M68k, 320, 256, DisplayColorMode.Color, 8, "amiga"),
            Profile(AmigaWorkbench.A500, "Amiga 500 (OCS) — Workbench window", MacArchitecture.M68k, 640, 256, DisplayColorMode.Color, 2, "amiga"),
            Profile(AmigaWorkbench.A1200, "Amiga 1200 (AGA) — Workbench window", MacArchitecture.M68k, 640, 256, DisplayColorMode.Color, 8, "amiga"),
            Profile(AmigaWorkbench.A1200Hires, "Amiga 1200 (AGA) — Workbench window, high resolution", MacArchitecture.M68k, 640, 512, DisplayColorMode.Color, 8, "amiga"),
            .. AmigaGraphics.CreateTargetProfiles(),
        ],
        SourceTemplates.Amiga,
        lvgl: true);

    public static SourceRetroPlatform CreateCpmZ80() => new(
        DescribedRetroPlatform.CreateCpmZ80(),
        [
            Profile("c128-cpm", "Commodore 128 (Z80, CP/M 3) — 80-column text", MacArchitecture.Z80, 640, 200, DisplayColorMode.Color, 4, "cpm-z80"),
            .. C128Graphics.CreateTargetProfiles(),
        ],
        SourceTemplates.Cpm);
}
