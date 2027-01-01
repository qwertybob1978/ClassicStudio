using System.Text.RegularExpressions;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Toolchains;
using ClassicMacIde.Core.Profiles;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// Nintendo Game Boy, built with GBDK-2020 into a cartridge ROM and run in SameBoy. The games share their rules with the
/// other platforms (the <c>*_engine.h</c> files) and have their own 20 x 18 tile presentation and native art. Their art,
/// levels, rules, tables and music are asset documents; the headers the program compiles are regenerated from them.
/// </summary>
public static class GameBoy
{
    public const string Id = "gameboy";

    /// <summary>The original Game Boy (four shades).</summary>
    public const string Dmg = "gb";

    public const string TextTemplateId = "text-screen";

    private const string Runtime = "retro_gb.h";
    private const string MazeEntities = "maze" + EntityDocument.FileExtension;

    private static readonly Regex MazeRoutesInclude = new(
        $"""^\s*#\s*include\s*(?:"{Regex.Escape(MazeRouteExporter.HeaderName)}"|<{Regex.Escape(MazeRouteExporter.HeaderName)}>)""");

    /// <summary>The Game Boy Color: its own cartridges (.gbc), colour palettes and the faster CPU clock.</summary>
    public const string Cgb = "gbc";

    public static bool IsColor(string? profileId) => profileId == Cgb;

    private sealed record Game(
        RetroProjectTemplate Template, string Stem, string Main, string[] Files, string Art);

    private static readonly Game[] Games =
    [
        new(PortableGameTemplate.DepotGraphics, "depot", "gb_depot_main.c", ["depot_engine.h", "depot.cmdata"], "depot"),
        new(PortableGameTemplate.Maze, "maze", "gb_maze_main.c", ["maze_engine.h", "retro_route.h", "maze.cmlevel", "maze2.cmlevel", "maze3.cmlevel"], "maze"),
        new(PortableGameTemplate.Ledge, "ledge", "gb_ledge_main.c", ["ledge_engine.h", "ledge.cmdata"], "ledge"),
        new(Graphics(PortableGameTemplate.Flip), "flip", "gb_flip_main.c", ["flip_engine.h", "flip.cmrules"], "flip"),
        new(Graphics(PortableGameTemplate.TwentyOne), "twentyone", "gb_twentyone_main.c",
            ["twentyone_engine.h", "table_rng.h", "twentyone.cmrules"], "twentyone"),
        new(Graphics(PortableGameTemplate.Reels), "reels", "gb_reels_main.c", ["reels_engine.h", "table_rng.h", "reels.cmdata"], "reels"),
    ];

    private static RetroProjectTemplate Graphics(RetroProjectTemplate text) =>
        PortableGameTemplate.GraphicsTemplates.First(template => template.Id == text.Id + PortableGameTemplate.GraphicsSuffix);

    /// <summary>True for a template this platform offers.</summary>
    public static bool Offers(string templateId) => templateId == TextTemplateId || Games.Any(game => game.Template.Id == templateId);

    public static SourceRetroPlatform Create()
    {
        var dmg = new RetroHardwareSpec(Dmg, "Game Boy (DMG)", "Sharp SM83 4.19 MHz", 8, "160 x 144, four shades, 40 sprites",
            new GraphicsProfile(160, 144, 2, PaletteModel.Fixed, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true, Notes: "Builds a .gb cartridge ROM with GBDK-2020 and runs in SameBoy (its own free boot ROM).");
        var cgb = new RetroHardwareSpec(Cgb, "Game Boy Color", "Sharp SM83 4.19 / 8.39 MHz", 8, "160 x 144, 32768 colours, 40 sprites",
            new GraphicsProfile(160, 144, 15, PaletteModel.Clut, HardwareSprites: true, TileWidth: 8, TileHeight: 8),
            CanBuildAndRun: true, Notes: "Builds a colour-only .gbc cartridge ROM with GBDK-2020 and runs in SameBoy.");
        var version = new RetroPlatformVersion(Id, "Cartridge (no operating system)", [dmg, cgb]);
        var meta = new DescribedRetroPlatform(
            Id, "Nintendo Game Boy",
            "Games for the Game Boy, built with GBDK-2020 into cartridge ROMs and run in SameBoy.",
            [version],
            [
                new RetroProjectTemplate(TextTemplateId, "Text screen program", "A small text program in C.", RetroSoftwareType.Desktop),
                .. Games.Select(game => game.Template),
            ],
            []);
        var profiles = version.Hardware.Select(hardware => new TargetProfile(
            hardware.Id, hardware.DisplayName, MacArchitecture.Sm83, 160, 144, IsColor(hardware.Id) ? DisplayColorMode.Color : DisplayColorMode.Grayscale, IsColor(hardware.Id) ? 15 : 2,
            TargetVerificationState.Candidate, graphicsBackendId: Id, isFullScreen: true)
        { PlatformId = Id }).ToArray();
        return new Module(meta, profiles);
    }

    private sealed class Module(DescribedRetroPlatform meta, IReadOnlyList<TargetProfile> profiles)
        : SourceRetroPlatform(meta, profiles, Main)
    {
        public override ISourceBuildPlanner BuildPlanner { get; } = new GbdkBuildPlanner();

        public override bool UsesCartridgeImage => true;

        internal override int? StaticAssetBudget => 8 * 1024;

        public override PlatformSoundProfile SoundProfile { get; } = new("Game Boy", ["gbapu"], "gbapu", ExportsGameSound: true);

        public override IReadOnlyList<SpriteEditorFormat> SpriteFormats => ArtFormats.Sprites;

        public override IReadOnlyList<TileEditorFormat> TileFormats => ArtFormats.Tiles;

        public override Func<string, IReadOnlyList<IndexedBitmap>, string> ExportTileArt => GameBoyArtExporter.TilesC;

        public override IReadOnlyList<PlatformPaletteMode> PaletteModes => ColorModes.Value;

        private static readonly Lazy<IReadOnlyList<PlatformPaletteMode>> ColorModes = new(() =>
        [
            new(Cgb, new(Cgb, "Game Boy Color", PaletteKind.CustomClut, 5, 32, 32768, false,
                    "15-bit palettes of four colours: the build groups each tile's colours into up to 7 background and 8 sprite palettes."),
                ".colors", PaletteCapabilities.ToGbcColorBytes, PaletteCapabilities.FromGbcColorBytes),
        ]);

        internal override Func<string, string, GameProfile?> GameDetector => DetectGame;

        internal override EditorLayout GetEditorLayout(string? hardwareId) =>
            EditorLayout.From(PaletteModes.Any(mode => mode.HardwareId == hardwareId)
                ? [.. GameEditors, EditorIds.Palette] : GameEditors);

        internal override PlatformEditorSet EditorSet { get; } = new(Sprites: true, Tiles: true, Flow: false);

        internal override SourceAssetOptions AssetOptions { get; } = new(EntityScreen: (new(GameBoy.Id, 160, 144), null));

        internal override string BasicUnsupportedReason =>
            "RetroBASIC has no Game Boy console yet, and the Game Boy has no keyboard.";

        internal override Func<string, string?> TemplatePreview => Preview;

        internal override IReadOnlyList<ToolDirectoryDefinition> ToolDefinitions => Tools;

        protected override bool OffersTemplate(string templateId) => Offers(templateId);

        protected override IReadOnlyDictionary<string, string> CreatePlatformSources(
            string templateId, string projectName, TargetProfile profile) =>
            templateId == TextTemplateId
                ? new Dictionary<string, string> { ["main.c"] = Main(templateId, projectName) }
                : GameFiles(templateId, profile.Id);

        internal override bool RefreshSavedSources(string projectDirectory, string sourceFolder)
        {
            Refresh(projectDirectory, sourceFolder);
            return true;
        }

        protected override IReadOnlyList<string> RefreshPlatformSources(StudioProject project, string projectDirectory)
        {
            var generated = new List<string>(Refresh(projectDirectory, SourceFolderName));
            WriteMissingMain(Path.Combine(projectDirectory, SourceFolderName, "main.c"), project, generated);
            return generated;
        }
    }

    // The shared palettes can look up module data while they initialize.
    private static class ArtFormats
    {
        internal static IReadOnlyList<SpriteEditorFormat> Sprites { get; } =
        [
            new(Id, "Game Boy tile 8x8 (4 shades)", 8, 8, 4, RetroPalette.GameBoy),
            new(Id, "Game Boy 16x16 (four tiles)", 16, 16, 4, RetroPalette.GameBoy),
        ];

        internal static IReadOnlyList<TileEditorFormat> Tiles { get; } =
        [
            new(Id, "Game Boy tiles 8x8 (4 shades)", 8, 8, 4, 20, 18, RetroPalette.GameBoy),
        ];
    }

    private static readonly string[] GameEditors =
        [EditorIds.Sprites, EditorIds.Tiles, EditorIds.Data, EditorIds.Rules, EditorIds.Level, EditorIds.Entities, EditorIds.Sound];

    private static GameProfile? DetectGame(string projectDirectory, string sourceFolder) =>
        CompiledEditors(projectDirectory, sourceFolder) is { } editors ? new(Id, "Game Boy game", editors) : null;

    private static string? Preview(string slug) => TemplatePreviews.HasGameCapture(slug)
        ? $"platforms/{Id}-{slug}-{(slug == "lucky-reels" ? "title" : "play")}.png"
        : null;

    internal const string EmulatorId = "sameboy";
    internal const string EmulatorName = "SameBoy";
    internal const string EmulatorEnvironment = "SAMEBOY";
    internal const string EmulatorExecutable = "sameboy.exe";

    internal static string EmulatorModel(string? profileId) => IsColor(profileId) ? "cgb" : "dmg";

    private static IReadOnlyList<ToolDirectoryDefinition> Tools =>
    [
        ToolDirectoryCatalog.Dir("gbdk", "GBDK-2020", "Game Boy", "Folder with bin\\lcc.exe (the Game Boy compiler, assembler and linker).",
            GbdkToolchain.EnvironmentVariable,
            dir => File.Exists(Path.Combine(dir, "bin", "lcc.exe")) || File.Exists(Path.Combine(dir, "gbdk", "bin", "lcc.exe")),
            root => ToolDirectoryCatalog.NonEmpty(ToolDirectoryCatalog.Local(root, "gbdk"))),
        ToolDirectoryCatalog.Exe(EmulatorId, EmulatorName, "Game Boy",
            "Folder with sameboy.exe (the Game Boy and Game Boy Color emulator; it brings its own boot ROMs).",
            EmulatorEnvironment, [EmulatorExecutable],
            root => ToolDirectoryCatalog.NonEmpty(ToolDirectoryCatalog.Local(root, EmulatorId))),
    ];

    public static string Main(string templateId, string projectName)
    {
        var title = new string(projectName.ToUpperInvariant().Where(c => char.IsAsciiLetterOrDigit(c) || c is ' ' or '-').ToArray());
        if (title.Length > 20) title = title[..20];

        return SourceTemplate.Render("gb_text_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["TITLE"] = title,
        }, "ClassicMacIde.GameBoy.");
    }

    private static string Resource(string name)
    {
        var assembly = typeof(GameBoy).Assembly;
        using var stream = assembly.GetManifestResourceStream("ClassicMacIde.GameBoy." + name)
            ?? assembly.GetManifestResourceStream("ClassicMacIde.Games." + name)
            ?? throw new InvalidOperationException($"Missing Game Boy resource '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }

    /// <summary>The source and asset files of a new game project.</summary>
    internal static Dictionary<string, string> GameFiles(string templateId, string? profileId)
    {
        var game = Games.FirstOrDefault(item => item.Template.Id == templateId)
            ?? throw new ArgumentException($"'{templateId}' is not a Game Boy game.", nameof(templateId));
        var files = new Dictionary<string, string> { ["main.c"] = Resource(game.Main) };
        foreach (var name in (string[])[Runtime, "retro_gb.c", "retro_hgr_font.h", "retro_gfx.h", "retro_sound.h", .. game.Files])
            files[name] = Resource(name);
        files[game.Art + SpriteDataset.FileExtension] = Resource((IsColor(profileId) ? "gbc_" : "gb_") + game.Art + SpriteDataset.FileExtension);
        var sound = GameSoundLibrary.Create(PortableGameTemplate.BaseId(templateId), Id);
        files[game.Stem + ".cmsound"] = sound.ToJson();
        if (game.Stem == "maze") files[MazeEntities] = GameStarterAssets.For(templateId)[MazeEntities];
        foreach (var (name, content) in Generate(name => files.GetValueOrDefault(name), files.Keys, exportRoutes: game.Stem == "maze"))
            files[name] = content;
        return files;
    }

    /// <summary>The headers a project compiles, made from its asset documents.</summary>
    private static IEnumerable<(string Name, string Content)> Generate(Func<string, string?> read, IEnumerable<string> assets, bool exportRoutes)
    {
        foreach (var asset in assets.ToArray())
        {
            var stem = Path.GetFileNameWithoutExtension(asset);
            if (read(asset) is not { } text) continue;
            switch (Path.GetExtension(asset))
            {
                case ".cmsprites":
                    var (header, source) = GameBoyArtExporter.Export(SpriteDataset.FromJson(text));
                    yield return ("gb_art.h", header);
                    yield return ("gb_art.c", source);
                    break;
                case ".cmdata" when stem == "depot":
                    yield return ("depot_data.h", DepotLevelPack.Export(DataSet.FromJson(text)));
                    break;
                case ".cmdata":
                    yield return (stem + "_data.h", DataTableExporters.ToC(DataSet.FromJson(text)));
                    break;
                case ".cmrules":
                    yield return (stem + "_rules.h", RulesPack.FromJson(text).ToC("mac"));
                    break;
                case ".cmlevel":
                    yield return (stem + "_level.h", LevelProjectAssets.MazeLevelHeader(LevelDocument.FromJson(text), Id));
                    break;
                case ".cmsound":
                    yield return (GameSoundExporter.FileName, GameSoundExporter.Header(SoundProject.FromJson(text)));
                    break;
            }
        }

        if (exportRoutes && read("maze.cmlevel") is { } firstMaze)
        {
            var mazes = new[] { firstMaze, read("maze2.cmlevel") ?? firstMaze, read("maze3.cmlevel") ?? firstMaze };
            var entities = read(MazeEntities) is { } json ? EntityDocument.FromJson(json) : null;
            yield return (MazeRouteExporter.HeaderName, MazeRouteExporter.ToHeader(entities,
                mazes.Select(LevelDocument.FromJson).ToArray()));
        }
    }

    /// <summary>The asset documents a game project of this platform compiles, by file name.</summary>
    private static IReadOnlyList<string> AssetNames(string projectDirectory, string sourceFolder)
    {
        if (!File.Exists(Path.Combine(projectDirectory, sourceFolder, Runtime))) return [];
        return
        [
            .. Games.SelectMany(game => new[] { game.Art + SpriteDataset.FileExtension, game.Stem + ".cmsound" }
                    .Concat(game.Files.Where(file => Path.GetExtension(file) is ".cmdata" or ".cmrules" or ".cmlevel")))
                .Distinct()
                .Where(name => GameWorkspace.FindData(projectDirectory, sourceFolder, name) is not null),
        ];
    }

    private static bool EngineUsesMazeRoutes(string sourceDirectory)
    {
        var engine = Path.Combine(sourceDirectory, "maze_engine.h");
        return File.Exists(engine) && File.ReadLines(engine).Any(line => MazeRoutesInclude.IsMatch(line));
    }

    /// <summary>Rewrites the generated headers of a game project from its assets; returns the changed files.</summary>
    internal static IReadOnlyList<string> Refresh(string projectDirectory, string sourceFolder)
    {
        var names = AssetNames(projectDirectory, sourceFolder);
        if (names.Count == 0) return [];

        var source = Path.Combine(projectDirectory, sourceFolder);
        var routes = Path.Combine(source, MazeRouteExporter.HeaderName);
        string? Read(string name) => GameWorkspace.FindData(projectDirectory, sourceFolder, name) is { } path ? File.ReadAllText(path) : null;
        var exportRoutes = EngineUsesMazeRoutes(source) &&
            (!File.Exists(routes) || File.ReadLines(routes).Take(12).Contains(MazeRouteExporter.GeneratedComment, StringComparer.Ordinal));
        return Generate(Read, names, exportRoutes).ToArray()
            .Where(file => MacProjectSourceWriter.WriteIfChanged(Path.Combine(source, file.Name), file.Content))
            .Select(file => file.Name).ToArray();
    }

    /// <summary>
    /// The editors of a Game Boy game workspace: one for each document that reaches the program. Null for any other project.
    /// </summary>
    public static IReadOnlyList<string>? CompiledEditors(string projectDirectory, string sourceFolder)
    {
        var names = AssetNames(projectDirectory, sourceFolder);
        if (names.Count == 0) return null;
        bool Any(string extension) => names.Any(name => Path.GetExtension(name) == extension);
        var editors = new List<string>();
        if (Any(SpriteDataset.FileExtension))
        {
            editors.Add(EditorIds.Sprites);
            editors.Add(EditorIds.Palette); // shown for Game Boy Color only (EditorLayouts.Capabilities)
        }
        if (Any(".cmdata")) editors.Add(EditorIds.Data);
        if (Any(".cmrules")) editors.Add(EditorIds.Rules);
        if (Any(".cmlevel")) editors.Add(EditorIds.Level);
        if (names.Contains("maze.cmlevel") && EngineUsesMazeRoutes(Path.Combine(projectDirectory, sourceFolder)) &&
            GameWorkspace.FindData(projectDirectory, sourceFolder, MazeEntities) is not null)
        {
            editors.Add(EditorIds.Entities);
        }
        if (Any(".cmsound")) editors.Add(EditorIds.Sound);
        return editors;
    }

    /// <summary>The cartridge header title: at most eleven capitals and digits.</summary>
    public static string CartridgeTitle(string name)
    {
        var title = new string(name.ToUpperInvariant().Where(char.IsAsciiLetterOrDigit).ToArray());
        return title.Length == 0 ? "PROGRAM" : title.Length > 11 ? title[..11] : title;
    }
}
