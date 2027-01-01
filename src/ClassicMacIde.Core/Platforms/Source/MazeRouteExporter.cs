using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// Cellar Chase's ghost routes: the patrols of the Entities document (<c>maze.cments</c>) as the C header
/// <c>maze_routes.h</c>. The first patrol drives the ghost of the level's A start, the second the ghost of B. Path
/// points become maze cells; the same route serves all three mazes.
/// </summary>
public static class MazeRouteExporter
{
    public const string HeaderName = "maze_routes.h";
    internal const string GeneratedComment = "/* The ghosts' patrol routes and settings, from the Entities editor (maze.cments). */";

    private const int Ghosts = 2;
    private const int Cell = 8;

    /// <summary>
    /// The header for the entity document and the mazes in play order. A point outside the maze or in a wall of the
    /// first maze is an error; in a later maze the nearest floor cell is used and the header says so. Without a
    /// document (or with no patrols) the ghosts only hunt.
    /// </summary>
    public static string ToHeader(EntityDocument? document, IReadOnlyList<LevelDocument> mazes)
    {
        ArgumentNullException.ThrowIfNull(mazes);
        var patrols = document?.Patrols.Take(Ghosts).ToArray() ?? [];
        var notes = new List<string>();
        var routes = new List<string>();
        var points = mazes.Select(_ => new List<string>()).ToArray();
        var first = 0;
        for (var ghost = 0; ghost < Ghosts; ghost++)
        {
            if (ghost >= patrols.Length)
            {
                routes.Add("{0, 0, 0, 0}");
                continue;
            }

            var patrol = patrols[ghost];
            var path = document!.FindPath(patrol.Path)
                ?? throw new InvalidDataException($"Cellar Chase patrol '{patrol.Name}' refers to unknown path '{patrol.Path}'.");
            if (path.Points.Count is < 1 or > 255)
                throw new InvalidDataException($"Cellar Chase path '{path.Name}' needs 1 to 255 points.");
            if (document.LevelWidth < 1 || document.LevelHeight < 1)
                throw new InvalidDataException("Cellar Chase routes need a positive level size.");
            for (var maze = 0; maze < mazes.Count; maze++)
            {
                var level = mazes[maze];
                for (var i = 0; i < path.Points.Count; i++)
                {
                    var point = path.Points[i];
                    // The document's own level size is stretched over the maze (216 x 136 pixels as delivered).
                    var x = (int)Math.Floor(point.X * level.Width / document.LevelWidth);
                    var y = (int)Math.Floor(point.Y * level.Height / document.LevelHeight);
                    var where = $"Cellar Chase route '{path.Name}' point {i + 1} ({point.X}, {point.Y})";
                    if (x < 0 || y < 0 || x >= level.Width || y >= level.Height)
                        throw new InvalidDataException($"{where} is outside the maze.");
                    if (Wall(level, x, y))
                    {
                        if (maze == 0) throw new InvalidDataException($"{where} is inside a wall of {level.Name}.");
                        (x, y) = NearestFloor(level, x, y);
                        notes.Add($"{where} is inside a wall of {level.Name}: cell ({x}, {y}) is used there.");
                    }

                    points[maze].Add($"{{{x}, {y}, {Math.Clamp(point.Wait, 0, 255)}}}");
                }
            }

            var flags = (patrol.Chase ? 1 : 0) | (patrol.AutoRoute ? 2 : 0) | (path.Closed && path.Points.Count > 2 ? 4 : 0);
            var sight = Math.Clamp((int)Math.Round(patrol.VisionRange * (mazes[0].Width * Cell) / document.LevelWidth), 0, 32767);
            routes.Add($"{{{flags}, {path.Points.Count}, {sight}, {first}}}");
            first += path.Points.Count;
        }

        var text = new CodeWriter(Environment.NewLine).Append($$"""
            #ifndef CMS_MAZE_ROUTES_H
            #define CMS_MAZE_ROUTES_H

            {{GeneratedComment}}
            #define MAZE_ROUTE_GHOSTS 2
            #define MAZE_ROUTE_CHASE 1  /* leaves the route to hunt the keeper within `sight` pixels (0 = anywhere) */
            #define MAZE_ROUTE_AUTO 2   /* finds its way around the walls between two points */
            #define MAZE_ROUTE_CLOSED 4 /* the last point leads back to the first */

            typedef struct { unsigned char flags, count; unsigned short sight, first; } MazeRoute; /* count 0: only hunts */
            typedef struct { unsigned char x, y, wait; } MazeWaypoint;                            /* a maze cell; frames */

            """).AppendLine();
        foreach (var note in notes)
        {
            var comment = note.Replace('\r', ' ').Replace('\n', ' ').Replace('\0', ' ')
                .Replace("/*", "/ *", StringComparison.Ordinal).Replace("*/", "* /", StringComparison.Ordinal);
            text.AppendLine($"/* Note: {comment} */");
        }
        text.AppendLine($"static const MazeRoute maze_routes[MAZE_ROUTE_GHOSTS] = {{{string.Join(", ", routes)}}};");
        text.AppendLine($"static const MazeWaypoint maze_waypoints[{mazes.Count}][{Math.Max(1, first)}] = {{");
        foreach (var maze in points)
            text.AppendLine($"    {{{(maze.Count == 0 ? "{0, 0, 0}" : string.Join(", ", maze))}}},");
        text.AppendLine("};").AppendLine("#endif");
        return LicenseHeader.Apply(HeaderName, EditorAssetExport.Normalize(text.ToString()));
    }

    private static bool Wall(LevelDocument level, int x, int y) =>
        level.Tiles[level.Cells[(y * level.Width) + x]].Value == '#';

    private static (int X, int Y) NearestFloor(LevelDocument level, int x, int y) =>
        Enumerable.Range(0, level.Width * level.Height)
            .Select(i => (X: i % level.Width, Y: i / level.Width))
            .Where(cell => !Wall(level, cell.X, cell.Y))
            .OrderBy(cell => Math.Abs(cell.X - x) + Math.Abs(cell.Y - y))
            .First();
}
