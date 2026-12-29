using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// The Rules tab: puzzle, board and card rule packs. Edit the levels as text, run the solver to prove each puzzle level
/// can be won (and fill in its par move count), then export the pack as C tables.
/// </summary>
internal sealed class RulesPane : IEditorPane
{
    private readonly IEditorHost _host;

    public string Id => EditorIds.Rules;

    public IReadOnlyList<string> Extensions { get; } = [RulesPack.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Rules;

    private RulesPack _pack = RulesPack.SampleSokoban();
    private readonly ListBox _levels;
    private readonly TextBox _rows;
    private readonly TextBox _json;
    private readonly TextBox _name;
    private readonly TextBox _width;
    private readonly TextBox _height;
    private readonly ComboBox _kind;
    private readonly TextBlock _status;
    private readonly ListBox _results;
    private bool _updating;

    public RulesPane(IEditorHost host)
    {
        _host = host;
        _levels = new ListBox { Width = 170, Margin = new Thickness(4) };
        _rows = new TextBox { AcceptsReturn = true, FontFamily = new System.Windows.Media.FontFamily("Consolas"), FontSize = 18, Margin = new Thickness(4), VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        _json = GameJsonBox();
        _name = new TextBox { Text = _pack.Name, Width = 100, Margin = new Thickness(4) };
        _width = new TextBox { Width = 36, Margin = new Thickness(2) };
        _height = new TextBox { Width = 36, Margin = new Thickness(2) };
        _kind = new ComboBox { ItemsSource = Enum.GetValues<RulesKind>(), Margin = new Thickness(4), MinWidth = 110 };
        _status = GameStatus();
        _results = new ListBox { Height = 110, Margin = new Thickness(4) };

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _name, new TextBlock { Text = "Kind", VerticalAlignment = VerticalAlignment.Center }, _kind,
            new TextBlock { Text = "Grid", VerticalAlignment = VerticalAlignment.Center }, _width, new TextBlock { Text = "x", VerticalAlignment = VerticalAlignment.Center }, _height,
            GameButton("New pack", (_, _) => Load(NewPack((RulesKind)_kind.SelectedItem))),
            GameButton("Add level", (_, _) => AddLevel()),
            GameButton("Delete level", (_, _) => DeleteLevel()),
            GameButton("Check with solver", (_, _) => Check()),
            GameButton("Save", (_, _) => Save()),
            GameButton("Load", (_, _) => LoadNamed()),
            GameButton("Export C", (_, _) => Export()),
            _status,
        })
        {
            toolbar.Children.Add(element);
        }

        _kind.SelectionChanged += (_, _) => { if (!_updating) ApplyHeader(); };
        _levels.SelectionChanged += (_, _) => { if (!_updating) ShowLevel(); };
        _rows.TextChanged += (_, _) => RowsEdited();
        foreach (var box in new[] { _name, _width, _height }) box.LostFocus += (_, _) => ApplyHeader();

        var apply = GameButton("Apply JSON", (_, _) =>
        {
            try { Load(RulesPack.FromJson(_json.Text)); _status.Text = "Applied."; }
            catch (InvalidDataException error) { _status.Text = error.Message; }
        });
        var centre = new DockPanel();
        var legend = new TextBlock { Margin = new Thickness(6), TextWrapping = TextWrapping.Wrap, Text = "Sokoban: # wall, space floor, . goal, $ crate, * crate on goal, @ worker, + worker on goal.  Sliding: 1-9 a-f tiles, space is the blank.  Board: pieces from the JSON piece list, . is empty.  Card packs use the JSON deck settings." };
        DockPanel.SetDock(legend, Dock.Top);
        centre.Children.Add(legend);
        DockPanel.SetDock(_results, Dock.Bottom);
        centre.Children.Add(_results);
        centre.Children.Add(_rows);

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(_levels, Dock.Left);
        layout.Children.Add(_levels);
        var side = GameSidePanel("Pack, rules, pieces and deck (JSON)", _json, apply);
        DockPanel.SetDock(side, Dock.Right);
        layout.Children.Add(side);
        layout.Children.Add(centre);

        Tab = new TabItem { Header = "Rules", Content = layout };
        Load(_pack);
    }

    private static RulesPack NewPack(RulesKind kind) => kind switch
    {
        RulesKind.SlidingTiles => RulesPack.SampleSliding(),
        RulesKind.Board => RulesPack.SampleBoard(),
        RulesKind.Cards => RulesPack.SampleCards(),
        _ => RulesPack.SampleSokoban(),
    };

    private void Load(RulesPack pack)
    {
        _pack = pack;
        Refresh(0);
    }

    private void Refresh(int selected)
    {
        _updating = true;
        _name.Text = _pack.Name;
        _kind.SelectedItem = _pack.Kind;
        _width.Text = _pack.Width.ToString();
        _height.Text = _pack.Height.ToString();
        _levels.ItemsSource = null;
        _levels.ItemsSource = _pack.Levels.Select((level, index) => $"{index + 1}. {level.Name}" + (level.ParMoves > 0 ? $" (par {level.ParMoves})" : string.Empty)).ToArray();
        _levels.SelectedIndex = _pack.Levels.Count == 0 ? -1 : Math.Clamp(selected, 0, _pack.Levels.Count - 1);
        _updating = false;
        ShowLevel();
        _json.Text = _pack.ToJson();
    }

    private void ShowLevel()
    {
        _updating = true;
        _rows.IsEnabled = _pack.Kind != RulesKind.Cards && _levels.SelectedIndex >= 0;
        _rows.Text = _levels.SelectedIndex >= 0 && _levels.SelectedIndex < _pack.Levels.Count
            ? string.Join(Environment.NewLine, _pack.Levels[_levels.SelectedIndex].Rows)
            : string.Empty;
        _updating = false;
    }

    private void RowsEdited()
    {
        if (_updating || _levels.SelectedIndex < 0 || _levels.SelectedIndex >= _pack.Levels.Count)
        {
            return;
        }

        _pack.Levels[_levels.SelectedIndex].Rows = _rows.Text.Replace("\r", string.Empty).Split('\n').ToList();
        _json.Text = _pack.ToJson();
        var problems = _pack.Validate();
        _status.Text = problems.Count == 0 ? "Valid." : problems[0];
    }

    private void ApplyHeader()
    {
        if (_updating || _kind.SelectedItem is not RulesKind kind)
        {
            return;
        }

        _pack.Kind = kind;
        _pack.Name = _name.Text;
        if (int.TryParse(_width.Text, out var width)) _pack.Width = width;
        if (int.TryParse(_height.Text, out var height)) _pack.Height = height;
        _json.Text = _pack.ToJson();
        var problems = _pack.Validate();
        _status.Text = problems.Count == 0 ? "Valid." : problems[0];
        ShowLevel();
    }

    private void AddLevel()
    {
        var level = new RulesLevel { Name = "Level " + (_pack.Levels.Count + 1), Rows = Enumerable.Repeat(new string(_pack.Kind == RulesKind.Board ? '.' : ' ', _pack.Width), _pack.Height).ToList() };
        _pack.Levels.Add(level);
        Refresh(_pack.Levels.Count - 1);
    }

    private void DeleteLevel()
    {
        if (_levels.SelectedIndex is >= 0 and var index && index < _pack.Levels.Count)
        {
            _pack.Levels.RemoveAt(index);
            Refresh(index);
        }
    }

    private void Check()
    {
        var problems = _pack.Validate();
        if (problems.Count > 0)
        {
            _status.Text = problems[0];
            _results.ItemsSource = problems;
            return;
        }

        var checks = RulesChecker.Check(_pack);
        RulesChecker.ApplyPar(_pack, checks);
        _results.ItemsSource = checks.Select(check => check.Status switch
        {
            LevelStatus.Solved => $"{check.Name}: solved in {check.ShortestMoves} moves",
            LevelStatus.Unsolvable => $"{check.Name}: NO SOLUTION",
            LevelStatus.LimitReached => $"{check.Name}: search limit reached (too big to prove)",
            _ => $"{check.Name}: valid (no solver for {_pack.Kind})",
        }).ToArray();
        var bad = checks.Count(check => check.Status == LevelStatus.Unsolvable);
        _status.Text = bad == 0 ? "All levels check out." : $"{bad} level(s) cannot be solved.";
        var selected = _levels.SelectedIndex;
        Refresh(selected);
    }

    private string? NamedPath(string extension)
    {
        _pack.Name = GameAssetName(_name.Text, "puzzle1");
        return _host.AssetPath(_pack.Name + extension, _status);
    }

    private void Save()
    {
        if (NamedPath(RulesPack.FileExtension) is { } path)
        {
            _pack.Save(path);
            _status.Text = "Saved " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
    }

    private void LoadNamed()
    {
        if (NamedPath(RulesPack.FileExtension) is { } path)
        {
            Open(path);
        }
    }

    public void Open(string path)
    {
        Load(RulesPack.FromJson(_host.ReadAsset(path, Id)));
        _host.TrackAsset(path, Id, () => _pack.ToJson());
        _host.Show(Id);
        _status.Text = "Loaded " + Path.GetFileName(path);
    }

    private void Export()
    {
        if (NamedPath(".rules.h") is not { } path)
        {
            return;
        }

        try
        {
            if (_pack.Name == "hcm_rules" && _host.ProjectFolder is { } project)
            {
                var source = Path.Combine(project, _host.SourceFolder);
                if (File.Exists(Path.Combine(source, "hcm_engine.h"))) path = Path.Combine(source, "hcm_rules.rules.h");
            }
            File.WriteAllText(path, _pack.ToC(_host.AssetPlatformId));
            _status.Text = "Exported " + Path.GetFileName(path);
            _host.RefreshProjectTree();
        }
        catch (ArgumentException error)
        {
            _status.Text = error.Message;
        }
    }
}
