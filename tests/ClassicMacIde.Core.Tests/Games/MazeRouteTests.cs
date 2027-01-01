using System.Diagnostics;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Tests.Games;

/// <summary>Cellar Chase's ghost routes: the Entities settings, the exported header and the C routing on the host.</summary>
public sealed class MazeRouteTests
{
    private static readonly string[] CellarNames = ["maze", "maze2", "maze3"];

    private static Dictionary<string, string> Sources() =>
        PortableGameTemplate.ReadSourceFiles("retro_gfx_host.c", PortableGameTemplate.MazeId);

    private static LevelDocument[] Mazes(Dictionary<string, string> sources) =>
        CellarNames.Select(name => LevelDocument.FromJson(sources[name + ".cmlevel"])).ToArray();

    [Fact]
    public void TheStarterRoutesAreFloorInEveryCellarAndOneGhostStillHuntsEverywhere()
    {
        var sources = Sources();
        var document = EntityDocument.FromJson(sources["maze.cments"]);
        Assert.Empty(document.Validate());
        var header = sources["maze_routes.h"];
        Assert.DoesNotContain("Note:", header);
        Assert.Contains("maze_routes[MAZE_ROUTE_GHOSTS] = {{7, 4, 0, 0}, {7, 4, 48, 4}};", header);
        Assert.Contains("{3, 4, 0}, {23, 4, 0}, {23, 10, 0}, {3, 10, 0}", header);
        Assert.Equal(header, MazeRouteExporter.ToHeader(document, Mazes(sources)));
    }

    [Fact]
    public void APointInAWallIsReported()
    {
        var sources = Sources();
        var document = EntityDocument.FromJson(sources["maze.cments"]);
        var point = document.Paths[0].Points[1];
        (point.X, point.Y) = (0, 0);
        var error = Assert.Throws<InvalidDataException>(() => MazeRouteExporter.ToHeader(document, Mazes(sources)));
        Assert.Contains("point 2", error.Message);
        Assert.Contains("inside a wall of maze", error.Message);

        // Floor in the first cellar but a wall in the third: the nearest floor cell stands in there, and it says so.
        (point.X, point.Y) = (8, 32);
        var header = MazeRouteExporter.ToHeader(document, Mazes(sources));
        Assert.Contains("inside a wall of maze3", header);

        (point.X, point.Y) = (500, 32);
        Assert.Contains("outside", Assert.Throws<InvalidDataException>(() => MazeRouteExporter.ToHeader(document, Mazes(sources))).Message);
    }

    [Fact]
    public void RelocationNotesKeepPathNamesInsideTheCComment()
    {
        var sources = Sources();
        var document = EntityDocument.FromJson(sources["maze.cments"]);
        document.Patrols.RemoveAt(1);
        var path = document.FindPath(document.Patrols[0].Path)!;
        document.Patrols[0].Path = path.Name = "loop*/broken/*\r\nnext";
        (path.Points[1].X, path.Points[1].Y) = (8, 32);

        var header = MazeRouteExporter.ToHeader(document, Mazes(sources));

        var note = Assert.Single(header.Split('\n'), line => line.Contains("inside a wall of maze3", StringComparison.Ordinal));
        Assert.StartsWith("/* Note: Cellar Chase route 'loop* /broken/ *  next' point 2", note, StringComparison.Ordinal);
        Assert.EndsWith("is used there. */", note, StringComparison.Ordinal);
        Assert.DoesNotContain("*/", note[..^2], StringComparison.Ordinal);
    }

    [Fact]
    public void WithoutPatrolsTheGhostsOnlyHunt()
    {
        var header = MazeRouteExporter.ToHeader(null, Mazes(Sources()));
        Assert.Contains("{{0, 0, 0, 0}, {0, 0, 0, 0}}", header);
    }

    [Fact]
    public void OlderEntityDocumentsLoadAndSaveWithoutTheNewSettings()
    {
        var document = EntityDocument.FromJson("""{"Version":1,"Patrols":[{"Name":"g","Type":"t","Path":"p"}]}""");
        var patrol = Assert.Single(document.Patrols);
        Assert.False(patrol.Chase);
        Assert.False(patrol.AutoRoute);
        Assert.DoesNotContain("Chase", document.ToJson());
        Assert.DoesNotContain("AutoRoute", document.ToJson());
        patrol.Chase = patrol.AutoRoute = true;
        var loaded = Assert.Single(EntityDocument.FromJson(document.ToJson()).Patrols);
        Assert.True(loaded.Chase && loaded.AutoRoute);
    }

    [Fact]
    public void SavingTheEntitiesRewritesTheRoutesOfAProjectWhoseEngineReadsThem()
    {
        var folder = Path.Combine(Path.GetTempPath(), "cellar-routes-" + Guid.NewGuid());
        try
        {
            ExampleGames.Create("mac", "cellar-chase+gfx", folder);
            var path = GameWorkspace.FindData(folder, "src", "maze.cments")!;
            var document = EntityDocument.Load(path);
            document.Patrols[1].Chase = false;
            document.Save(path);
            Assert.Contains("maze_routes.h", LevelProjectAssets.Refresh(folder, "src", "mac"));
            Assert.Contains("{6, 4, 48, 4}", File.ReadAllText(Path.Combine(folder, "src", "maze_routes.h")));

            // An engine from before the routes is left alone.
            File.WriteAllText(Path.Combine(folder, "src", "maze_engine.h"), "/* old */");
            Assert.DoesNotContain("maze_routes.h", LevelProjectAssets.Headers(folder, "src", "mac").Keys);
        }
        finally
        {
            if (Directory.Exists(folder)) Directory.Delete(folder, true);
        }
    }

    [Theory]
    [InlineData("#include  \"maze_routes.h\"")]
    [InlineData("  #\tinclude\t\"maze_routes.h\"")]
    [InlineData("#include\"maze_routes.h\"")]
    [InlineData("#include <maze_routes.h>")]
    public void GameBoyShowsEntitiesAndSavesRoutesWithDifferentIncludeSpacing(string include)
    {
        var folder = Directory.CreateTempSubdirectory("cms-gb-routes-").FullName;
        try
        {
            ExampleGames.Create(GameBoy.Id, "cellar-chase+gfx", folder, GameBoy.Dmg);
            var engine = Path.Combine(folder, "src", "maze_engine.h");
            var originalEngine = File.ReadAllText(engine);
            const string originalInclude = "#include \"maze_routes.h\"";
            Assert.Contains(originalInclude, originalEngine, StringComparison.Ordinal);
            File.WriteAllText(engine, originalEngine.Replace(originalInclude, include, StringComparison.Ordinal));

            Assert.Contains(EditorIds.Entities, GameBoy.CompiledEditors(folder, "src")!);
            var entities = GameWorkspace.FindData(folder, "src", "maze.cments")!;
            var routes = Path.Combine(folder, "src", MazeRouteExporter.HeaderName);
            var before = File.ReadAllText(routes);
            var document = EntityDocument.Load(entities);
            document.Patrols[1].Chase = false;
            document.Save(entities);

            SavedAssetHeaders.Refresh(folder, "src", GameBoy.Id, [entities], GameBoy.Dmg);

            var after = File.ReadAllText(routes);
            Assert.NotEqual(before, after);
            Assert.Contains("{6, 4, 48, 4}", after, StringComparison.Ordinal);
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }

    [Fact]
    public void AProjectSaveRetriesFailedMazeRoutesWithoutRewritingTheAsset()
    {
        var folder = Directory.CreateTempSubdirectory("cms-maze-retry-").FullName;
        try
        {
            ExampleGames.Create("mac", "cellar-chase+gfx", folder);
            var path = GameWorkspace.FindData(folder, "src", "maze.cments")!;
            var header = Path.Combine(folder, "src", "maze_routes.h");
            var before = File.ReadAllText(header);
            var document = EntityDocument.Load(path);
            document.Patrols[1].Chase = false;
            document.Save(path);
            var queue = new PendingAssetHeaderExports();

            using (File.Open(header, FileMode.Open, FileAccess.Read, FileShare.Read))
            {
                Assert.ThrowsAny<IOException>(() => queue.Refresh(folder, "src", "mac", [path]));
                Assert.Equal(before, File.ReadAllText(header));
            }

            queue.Refresh(folder, "src", "mac", []);
            Assert.Contains("{6, 4, 48, 4}", File.ReadAllText(header));
            File.WriteAllText(header, "No export queued");
            queue.Refresh(folder, "src", "mac", []);
            Assert.Equal("No export queued", File.ReadAllText(header));
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }

    [Fact]
    public void AProjectFromBeforeTheRoutesKeepsItsOwnWinningScript()
    {
        var game = GameTestGames.Find("cellar-chase")!;
        var sources = GameTestGames.TemplateSources(game.Id).ToDictionary();
        var current = GameTestGenerator.ForGame(game, sources).Single(script => script.Name == "cellar-chase-win");
        sources.Remove("maze_routes.h");
        var old = GameTestGenerator.ForGame(game, sources).Single(script => script.Name == "cellar-chase-win");
        Assert.NotEqual(current.ToJson(), old.ToJson());
    }

    [GameHostFact]
    public void TheRoutingHeaderFindsTheWayAroundWallsInFixedMemory()
    {
        var output = RunC(new Dictionary<string, string> { ["retro_route.h"] = Sources()["retro_route.h"] }, """
            #include <stdio.h>
            #include "retro_route.h"
            #define W 7
            #define H 5
            static const char *rows = "......."
                                      ".#####."
                                      ".#...#."
                                      ".#.#.#."
                                      "...#...";
            static unsigned char cells[W * H], field[RETRO_ROUTE_FIELD_BYTES(W * H) + 1];
            static unsigned short queue[65];
            static int walk(RetroRoute *route, RetroRouteMap *map, int x, int y)
            {
                int steps = 0;
                unsigned char d;
                while ((d = retro_route_next(route, map, (unsigned char)x, (unsigned char)y)) < 4 && steps < 100) {
                    x += retro_route_dx[d];
                    y += retro_route_dy[d];
                    if (cells[y * W + x]) return -2;
                    ++steps;
                }
                return d == RETRO_ROUTE_HERE ? steps : -1;
            }
            int main(void)
            {
                RetroRouteMap map;
                RetroRoute route;
                int i, frames = 0;
                for (i = 0; i < W * H; ++i) cells[i] = rows[i] == '#';
                map.cells = cells; map.width = W; map.height = H; map.wall = 1;
                route.field = field; route.queue = queue; route.size = 64;
                field[sizeof field - 1] = 0xA5;
                queue[64] = 0xBEEF;
                retro_route_begin(&route, &map, 2, 2);
                printf("early=%d\n", walk(&route, &map, 0, 0));
                while (!retro_route_spread(&route, &map, 2)) ++frames;
                printf("frames=%d\nsteps=%d\n", frames > 5, walk(&route, &map, 0, 0));
                printf("straight=%u%u%u\n", retro_route_straight(0, 0, 3, 1), retro_route_straight(3, 3, 3, 0), retro_route_straight(2, 2, 2, 2));
                retro_route_begin(&route, &map, 1, 1); /* a wall */
                retro_route_spread(&route, &map, 255);
                printf("wall=%d\n", walk(&route, &map, 0, 0));
                route.size = 2; /* a queue of one: poorer answers, nothing written outside */
                retro_route_begin(&route, &map, 0, 0);
                for (i = 0; i < 100; ++i) retro_route_spread(&route, &map, 255);
                printf("guards=%d\n", field[sizeof field - 1] == 0xA5 && queue[64] == 0xBEEF);
                return 0;
            }
            """);
        Assert.Equal("-1", output["early"]);
        Assert.Equal("1", output["frames"]);
        Assert.Equal("8", output["steps"]);
        Assert.Equal("104", output["straight"]);
        Assert.Equal("-1", output["wall"]);
        Assert.Equal("1", output["guards"]);
    }

    [GameHostFact]
    public void RoutingVisitsCellsBeyondTheSignedSixteenBitLimit()
    {
        var output = RunC(new Dictionary<string, string> { ["retro_route.h"] = Sources()["retro_route.h"] }, """
            #include <stdio.h>
            #include "retro_route.h"
            #define WIDTH 200u
            #define CELLS (WIDTH * WIDTH)
            static unsigned char cells[CELLS], field[RETRO_ROUTE_FIELD_BYTES(CELLS) + 1];
            static unsigned short queue[8];

            int main(void)
            {
                RetroRouteMap map = {cells, WIDTH, WIDTH, 1};
                RetroRoute route = {field, queue, 8, 0, 0, 0, 0};

                field[sizeof field - 1] = 0xA5;
                cells[CELLS - 1] = 1;
                retro_route_begin(&route, &map, 199, 199);
                printf("wall=%u\n", (unsigned)retro_route_next(&route, &map, 199, 199));

                cells[CELLS - 1] = 0;
                retro_route_begin(&route, &map, 199, 199);
                printf("index=%u\n", (unsigned)queue[0]);
                retro_route_spread(&route, &map, 1);
                printf("target=%u\n", (unsigned)retro_route_next(&route, &map, 199, 199));
                printf("left=%u\n", (unsigned)retro_route_next(&route, &map, 198, 199));
                printf("above=%u\n", (unsigned)retro_route_next(&route, &map, 199, 198));
                printf("guard=%d\n", field[sizeof field - 1] == 0xA5);
                return 0;
            }
            """);
        Assert.Equal("5", output["wall"]);
        Assert.Equal("39999", output["index"]);
        Assert.Equal("4", output["target"]);
        Assert.Equal("1", output["left"]);
        Assert.Equal("2", output["above"]);
        Assert.Equal("1", output["guard"]);
    }

    /// <summary>Runs the engine with the keeper standing at its start and reports what the second ghost did.</summary>
    private static Dictionary<string, string> RunEngine(Action<EntityDocument> change)
    {
        var sources = Sources();
        var document = EntityDocument.FromJson(sources["maze.cments"]);
        change(document);
        sources["maze_routes.h"] = MazeRouteExporter.ToHeader(document, Mazes(sources));
        return RunC(sources.Where(file => file.Key.EndsWith(".h", StringComparison.Ordinal)).ToDictionary(), """
            #include <stdio.h>
            #include "maze_engine.h"
            int main(void)
            {
                unsigned char seen = 0, i;
                int frame, walls = 0, caught = 0;
                maze_reset();
                for (frame = 0; frame < 2000 && !caught; ++frame) {
                    maze_tick();
                    if (lives != 3) caught = 1;
                    if (ghost_actor[1].x % 8 || ghost_actor[1].y % 8) continue;
                    if (!maze_free(ghost_actor[1].x / 8, ghost_actor[1].y / 8)) ++walls;
                    for (i = 0; i < maze_routes[1].count; ++i)
                        if (ghost_actor[1].x / 8 == maze_waypoints[0][4 + i].x && ghost_actor[1].y / 8 == maze_waypoints[0][4 + i].y)
                            seen |= (unsigned char)(1 << i);
                    /* Only the second ghost is watched: the first stays at home. */
                    ghost_pause[0] = 200;
                }
                printf("seen=%u\nwalls=%d\ncaught=%d\n", (unsigned)seen, walls, caught);
                return 0;
            }
            """);
    }

    [GameHostFact]
    public void AGhostThatDoesNotChaseWalksItsRouteAroundTheWalls()
    {
        var result = RunEngine(document => document.Patrols[1].Chase = false);
        Assert.Equal("15", result["seen"]);
        Assert.Equal("0", result["walls"]);

        // Without autorouting it walks straight from point to point, through the walls between them.
        var straight = RunEngine(document => (document.Patrols[1].Chase, document.Patrols[1].AutoRoute) = (false, false));
        Assert.Equal("15", straight["seen"]);
        Assert.NotEqual("0", straight["walls"]);
    }

    [GameHostFact]
    public void AChasingGhostLeavesItsRouteForAKeeperInSight()
    {
        Assert.Equal("1", RunEngine(document => document.Patrols[1].VisionRange = 0)["caught"]);
        // Too far to see from its route (the keeper stands 40 pixels below it).
        Assert.Equal("0", RunEngine(document => document.Patrols[1].VisionRange = 16)["caught"]);
        Assert.Equal("1", RunEngine(document => document.Patrols[1].VisionRange = 48)["caught"]);
    }

    private static Dictionary<string, string> RunC(IReadOnlyDictionary<string, string> headers, string program)
    {
        var directory = Directory.CreateTempSubdirectory("maze-route");
        try
        {
            foreach (var (name, text) in headers) File.WriteAllText(Path.Combine(directory.FullName, name), text);
            File.WriteAllText(Path.Combine(directory.FullName, "test.c"), program);
            var exe = Path.Combine(directory.FullName, "test.exe");
            var compile = Run(GameHost.Gcc!, directory.FullName, "-std=c99", "-Wall", "-Wextra", "-Wno-unused-function", "-Wno-unused-variable",
                "-Wno-unused-parameter", "-DRETRO_GRAPHICS=1", "-o", exe, "test.c");
            Assert.True(compile.ExitCode == 0, compile.Output);
            Assert.DoesNotContain("warning", compile.Output);
            var run = Run(exe, directory.FullName);
            Assert.Equal(0, run.ExitCode);
            return run.Output.Split('\n', StringSplitOptions.RemoveEmptyEntries)
                .Select(line => line.TrimEnd('\r').Split('=', 2)).ToDictionary(parts => parts[0], parts => parts[1]);
        }
        finally
        {
            directory.Delete(true);
        }
    }

    private static (int ExitCode, string Output) Run(string file, string directory, params string[] arguments)
    {
        var info = new ProcessStartInfo(file, arguments)
        {
            WorkingDirectory = directory,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
        };
        info.Environment["PATH"] = Path.GetDirectoryName(GameHost.Gcc) + Path.PathSeparator + info.Environment["PATH"];
        using var process = Process.Start(info)!;
        var error = process.StandardError.ReadToEndAsync();
        var output = process.StandardOutput.ReadToEnd();
        Assert.True(process.WaitForExit(60_000), file);
        return (process.ExitCode, output + error.Result);
    }
}
