using System.IO;
using System.Reflection;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.App;

/// <summary>
/// Scripted records of what the art editors (Sprites, Palette, Tiles, Level) share: the datasets, maps, palette
/// mirror, art history and level references. Each one records the unsaved texts after every step.
/// </summary>
internal static partial class EditorSafetyNet
{
    private static void RunArtScripts(string work, string expected, string actual, bool update, Action<string> checkpoint)
    {
        foreach (var (name, platform, profile, script) in new (string, string, string, Action<ArtScript>)[]
        {
            ("art-datasets", "dos-x86", "dos-80386-vga", DatasetScript),
            ("art-maps", "c64", "c128-native-40", MapScript),
            ("art-palette", "dos-x86", "dos-80386-vga", script => PaletteScript(script, 16)),
            ("art-palette-other-size", "dos-x86", "dos-80386-vga", script => PaletteScript(script, 8)),
            ("art-remap", "dos-x86", "dos-80386-vga", RemapScript),
            ("art-front-tab", "dos-x86", "dos-80386-vga", FrontTabScript),
        })
        {
            checkpoint($"the {name} editor script");
            var folder = Path.Combine(work, "projects", name);
            using var run = new ArtScript(folder, CreateProject(folder, platform, profile),
                Path.Combine(expected, name, "input"), Path.Combine(actual, name), update);
            script(run);
        }
    }

    private static void DatasetScript(ArtScript script)
    {
        var hero = script.Asset("hero.cmsprites", SpriteSample);
        var villain = script.Asset("villain.cmsprites", () => SpriteSample().Replace("\"hero\"", "\"villain\""));
        script.Open();
        script.Note("open", hero, villain);
        script.Click(EditorIds.Sprites, "Flip");
        script.Note("flip hero", hero, villain);
        script.Click(EditorIds.Sprites, "Add frame");
        script.Note("add a frame to hero", hero);
        script.OpenAsset(villain);
        script.Click(EditorIds.Sprites, "Undo art");
        script.Note("switch to villain, undo: the history is empty", hero, villain);
        script.Click(EditorIds.Sprites, "Flip");
        script.Note("flip villain", villain);
        script.Click(EditorIds.Sprites, "Undo art");
        script.Note("undo", hero, villain);
        script.Click(EditorIds.Sprites, "Redo art");
        script.Note("redo", hero, villain);
        script.OpenAsset(hero);
        script.Click(EditorIds.Sprites, "Undo art");
        script.Note("back to hero, undo: the history is empty", hero, villain);
        script.Recover();
        script.Save("save");
        script.Note("saved", hero, villain);
        script.Reopen();
        script.Note("reopened", hero, villain);
    }

    private static void MapScript(ArtScript script)
    {
        var tiles = script.Asset("board.tiles.json", LegacyTilesSample);
        var first = script.Asset("a.cmmap", () => SampleMap().ToJson());
        var second = script.Asset("b.cmmap", () => new TileMap(8, 6).ToJson());
        script.Open();
        script.Note("open", tiles);
        script.OpenAsset(first);
        script.PaintMap(3, 3, 1);
        script.Note("paint a", tiles, first);
        script.OpenAsset(second);
        script.PaintMap(2, 2, 1);
        script.Note("paint b", tiles, first, second);
        script.Click(EditorIds.Tiles, "Undo art");
        script.Note("undo on b", tiles, first, second);
        script.Click(EditorIds.Tiles, "Redo art");
        script.Note("redo on b", tiles, first, second);
        script.OpenAsset(first);
        script.Click(EditorIds.Tiles, "Undo art");
        script.Note("on a, undo a step taken on b", tiles, first, second);
        script.Find<TileStripControl>(EditorIds.Tiles).Select(1);
        script.Click(EditorIds.Tiles, "Clear tile");
        script.Note("clear tile 1", tiles, first, second);
        script.Click(EditorIds.Tiles, "Clear map");
        script.Note("clear map a", tiles, first, second);
        script.Recover();
        script.Save("save");
        script.Note("saved", tiles, first, second);
        var generated = new TileMap(8, 6);
        generated.Set(7, 5, 3);
        script.Rewrite(first, generated.ToJson());
        script.OpenAsset(first);
        script.Note("a regenerated outside the editor", tiles, first, second);
        script.PaintMap(0, 0, 1);
        script.OpenAsset(second);
        script.Rewrite(first, SampleMap().ToJson());
        script.OpenAsset(first);
        script.Note("a changed here and outside: the unsaved map stays", tiles, first, second);
        script.Save("save again");
    }

    private static void PaletteScript(ArtScript script, int entries)
    {
        var hero = script.Asset("hero.cmsprites", SpriteSample);
        var palette = script.Asset("art.cmspal",
            () => new PaletteDocument("dos-x86", "vga", RetroPalette.Commodore64.Colors.Take(entries).ToList()).ToJson());
        script.Open();
        script.Show(EditorIds.Palette);
        script.Note("open", hero, palette);
        script.Slide(0, 63);
        script.Note("red of entry 0", hero, palette);
        script.Click(EditorIds.Palette, button => button.ToolTip as string == "Entry 2");
        script.Slide(1, 42);
        script.Note("green of entry 2", hero, palette);
        script.Click(EditorIds.Palette, "Undo art");
        script.Note("undo", hero, palette);
        script.Click(EditorIds.Palette, "Undo art");
        script.Note("undo again", hero, palette);
        script.Click(EditorIds.Palette, "Redo art");
        script.Note("redo", hero, palette);
        script.Recover();
        script.Save("save");
        script.Note("saved", hero, palette);
        script.Reopen();
        script.Note("reopened", hero, palette);
    }

    private static void RemapScript(ArtScript script)
    {
        var hero = script.Asset("hero.cmsprites", TileSpriteSample);
        var first = script.Asset("one.cmlevel", () => TileLevelSample("one", 0, "hero.cmsprites"));
        var second = script.Asset("two.cmlevel", () => TileLevelSample("two", 1, ""));
        script.Open();
        script.OpenAsset(first);
        script.Find<TileStripControl>(EditorIds.Level).Select(1);
        script.Gesture(2, 2);
        script.Note("paint a level cell", hero, first, second);
        var strip = script.Find<TileStripControl>(EditorIds.Tiles);
        script.Show(EditorIds.Tiles);
        strip.Select(0);
        ArtScript.Reorder(strip, 0, 2);
        script.Note("move tile 0 to 2", hero, first, second);
        script.Click(EditorIds.Level, "Undo");
        script.Note("level undo after the move", hero, first, second);
        script.Click(EditorIds.Level, "Redo");
        script.Note("level redo", hero, first, second);
        script.Click(EditorIds.Tiles, "Undo art");
        script.Note("art undo", hero, first, second);
        script.Click(EditorIds.Tiles, "Redo art");
        script.Note("art redo", hero, first, second);
        script.Click(EditorIds.Level, "New");
        script.Note("new level", hero, first, second);
        script.Recover();
        script.Save("save");
        script.Note("saved", hero, first, second);
    }

    private static void FrontTabScript(ArtScript script)
    {
        script.Asset("hero.cmsprites", TileSpriteSample);
        script.Asset("one.cmlevel", () => TileLevelSample("one", 0, "hero.cmsprites"));
        script.Open();
        script.Dock("open");
        script.Show(EditorIds.Palette);
        script.Dock("palette in front");
        script.Reopen();
        script.Dock("reopened");
    }

    private static string TileSpriteSample()
    {
        var dataset = new SpriteDataset { PlatformId = "dos-x86" };
        dataset.Palette.AddRange(RetroPalette.Commodore64.Colors.Take(16));
        for (var tile = 0; tile < 3; tile++)
        {
            var frame = new IndexedBitmap(8, 8, 16);
            for (var i = 0; i < 8; i++) frame.Set(i, tile, tile + 1);
            var sprite = new DatasetSprite("tile" + tile, 8, 8, "indexed", 16) { Tile = new TileProperties("tile" + tile) };
            sprite.Frames.Add(frame);
            dataset.Sprites.Add(sprite);
        }

        return dataset.ToJson();
    }

    private static string TileLevelSample(string name, int order, string tileSet) => new LevelDocument
    {
        Name = name,
        ArrayName = name + "_rows",
        Order = order,
        TileSet = tileSet,
        Encoding = LevelEncoding.Bytes,
        Tiles = [new("floor", 0, 0), new("wall", 1, 1, true), new("door", 2, 2)],
    }.ToJson();

    /// <summary>One scripted record: a project, the window that has it open and the report.</summary>
    private sealed class ArtScript(string folder, string project, string input, string actual, bool update) : IDisposable
    {
        private readonly StringBuilder _report = new();
        private readonly List<string> _assets = [];
        private Dictionary<string, byte[]> _files = [];
        private MainWindow? _window;
        private int _step;

        private MainWindow Window => _window!;

        public string Asset(string file, Func<string> sample)
        {
            PlaceAsset(folder, input, file, sample, update);
            var path = AssetPath(folder, file);
            _assets.Add(path);
            return path;
        }

        public void Open()
        {
            _files = Snapshot(folder);
            _window = OpenWindow(project);
        }

        public void Reopen()
        {
            Window.CloseAfterSmokeTest();
            SmokeTest.Pump();
            _window = OpenWindow(project);
        }

        public void OpenAsset(string path)
        {
            if (!Window.OpenGameAssetForSmoke(path) || Window.StatusForSmoke.StartsWith("Could not", StringComparison.Ordinal))
                throw new InvalidOperationException($"Editor script: {Path.GetFileName(path)}: {Window.StatusForSmoke}");
            SmokeTest.Pump();
        }

        public void Show(string editor)
        {
            if (!Window.ShowIdeWindow(editor))
                throw new InvalidOperationException($"Editor script: {editor} could not be shown: {Window.StatusForSmoke}");
            SmokeTest.Pump();
        }

        public T Find<T>(string editor) where T : DependencyObject => Controls<T>(Window, editor).First();

        public void Click(string editor, string name) => Click(editor,
            button => button.Content as string == name);

        public void Click(string editor, Func<ButtonBase, bool> which)
        {
            var button = Controls<ButtonBase>(Window, editor).FirstOrDefault(which)
                ?? throw new InvalidOperationException($"Editor script: a button of {editor} is missing.");
            button.RaiseEvent(new RoutedEventArgs(ButtonBase.ClickEvent));
            Release(button);
        }

        private static void Release(UIElement source)
        {
            InputManager.Current.ProcessInput(new MouseButtonEventArgs(Mouse.PrimaryDevice, Environment.TickCount, MouseButton.Left)
            {
                RoutedEvent = Mouse.MouseUpEvent,
                Source = source,
            });
            SmokeTest.Pump();
        }

        private static void Press(UIElement target) => target.RaiseEvent(
            new MouseButtonEventArgs(Mouse.PrimaryDevice, Environment.TickCount, MouseButton.Left)
            {
                RoutedEvent = UIElement.PreviewMouseDownEvent,
            });

        /// <summary>One painted cell of the Tiles map: the press that records history, then the change.</summary>
        public void PaintMap(int column, int row, int tile)
        {
            var view = Find<TileMapControl>(Window, EditorIds.Tiles, map => map.HighlightSeams == false);
            Press(view);
            view.Map.Set(column, row, tile);
            Release(view);
        }

        private static T Find<T>(MainWindow window, string editor, Func<T, bool> which) where T : DependencyObject =>
            Controls<T>(window, editor).First(which);

        /// <summary>Moves one of the three palette channels, as a drag of its slider does.</summary>
        public void Slide(int channel, int level)
        {
            var slider = Controls<Slider>(Window, EditorIds.Palette).ElementAt(channel);
            Press(slider);
            slider.Value = level;
            Release(slider);
        }

        /// <summary>A click with the left button on a level cell.</summary>
        public void Gesture(int column, int row)
        {
            var canvas = Find<LevelCanvas>(EditorIds.Level);
            Raise(canvas, "Begin", new Point(column, row), MouseButton.Left, ModifierKeys.None);
            Raise(canvas, "End", new Point(column, row));
            SmokeTest.Pump();
        }

        public static void Reorder(TileStripControl strip, int from, int to)
        {
            Raise(strip, "ReorderRequested", from, to);
            SmokeTest.Pump();
        }

        private static void Raise(object source, string name, params object[] arguments)
        {
            var handler = (Delegate?)source.GetType().GetField(name, BindingFlags.Instance | BindingFlags.NonPublic)?.GetValue(source)
                ?? throw new InvalidOperationException($"Editor script: nothing listens to {name}.");
            handler.DynamicInvoke(arguments);
        }

        public void Rewrite(string path, string contents)
        {
            File.WriteAllText(path, contents);
            _files = Snapshot(folder);
        }

        /// <summary>Records the changed tabs and the unsaved text of each asset.</summary>
        public void Note(string label, params string[] paths)
        {
            Window.RefreshDirtyForSmoke();
            var number = (++_step).ToString("00", System.Globalization.CultureInfo.InvariantCulture);
            _report.AppendLine(number + " " + label + "; tabs marked changed: " + Marked(Window));
            foreach (var path in paths)
            {
                var name = Path.GetFileName(path);
                if (Window.AssetTextForSmoke(path) is { } text)
                    Write(Path.Combine(actual, "text", number, name), Encoding.UTF8.GetBytes(text));
                else
                    _report.AppendLine("  " + name + " is not tracked");
            }
        }

        public void Recover()
        {
            Window.WriteRecoveryForSmoke();
            _report.AppendLine("asset recovery copies: " + Recovered(folder));
            var root = Path.Combine(folder, "build", "asset-recovery");
            foreach (var path in _assets)
            {
                var copy = Path.Combine(root, Path.GetRelativePath(folder, path));
                if (File.Exists(copy)) Write(Path.Combine(actual, "recovery", Path.GetFileName(path)), File.ReadAllBytes(copy));
            }
        }

        public void Save(string label)
        {
            if (!Window.SaveProjectForSmoke())
                throw new InvalidOperationException("Editor script: saving failed: " + Window.StatusForSmoke);
            SmokeTest.Pump();
            _files = Step(_report, label, folder, _files, Path.Combine(actual, label.Replace(' ', '-')));
        }

        public void Dock(string label)
        {
            _report.AppendLine(label + ": editor in front: " + Window.DockForSmoke.SelectedId);
            _report.Append(Window.DockForSmoke.DescribeForSmoke());
        }

        public void Dispose()
        {
            if (_window is not null)
            {
                _window.CloseAfterSmokeTest();
                SmokeTest.Pump();
            }

            Write(Path.Combine(actual, "record.txt"), Encoding.UTF8.GetBytes(_report.ToString()));
        }
    }
}
