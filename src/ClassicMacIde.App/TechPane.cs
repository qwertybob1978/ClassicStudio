using System.IO;
using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>The Tech editor: the technology tree of the strategy game as a node graph, and its C table.</summary>
internal sealed class TechPane : IEditorPane
{
    private const int TechColumn = 175, TechRow = 116;
    private readonly IEditorHost _host;
    private readonly NodeEditorControl _techGraph = new();
    private readonly StackPanel _techInspector = AssetPane();
    private readonly TextBlock _techStatus = GameStatus();
    private TechDocument _tech = new();
    private string? _techPath, _project;

    public TechPane(IEditorHost host)
    {
        _host = host;
        _techGraph.Kinds = new Dictionary<string, NodeKindDefinition>
        {
            ["tech"] = new("tech", "Technology", [new("AND", false), new("OR", false), new("Produces", false), new("Unlocks", true)], []),
        };
        _techGraph.SelectionChanged += (_, _) => RefreshTechInspector();
        _techGraph.GraphChanged += (_, graph) => ApplyTechGraph(graph);
        Tab = new TabItem
        {
            Header = "Tech",
            Visibility = Visibility.Collapsed,
            Content = AssetEditorLayout(MarsEditorParts.Split(_techGraph, _techInspector), _techStatus,
                GameButton("Load", (_, _) => AssetEditorAction(_techStatus, () => { if (AssetEditorKit.PickAsset(_host, "Tech trees", TechDocument.FileExtension) is { } path) Open(path); })),
                GameButton("Save", (_, _) => AssetEditorAction(_techStatus, Save)),
                GameButton("Add node", (_, _) =>
                {
                    var id = _techGraph.Graph.NewNodeId("technology");
                    _tech.Nodes.Add(new() { Id = id, X = 1, Y = _tech.Nodes.Count });
                    BindTech();
                    ValidateTech();
                }),
                GameButton("Auto-layout", (_, _) => { _tech.Arrange(); BindTech(); ValidateTech(); }),
                GameButton("Validate", (_, _) => ValidateTech()),
                GameButton("Export C", (_, _) => AssetEditorAction(_techStatus, ExportTech))),
        };
    }

    public string Id => EditorIds.Tech;

    public IReadOnlyList<string> Extensions { get; } = [TechDocument.FileExtension];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Tech;

    /// <summary>Another project or machine reads its own document, if it has one.</summary>
    public void LayoutApplied(EditorLayout layout)
    {
        var key = _host.ProjectFolder + "|" + _host.AssetPlatformId;
        if (_project == key) return;
        _project = key;
        // Unsaved edits of the document being replaced stay with its file.
        _host.DetachAsset(Id);
        _techPath = AssetEditorKit.Files(_host, TechDocument.FileExtension).FirstOrDefault();
        _tech = new TechDocument();
        AssetEditorAction(_techStatus, () => { if (_techPath is not null) _tech = TechDocument.Load(_techPath); });
        BindTech();
    }

    public void WorkspaceLoaded() => _host.TrackNewAsset("mars", TechDocument.FileExtension, Id, () => _tech.ToJson());

    private void Save()
    {
        _host.SaveAsset("mars", TechDocument.FileExtension, ref _techPath, _tech.ToJson(), _techStatus);
        if (_techPath is { } path) _host.MarkAssetSaved(path, Id, () => _tech.ToJson());
    }

    public void Open(string path)
    {
        _tech = TechDocument.FromJson(_host.ReadAsset(path, Id));
        _techPath = path;
        _host.TrackAsset(path, Id, () => _tech.ToJson());
        BindTech();
        if (!_host.ReadingWorkspace) _host.ShowWindow(Id);
        ValidateTech();
    }

    private void BindTech()
    {
        var nodes = _tech.Nodes.Where(n => n is not null).DistinctBy(n => n.Id).ToArray();
        _techGraph.Graph = new NodeGraph
        {
            Nodes = nodes.Select(n => new GraphNode(n.Id, "tech", $"{n.Name} [{string.Join("/", n.AvailableIn ?? [])}]",
                n.X * TechColumn + 16, n.Y * TechRow + 16, new Dictionary<string, string>())).ToArray(),
            Edges = nodes.SelectMany(n =>
                (n.Requires?.All ?? []).Select(id => new GraphEdge(id, "Unlocks", n.Id, "AND"))
                .Concat((n.Requires?.Any ?? []).Select(id => new GraphEdge(id, "Unlocks", n.Id, "OR")))
                .Concat(string.IsNullOrEmpty(n.Producer) ? [] : [new GraphEdge(n.Producer, "Unlocks", n.Id, "Produces")])).ToArray(),
        };
        RefreshTechInspector();
    }

    private void ApplyTechGraph(NodeGraph graph)
    {
        _tech.Nodes.RemoveAll(n => graph.FindNode(n.Id) is null);
        foreach (var node in _tech.Nodes)
        {
            var view = graph.FindNode(node.Id)!;
            var incoming = graph.Edges.Where(e => e.ToNode == node.Id).ToArray();
            node.X = Math.Clamp((int)Math.Round((view.X - 16) / TechColumn), 0, 255);
            node.Y = Math.Clamp((int)Math.Round((view.Y - 16) / TechRow), 0, 255);
            node.Requires = new TechPrerequisites
            {
                All = incoming.Where(e => e.ToPort == "AND").Select(e => e.FromNode).ToList(),
                Any = incoming.Where(e => e.ToPort == "OR").Select(e => e.FromNode).ToList(),
            };
            node.Producer = incoming.LastOrDefault(e => e.ToPort == "Produces")?.FromNode ?? "";
        }
        BindTech();
        ValidateTech();
    }

    private void RefreshTechInspector()
    {
        _techInspector.Children.Clear();
        var node = _tech.Nodes.FirstOrDefault(n => n.Id == _techGraph.SelectedNodeId);
        if (node is null)
        {
            _techInspector.Children.Add(new TextBlock { Text = "Drag Unlocks to an AND, OR or Produces port. Select a node to edit its mission list.", TextWrapping = TextWrapping.Wrap });
            return;
        }
        _techInspector.DataContext = node;
        AssetHeading(_techInspector, node.Id);
        AssetField(_techInspector, "Label", nameof(TechNode.Name), TechChanged);
        AssetField(_techInspector, "Kind", nameof(TechNode.Kind), TechChanged, options: ["structure", "unit"]);
        var missions = new TextBox { Text = string.Join(",", node.AvailableIn ?? []) };
        missions.LostKeyboardFocus += (_, _) =>
        {
            node.AvailableIn = missions.Text.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)
                .Select(s => int.TryParse(s, out var value) ? value : 0).ToList();
            TechChanged();
        };
        AssetHeading(_techInspector, "Missions");
        _techInspector.Children.Add(missions);
        AssetEditorAction(_techStatus, () =>
        {
            var stats = MarsEditorParts.Stats(_host, node.Kind);
            AssetField(_techInspector, "Stats ID", nameof(TechNode.DataRef), TechChanged,
                options: stats?.Rows.Select(r => stats.Name + "." + r[0]).ToArray());
            if (stats?.Rows.FirstOrDefault(row => stats.Name + "." + row[0] == node.DataRef) is { } row && row.Count >= 4)
                AssetHeading(_techInspector, $"{row[2]} credits · {row[3]} seconds");
        });
        void TechChanged() { BindTech(); ValidateTech(); }
    }

    private void ValidateTech() => AssetEditorAction(_techStatus, () =>
    {
        var errors = _tech.Validate(MarsEditorParts.StatIds(_host), "castrum");
        _techStatus.Text = errors.Count == 0 ? "All technologies are reachable." : string.Join(Environment.NewLine, errors);
    });

    private void ExportTech()
    {
        if (_host.ProjectFolder is not { } project) { _techStatus.Text = "Open a project first."; return; }
        var path = Path.Combine(project, _host.SourceFolder, "tech_table.h");
        File.WriteAllText(path, TechExporters.ToHeader(_tech, MarsEditorParts.StatIds(_host), "castrum"));
        _host.RefreshProjectTree();
        _techStatus.Text = "Exported tech_table.h.";
    }
}
