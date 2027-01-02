using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Designer;

/// <summary>
/// Turns a text-game flow graph (Start, Room, Choice, Ending nodes) into portable C that only needs
/// <c>stdio.h</c>, so the same file builds with cc65 (C64, Apple II), Z88DK (CP/M) and amiga-gcc.
/// </summary>
public static class TextGameCodeGenerator
{
    private static readonly string InterpreterTemplate = EmbeddedSource.ReadText(typeof(TextGameCodeGenerator).Assembly,
        "ClassicMacIde.Designer.Templates.flow_game.c").ReplaceLineEndings(Environment.NewLine);

    /// <summary>
    /// Generates <c>flow_game.c</c>: the node tables and <c>void flow_game_run(void)</c>, which plays the game
    /// (type n, s, e, w to move, y or n at a choice, q to quit). Call it from <c>main</c>.
    /// </summary>
    public static string Generate(NodeGraph graph)
    {
        ArgumentNullException.ThrowIfNull(graph);
        var problems = graph.Validate(TextGameFlowKinds.All);
        if (problems.Count > 0)
        {
            throw new InvalidOperationException(problems[0]);
        }

        var starts = graph.Nodes.Where(node => node.KindId == "start").ToArray();
        if (starts.Length != 1)
        {
            throw new InvalidOperationException("The flow needs exactly one Start node.");
        }

        var play = graph.Nodes.Where(node => node.KindId != "start").ToArray();
        var index = play.Select((node, position) => (node.Id, position)).ToDictionary(item => item.Id, item => item.position);
        var first = graph.Edges.FirstOrDefault(edge => edge.FromNode == starts[0].Id && edge.FromPort == "next");
        if (first is null || !index.ContainsKey(first.ToNode))
        {
            throw new InvalidOperationException("Connect the Start node to a room.");
        }

        int Target(GraphNode node, string port)
        {
            var edge = graph.Edges.FirstOrDefault(item => item.FromNode == node.Id && item.FromPort == port);
            return edge is not null && index.TryGetValue(edge.ToNode, out var target) ? target : -1;
        }

        var nodes = new CodeWriter(Environment.NewLine);
        foreach (var node in play)
        {
            var kind = node.KindId switch { "room" => "KIND_ROOM", "choice" => "KIND_CHOICE", _ => "KIND_ENDING" };
            var property = node.KindId switch { "room" => "description", "choice" => "prompt", _ => "text" };
            node.Properties.TryGetValue(property, out var body);
            body = string.IsNullOrWhiteSpace(body) ? node.Title : body;
            int[] go = node.KindId switch
            {
                "room" => [Target(node, "north"), Target(node, "south"), Target(node, "east"), Target(node, "west")],
                "choice" => [Target(node, "yes"), Target(node, "no"), -1, -1],
                _ => [-1, -1, -1, -1],
            };
            nodes.AppendInvariantLine($"    {{ {kind}, {Quote(body)}, {{ {string.Join(", ", go)} }} }}, /* {Comment(node.Title)} */");
        }

        return StrictTemplate.Render("flow_game.c", InterpreterTemplate, new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["NODES"] = nodes.ToString(),
            ["FIRST_NODE"] = index[first.ToNode].ToString(CultureInfo.InvariantCulture),
        });
    }

    private static string Quote(string value)
    {
        var builder = new StringBuilder("\"");
        foreach (var character in value)
        {
            builder.Append(character switch
            {
                '"' => "\\\"",
                '\\' => "\\\\",
                '\n' => "\\n",
                '\r' => string.Empty,
                _ when character < ' ' || character > '~' => "?",
                _ => character.ToString(),
            });
        }

        return builder.Append('"').ToString();
    }

    private static string Comment(string value) => value.Replace("*/", "* /", StringComparison.Ordinal).Replace('\n', ' ');
}
