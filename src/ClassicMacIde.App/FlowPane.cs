using System.IO;
using System.Windows.Controls;
using ClassicMacIde.Core.Designer;

namespace ClassicMacIde.App;

/// <summary>
/// The Flow tab hosts the node editor for the text-game flow graph. The graph
/// lives in <c>flow.graph.json</c> beside the project file and saves on every edit.
/// The tab itself is declared in the window's XAML.
/// </summary>
internal sealed class FlowPane
{
    private readonly IEditorHost _host;
    private readonly NodeEditorControl _editor;
    private readonly TextBlock _status;
    private string? _loadedFor;

    public FlowPane(IEditorHost host, NodeEditorControl editor, TextBlock status)
    {
        _host = host;
        _editor = editor;
        _status = status;
        _editor.GraphChanged += (_, graph) => Save(graph);
    }

    private string? FlowPath =>
        _host.ProjectFolder is { } folder ? Path.Combine(folder, "flow.graph.json") : null;

    /// <summary>Reads the open project's graph, unless it is shown already.</summary>
    public void Load()
    {
        var path = FlowPath;
        if (path is null)
        {
            _status.Text = "Open a project to edit its flow graph.";
            return;
        }

        if (string.Equals(_loadedFor, path, StringComparison.OrdinalIgnoreCase))
        {
            return;
        }

        try
        {
            _editor.Graph = File.Exists(path) ? NodeGraph.FromJson(File.ReadAllText(path)) : NodeGraph.Empty;
            _loadedFor = path;
            ShowProblems(_editor.Graph);
        }
        catch (Exception error) when (PaneControls.AssetFileError(error) || error is NotSupportedException)
        {
            _status.Text = "Could not load flow graph: " + error.Message;
        }
    }

    private void Save(NodeGraph graph)
    {
        var path = FlowPath;
        if (path is null)
        {
            _status.Text = "Open a project to save the flow graph.";
            return;
        }

        try
        {
            File.WriteAllText(path, graph.ToJson());
            ShowProblems(graph);
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException)
        {
            _status.Text = "Could not save flow graph: " + error.Message;
        }
    }

    private void ShowProblems(NodeGraph graph)
    {
        var problems = graph.Validate(TextGameFlowKinds.All);
        var starts = graph.Nodes.Where(node => node.KindId == "start").Select(node => node.Id).ToArray();
        var unreachable = starts.Length == 0 ? [] : graph.FindUnreachable(starts);
        _status.Text = problems.Count > 0
            ? problems[0]
            : unreachable.Count > 0
                ? $"{unreachable.Count} node(s) cannot be reached from Start."
                : $"{graph.Nodes.Count} node(s), {graph.Edges.Count} link(s).";
    }

    public void AddNode(string kind) => _editor.AddNode(kind);

    /// <summary>Writes the graph as C into the project's source folder.</summary>
    public void Generate()
    {
        if (_host.ProjectFolder is not { } folder)
        {
            _status.Text = "Open a project to generate C from the flow graph.";
            return;
        }

        Load();
        if (!string.Equals(_loadedFor, FlowPath, StringComparison.OrdinalIgnoreCase))
        {
            return;
        }

        try
        {
            var code = TextGameCodeGenerator.Generate(_editor.Graph);
            var directory = Path.Combine(folder, _host.SourceFolder);
            var path = Path.Combine(directory, "flow_game.c");
            Directory.CreateDirectory(directory);
            File.WriteAllText(path, code);
            _status.Text = $"Wrote {Path.GetRelativePath(folder, path)}. Call flow_game_run() from main().";
            _host.RefreshProjectTree();
        }
        catch (Exception error) when (error is InvalidOperationException or IOException or UnauthorizedAccessException)
        {
            _status.Text = "Cannot generate: " + error.Message;
        }
    }
}
