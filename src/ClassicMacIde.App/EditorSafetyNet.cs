using System.Globalization;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Input;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.App;

/// <summary>
/// Smoke-test safety net for the asset editors: opens a committed sample of every asset type, saves without editing,
/// makes one edit, exports, and compares what happened with the records under <c>tests/fixtures/editors</c>.
/// The editors are driven through their own buttons, so the check still holds when an editor moves to its own class.
/// <c>CMS_UPDATE_EDITOR_RECORDS=1</c> rewrites the records (and creates missing sample assets).
/// </summary>
internal static partial class EditorSafetyNet
{
    private const string UpdateVariable = "CMS_UPDATE_EDITOR_RECORDS";
    private const string Records = "tests/fixtures/editors";

    /// <param name="Name">The record folder.</param>
    /// <param name="File">The asset file; assets go in their workspace folder, flow.graph.json beside the project.</param>
    /// <param name="Edit">The button that makes one edit (its text or accessible name), or null.</param>
    /// <param name="Export">The button that exports C, or null when the editor has none.</param>
    /// <param name="Save">The editor's own save button, for assets the workspace save does not track.</param>
    private sealed record Case(string Name, string Platform, string Profile, string File, string Editor,
        string? Edit, string? Export, Func<string> Sample, string? Save = null)
    {
        /// <summary>A second asset the editor reads (the tech tree's statistics).</summary>
        public (string File, Func<string> Sample)? Needs { get; init; }

        /// <summary>The project has no file for this editor yet: the edit must create one.</summary>
        public bool NoFile { get; init; }

        /// <summary>A source file the project has, which an export looks for.</summary>
        public string? SourceFile { get; init; }

        /// <summary>An older project: the game's sources are in generated/ instead of src/.</summary>
        public bool LegacySources { get; init; }
    }

    private static Case Dos(string name, string file, string editor, string? edit, string? export, Func<string> sample, string? save = null) =>
        new(name, "dos-x86", "dos-80386-vga", file, editor, edit, export, sample, save);

    private static Case C64(string name, string file, string editor, string? edit, string? export, Func<string> sample) =>
        new(name, "c64", "c128-native-40", file, editor, edit, export, sample);

    private static IReadOnlyList<Case> Cases =>
    [
        Dos("rules", "puzzle1.cmrules", EditorIds.Rules, "Add level", "Export C", () => RulesPack.SampleSokoban().ToJson()),
        Dos("scene", "adventure1.cmscene", EditorIds.Scene, "New scene", "Export C", () => SceneDocument.Sample().ToJson()),
        Dos("track", "track1.cmtrack", EditorIds.Track, "Straight", "Export C", () => TrackDocument.Sample().ToJson())
            with { SourceFile = "race_engine.h" },
        C64("charset", "font1.cmchars", EditorIds.Charset, "Invert", "Export C", () => CharsetDocument.Sample("c64").ToJson()),
        Dos("entities", "level1.cments", EditorIds.Entities, "New path", "Export C", () => EntityDocument.SampleShmup().ToJson()),
        Dos("terrain", "landscape.cmterrain", EditorIds.Terrain, "New", "Export C", () => TerrainDocument.Create(64, 40).ToJson()),
        C64("split", "screen.cmsplit", EditorIds.Split, "New", "Export C", () => new SplitScreenDocument { SplitRow = 12 }.ToJson()),
        C64("manual", "manual.cmmanual", EditorIds.Manual, "Add page", null, ManualSample),
        Dos("data", "stats.cmdata", EditorIds.Data, "Add row", "Export C", () => DataSet.CreateSample().ToJson()),
        Dos("animation", "fighter.cmanim", EditorIds.Animation, "+ state", "Export C", () => AnimationSamples.Fighter().ToJson()),
        Dos("hex", "watershed.cmhex", EditorIds.Hex, "Add scenario", "Export C", HexSample, "Save"),
        Dos("config", "options.cmcfg", EditorIds.Config, "Joystick only", "Export C", () => ConfigDocument.Sample("dos-x86").ToJson()),
        Dos("mesh", "ship.cmmesh", EditorIds.Mesh, "Mirror X", "Export C", () => MeshDocument.Sample().ToJson()),
        Dos("generator", "crypt.cmgen", EditorIds.Generator, "Next seed", "Export C", () => GeneratorDocument.Sample().ToJson()),
        Dos("tech", "mars.cmtech", EditorIds.Tech, "Add node", "Export C", TechSample, "Save") with { Needs = ("mars.cmdata", StatisticsSample) },
        Dos("unit", "mars.cmunit", EditorIds.Unit, "Add unit", null, UnitSample, "Save"),
        Dos("hex-new", "river_war.cmhex", EditorIds.Hex, "Add scenario", null, HexSample) with { NoFile = true },
        Dos("tech-new", "mars.cmtech", EditorIds.Tech, "Add node", null, TechSample) with { NoFile = true },
        Dos("unit-new", "mars.cmunit", EditorIds.Unit, "Add unit", null, UnitSample) with { NoFile = true },
        Dos("sound", "tune.cmsound", EditorIds.Sound, "Add a sound effect", "Export in the selected format for the platform",
            SoundSample),
        Dos("sound-legacy", "tune.cmsound", EditorIds.Sound, "Add a sound effect", "Export in the selected format for the platform",
            SoundSample) with { LegacySources = true },
        Dos("level", "level.cmlevel", EditorIds.Level, "New", "Export C", () => LevelDocument.Sample().ToJson()),
        Dos("sprites", "hero.cmsprites", EditorIds.Sprites, "Flip", "Export C", SpriteSample),
        C64("tiles", "board.tiles.json", EditorIds.Tiles, "Clear map", "Export C", LegacyTilesSample),
        Dos("tilemap", "room.cmmap", EditorIds.Tiles, "Clear map", null, () => SampleMap().ToJson()),
        Dos("palette", "art.cmspal", EditorIds.Palette, null, null,
            () => new PaletteDocument("dos-x86", "vga", RetroPalette.Commodore64.Colors).ToJson()),
        Dos("palette-import", "art.cmspal", EditorIds.Palette, null, null,
            () => new PaletteDocument("dos-x86", "vga", RetroPalette.Commodore64.Colors.Reverse().ToList()).ToJson())
            with { Needs = ("hero.cmsprites", SpriteSample) },
        Dos("flow", "flow.graph.json", EditorIds.Flow, "Add Room node", null, FlowSample),
    ];

    /// <summary>Runs the check; does nothing outside a checkout (an installed IDE has no records).</summary>
    public static void Run(string dataDirectory, Action<string> checkpoint)
    {
        if (RepositoryRoot() is not { } root)
        {
            return;
        }

        var update = Environment.GetEnvironmentVariable(UpdateVariable) == "1";
        var expected = Path.Combine(root, Records);
        var work = Path.Combine(dataDirectory, "editor-net");
        var actual = Path.Combine(work, "actual");
        var settings = Environment.GetEnvironmentVariable(ClassicMacIdeSettingsStore.DataDirectoryVariable);
        var culture = CultureInfo.CurrentCulture;
        Environment.SetEnvironmentVariable(ClassicMacIdeSettingsStore.DataDirectoryVariable, Path.Combine(work, "settings"));
        CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;
        try
        {
            foreach (var item in Cases)
            {
                checkpoint($"the {item.Name} editor record");
                RunCase(item, Path.Combine(work, "projects", item.Name), Path.Combine(expected, item.Name, "input"),
                    Path.Combine(actual, item.Name), update);
            }

            RunArtScripts(work, expected, actual, update, checkpoint);
            checkpoint("the editor order and dock record");
            RecordLayouts(Path.Combine(work, "projects"), Path.Combine(actual, "layout"));
            Compare(expected, actual, update);
        }
        finally
        {
            CultureInfo.CurrentCulture = culture;
            Environment.SetEnvironmentVariable(ClassicMacIdeSettingsStore.DataDirectoryVariable, settings);
        }
    }

    private static void RunCase(Case item, string folder, string input, string actual, bool update)
    {
        var project = CreateProject(folder, item.Platform, item.Profile);
        var path = AssetPath(folder, item.File);
        if (item.SourceFile is { } source)
        {
            File.WriteAllText(Path.Combine(folder, GameWorkspace.SourceFolder, source), "/* editor record */\n");
        }

        if (item.LegacySources)
        {
            Directory.Move(Path.Combine(folder, GameWorkspace.SourceFolder), Path.Combine(folder, "generated"));
        }

        if (!item.NoFile) PlaceAsset(folder, input, item.File, item.Sample, update);
        if (item.Needs is { } needed) PlaceAsset(folder, input, needed.File, needed.Sample, update);
        Directory.CreateDirectory(actual);
        var report = new StringBuilder();
        var files = Snapshot(folder);
        var window = OpenWindow(project);
        try
        {
            var flow = item.Editor == EditorIds.Flow;
            if (!flow && !item.NoFile && item.Editor != EditorIds.Hex && !window.OpenGameAssetForSmoke(path))
            {
                Fail(item, "OpenGameAsset has no editor for it.");
            }

            SmokeTest.Pump();
            if (window.StatusForSmoke.StartsWith("Could not", StringComparison.Ordinal))
            {
                Fail(item, window.StatusForSmoke);
            }

            if (!window.ShowIdeWindow(item.Editor))
            {
                Fail(item, "its editor could not be shown: " + window.StatusForSmoke);
            }

            SmokeTest.Pump();
            window.RefreshDirtyForSmoke();
            report.AppendLine("after open, tabs marked changed: " + Marked(window));
            if (item.Editor == EditorIds.Sound)
            {
                SelectEveryEntry(window, item);
                window.RefreshDirtyForSmoke();
                report.AppendLine("after selecting every pattern, instrument and effect, tabs marked changed: " + Marked(window));
            }

            var text = File.Exists(path) ? window.AssetTextForSmoke(path) : null;
            if (item.NoFile)
            {
                report.AppendLine("the project has no file for this editor");
            }
            else if (text is null)
            {
                report.AppendLine("the workspace does not track this asset");
            }
            else if (text == File.ReadAllText(path))
            {
                report.AppendLine("the editor's text of the unedited asset equals the file: yes");
            }
            else
            {
                report.AppendLine("the editor's text of the unedited asset equals the file: no (see open/)");
                Write(Path.Combine(actual, "open", item.File), Encoding.UTF8.GetBytes(text));
            }

            Save(window, item);
            files = Step(report, "unedited save", folder, files, Path.Combine(actual, "unedited-save"));
            report.AppendLine("after unedited save, tabs marked changed: " + Marked(window));

            if (item.Export is not null)
            {
                if (item.Editor == EditorIds.Sound)
                {
                    ChooseGameSoundFormat(window, item);
                }

                Click(window, item, item.Export);
                var before = files;
                files = Step(report, "export", folder, files, Path.Combine(actual, "export"));
                if (files.Count == before.Count && files.All(pair => before.TryGetValue(pair.Key, out var old) && old.AsSpan().SequenceEqual(pair.Value)))
                {
                    var messages = Controls<TextBlock>(window, item.Editor).Select(block => block.Text)
                        .Concat(Controls<TextBox>(window, item.Editor).Where(box => box.IsReadOnly).Select(box => box.Text));
                    Fail(item, $"\"{item.Export}\" wrote no file. Editor texts: {string.Join(" | ", messages.Where(m => m.Length > 3).Take(60))}");
                }
            }

            if (item.Edit is not null)
            {
                Click(window, item, item.Edit);
                report.AppendLine($"edit \"{item.Edit}\", tabs marked by the edit itself: " + Marked(window));
                window.RefreshDirtyForSmoke();
                report.AppendLine("after a refresh, tabs marked changed: " + Marked(window));
                files = Step(report, "written by the edit", folder, files, Path.Combine(actual, "edit"));
                if (item.Save is not null || item.NoFile)
                {
                    window.WriteRecoveryForSmoke();
                    report.AppendLine("asset recovery copies: " + Recovered(folder));
                }

                Save(window, item);
                files = Step(report, "written by saving the edit", folder, files, Path.Combine(actual, "saved"));
                report.AppendLine("after saving, tabs marked changed: " + Marked(window));

                // The editor's own Save button, after a second edit.
                if (item.Save is not null)
                {
                    Click(window, item, item.Edit);
                    Click(window, item, item.Save);
                    window.RefreshDirtyForSmoke();
                    files = Step(report, $"written by the editor's \"{item.Save}\" after a second edit", folder, files, Path.Combine(actual, "own-save"));
                    report.AppendLine("after that, tabs marked changed: " + Marked(window));
                }
            }
        }
        finally
        {
            window.CloseAfterSmokeTest();
            SmokeTest.Pump();
        }

        Write(Path.Combine(actual, "record.txt"), Encoding.UTF8.GetBytes(report.ToString()));
    }

    private static string AssetPath(string folder, string file) => Path.GetFullPath(file == "flow.graph.json"
        ? Path.Combine(folder, file)
        : Path.Combine(folder, GameWorkspace.AssetFolderFor(file) ?? GameWorkspace.DataFolder, file));

    /// <summary>Copies a committed sample asset into the project; an update run creates a sample that is missing.</summary>
    private static void PlaceAsset(string folder, string input, string file, Func<string> sample, bool update)
    {
        var fixture = Path.Combine(input, file);
        if (!File.Exists(fixture))
        {
            if (!update)
            {
                throw new InvalidOperationException($"Missing sample asset {fixture}.");
            }

            Directory.CreateDirectory(input);
            File.WriteAllText(fixture, sample());
        }

        var path = AssetPath(folder, file);
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.Copy(fixture, path);
    }

    /// <summary>The tab order, document panes and tool panes of one project of each kind.</summary>
    private static void RecordLayouts(string projects, string actual)
    {
        foreach (var (name, platform, profile, template, marker) in new[]
        {
            ("application", "mac", "mac-plus-68k", "counter", (string?)null),
            ("source-application", "c64", "c128-native-40", "spreadsheet", null),
            ("game", "dos-x86", "dos-80386-vga", "spreadsheet", "retro_gfx.h"),
            ("sound", "c64", "c128-native-40", "spreadsheet", SidTrackerProject.PlayerFile),
        })
        {
            var folder = Path.Combine(projects, "layout-" + name);
            var project = CreateProject(folder, platform, profile, template, marker);
            var window = OpenWindow(project);
            try
            {
                Write(Path.Combine(actual, name + ".txt"), Encoding.UTF8.GetBytes(window.DockForSmoke.DescribeForSmoke()));
            }
            finally
            {
                window.CloseAfterSmokeTest();
                SmokeTest.Pump();
            }
        }
    }

    /// <summary>A workspace without any of the template's assets; <paramref name="marker"/> decides the project kind.</summary>
    private static string CreateProject(string folder, string platformId, string profileId, string template = "spreadsheet",
        string? marker = "retro_gfx.h")
    {
        var platform = DesignerPlatforms.For(platformId);
        var project = GameWorkspace.CreateProject(platform, template, platform.TargetProfiles.Single(p => p.Id == profileId),
            Path.Combine(folder, "Sample.cmideproj"));
        foreach (var file in Directory.GetFiles(folder, "*", SearchOption.AllDirectories)
                     .Where(file => GameWorkspace.IsDataFile(file) || Path.GetFileName(file) == "flow.graph.json"))
        {
            File.Delete(file);
        }

        Directory.CreateDirectory(Path.Combine(folder, "assets", "data"));
        if (marker is not null)
        {
            var path = Path.Combine(folder, GameWorkspace.SourceFolder, marker);
            if (!File.Exists(path))
            {
                File.WriteAllText(path, "/* editor record project */\n");
            }
        }

        return project;
    }

    private static MainWindow OpenWindow(string project)
    {
        var window = new MainWindow
        {
            WindowStartupLocation = WindowStartupLocation.Manual,
            Left = -32000,
            Top = -32000,
            Width = 1400,
            Height = 900,
            ShowInTaskbar = false,
        };
        window.Show();
        SmokeTest.Pump();
        if (!window.OpenProjectFromCommandLine(project))
        {
            window.CloseAfterSmokeTest();
            throw new InvalidOperationException($"Editor record: could not open {project}.");
        }

        SmokeTest.Pump();
        return window;
    }

    private static void Save(MainWindow window, Case item)
    {
        if (!window.SaveProjectForSmoke())
        {
            Fail(item, "saving failed: " + window.StatusForSmoke);
        }

        SmokeTest.Pump();
    }

    private static string Recovered(string folder)
    {
        var root = Path.Combine(folder, "build", "asset-recovery");
        return !Directory.Exists(root) ? "none" : string.Join(", ", Directory.GetFiles(root, "*", SearchOption.AllDirectories)
            .Select(path => Path.GetRelativePath(root, path).Replace('\\', '/')).Order(StringComparer.Ordinal));
    }

    private static string Marked(MainWindow window) =>
        window.DockForSmoke.MarkedIdsForSmoke() is { Count: > 0 } ids ? string.Join(", ", ids) : "none";

    private static void Click(MainWindow window, Case item, string name)
    {
        var button = Controls<ButtonBase>(window, item.Editor).FirstOrDefault(candidate =>
                candidate.Content as string == name || AutomationProperties.GetName(candidate) == name)
            ?? throw new InvalidOperationException($"Editor record {item.Name}: there is no button \"{name}\".");
        button.RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));
        // A real click ends with a mouse release, which is what marks a changed tab.
        InputManager.Current.ProcessInput(new MouseButtonEventArgs(Mouse.PrimaryDevice, Environment.TickCount, MouseButton.Left)
        {
            RoutedEvent = Mouse.MouseUpEvent,
            Source = button,
        });
        SmokeTest.Pump();
    }

    /// <summary>Selects every entry of the numbered lists, as a look around the song does.</summary>
    private static void SelectEveryEntry(MainWindow window, Case item)
    {
        var lists = Controls<Selector>(window, item.Editor)
            .Where(list => list.Items.Count > 0 && list.Items[0] is string first && first.StartsWith("00 ", StringComparison.Ordinal))
            .Distinct().ToList();
        if (lists.Count < 3) throw new InvalidOperationException("Editor record sound: the song's lists were not found.");
        foreach (var list in lists)
        {
            var selected = list.SelectedIndex;
            for (var index = 0; index < list.Items.Count; index++)
            {
                list.SelectedIndex = index;
                SmokeTest.Pump();
            }

            list.SelectedIndex = selected;
            SmokeTest.Pump();
        }
    }

    private static void ChooseGameSoundFormat(MainWindow window, Case item)
    {
        var box = Controls<ComboBox>(window, item.Editor).FirstOrDefault(candidate => candidate.Items.Contains(SoundExportFormat.GameSound))
            ?? throw new InvalidOperationException("Editor record sound: the game sound export format is not offered.");
        box.SelectedItem = SoundExportFormat.GameSound;
        SmokeTest.Pump();
    }

    /// <summary>The controls of an editor first, then those of the tool panes and the ribbon.</summary>
    private static IEnumerable<T> Controls<T>(MainWindow window, string editor) where T : DependencyObject =>
        new[] { window.DockForSmoke.ContentOf(editor) }
            .Concat(window.DockForSmoke.ToolContentsForSmoke())
            .Append(window)
            .OfType<DependencyObject>()
            .SelectMany(Tree)
            .OfType<T>();

    private static IEnumerable<DependencyObject> Tree(DependencyObject root)
    {
        yield return root;
        foreach (var child in LogicalTreeHelper.GetChildren(root).OfType<DependencyObject>())
        {
            foreach (var item in Tree(child))
            {
                yield return item;
            }
        }
    }

    /// <summary>The project's files, without what the IDE keeps about its own windows and the project file.</summary>
    private static Dictionary<string, byte[]> Snapshot(string folder) =>
        Directory.GetFiles(folder, "*", SearchOption.AllDirectories)
            .Select(path => Path.GetRelativePath(folder, path).Replace('\\', '/'))
            .Where(path => !path.StartsWith("build/", StringComparison.Ordinal) && path is not ("docking.cmlayout" or "editors.cmprefs") &&
                !path.EndsWith(".cmideproj", StringComparison.Ordinal))
            .ToDictionary(path => path, path => File.ReadAllBytes(Path.Combine(folder, path)), StringComparer.Ordinal);

    /// <summary>Records the files a step added, changed or removed.</summary>
    private static Dictionary<string, byte[]> Step(StringBuilder report, string step, string folder,
        Dictionary<string, byte[]> before, string copies)
    {
        var after = Snapshot(folder);
        var lines = new List<string>();
        foreach (var (path, bytes) in after.OrderBy(pair => pair.Key, StringComparer.Ordinal))
        {
            if (before.TryGetValue(path, out var old) && old.AsSpan().SequenceEqual(bytes)) continue;
            // The runtime libraries are copied as they are; their content belongs to their own tests.
            var runtime = Path.GetFileName(path).StartsWith("retro_", StringComparison.Ordinal);
            lines.Add($"  {(old is null ? "new" : "changed")} {path}{(runtime ? " (runtime library, content not recorded)" : "")}");
            if (!runtime) Write(Path.Combine(copies, path), bytes);
        }

        lines.AddRange(before.Keys.Except(after.Keys).Order(StringComparer.Ordinal).Select(path => "  removed " + path));
        report.AppendLine(step + ":" + (lines.Count == 0 ? " no file" : ""));
        foreach (var line in lines) report.AppendLine(line);
        return after;
    }

    private static void Write(string path, byte[] bytes)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        File.WriteAllBytes(path, bytes);
    }

    /// <summary>Every file but the sample assets must be as recorded; updating replaces the records.</summary>
    private static void Compare(string expected, string actual, bool update)
    {
        Dictionary<string, string> Files(string root) => !Directory.Exists(root) ? [] :
            Directory.GetFiles(root, "*", SearchOption.AllDirectories)
                .Select(path => (Key: Path.GetRelativePath(root, path).Replace('\\', '/'), Path: path))
                .Where(file => !file.Key.Contains("/input/", StringComparison.Ordinal))
                .ToDictionary(file => file.Key, file => file.Path, StringComparer.Ordinal);

        var recorded = Files(expected);
        var produced = Files(actual);
        if (update)
        {
            foreach (var (name, path) in recorded)
                if (!produced.ContainsKey(name)) File.Delete(path);
            foreach (var (name, path) in produced) Write(Path.Combine(expected, name), File.ReadAllBytes(path));
            return;
        }

        var differences = recorded.Keys.Union(produced.Keys).Order(StringComparer.Ordinal)
            .Where(name => !recorded.TryGetValue(name, out var left) || !produced.TryGetValue(name, out var right) ||
                !File.ReadAllBytes(left).AsSpan().SequenceEqual(File.ReadAllBytes(right)))
            .Select(name => (recorded.ContainsKey(name) ? produced.ContainsKey(name) ? "differs: " : "not produced: " : "not recorded: ") + name)
            .ToArray();
        if (differences.Length != 0)
        {
            throw new InvalidOperationException(
                $"The editors no longer behave as recorded in {expected}. Compare with {actual}; if the change is intended, " +
                $"run the smoke test with {UpdateVariable}=1 and review the diff.{Environment.NewLine}" +
                string.Join(Environment.NewLine, differences));
        }
    }

    private static string? RepositoryRoot()
    {
        for (var directory = new DirectoryInfo(AppContext.BaseDirectory); directory is not null; directory = directory.Parent)
        {
            if (File.Exists(Path.Combine(directory.FullName, "ClassicMacIde.slnx")))
            {
                return directory.FullName;
            }
        }

        return null;
    }

    private static void Fail(Case item, string problem) =>
        throw new InvalidOperationException($"Editor record {item.Name} ({item.File}): {problem}");

    private static string ManualSample()
    {
        var manual = new ManualDocument();
        manual.Pages.Add("First page\n\nSome text.\n");
        manual.Pages.Add("Second page\n\nMore text.\n");
        return manual.ToText();
    }

    private static string HexSample()
    {
        var path = Path.Combine(Path.GetTempPath(), "cms-hex-" + Guid.NewGuid().ToString("N") + HexMap.FileExtension);
        // Unlike the built-in sample the editor starts with, so that a record shows which of the two was used.
        var map = HexMapSamples.Wargame20x15();
        map.Scenarios.Add(new Scenario { Name = "From the file" });
        map.Save(path);
        try { return File.ReadAllText(path); }
        finally { File.Delete(path); }
    }

    private static string TechSample() => new TechDocument
    {
        Nodes = [new TechNode { Id = "castrum", Name = "Headquarters", Kind = "structure", AvailableIn = [1], DataRef = "structures.castrum" }],
    }.ToJson();

    private static string StatisticsSample()
    {
        var statistics = new DataSet();
        var table = new DataTable { Name = "structures" };
        table.Columns.Add(new DataColumn { Name = "id", Type = DataColumnType.String, StringLength = 16 });
        statistics.Tables.Add(table);
        table.AddRow(statistics);
        table.Rows[0][0] = "castrum";
        return statistics.ToJson();
    }

    private static string UnitSample() => new UnitDocument
    {
        SpriteSet = "hero.cmsprites",
        Units = [new UnitBlueprint { Id = "scout", Layers = [new UnitLayer { Sprite = "hero" }] }],
    }.ToJson();

    private static string SoundSample()
    {
        var song = SoundProject.CreateDefault();
        // One that is not selected on opening.
        song.Instruments.Add(new SoundInstrument { Name = "Bass" });
        return song.ToJson();
    }

    private static string SpriteSample()
    {
        var dataset = new SpriteDataset { PlatformId = "dos-x86" };
        dataset.Palette.AddRange(RetroPalette.Commodore64.Colors.Take(16));
        var frame = new IndexedBitmap(8, 8, 16);
        for (var i = 0; i < 8; i++) frame.Set(i / 2, i, 1 + i);
        var sprite = new DatasetSprite("hero", 8, 8, "indexed", 16);
        sprite.Frames.Add(frame);
        dataset.Sprites.Add(sprite);
        return dataset.ToJson();
    }

    private static TileMap SampleMap()
    {
        var map = new TileMap(8, 6);
        for (var i = 0; i < 8; i++) map.Set(i, i % 6, 1);
        return map;
    }

    private static string LegacyTilesSample()
    {
        var tiles = new TileSet(8, 8, 2, 2);
        for (var i = 0; i < 8; i++) tiles[1].Set(i, i, 1);
        var map = new TileMap(40, 25);
        for (var i = 0; i < 25; i++) map.Set(i, i, 1);
        return System.Text.Json.JsonSerializer.Serialize(
            new { Format = "C64 characters 8x8 (hires)", Tiles = tiles.ToJson(), Map = map.ToJson() });
    }

    private static string FlowSample() => new NodeGraph
    {
        Nodes = [new GraphNode("start1", "start", "Start", 40, 40, new Dictionary<string, string>())],
    }.ToJson();
}
