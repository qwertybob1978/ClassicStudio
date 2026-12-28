using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core.Tests.Games;

public sealed class FordRulesTests
{
    [Fact]
    public void AllThreeScenariosUseEditableReachableMaps()
    {
        var files = GameTestGames.TemplateSources(FordProjectAssets.Id);
        foreach (var mapName in FordProjectAssets.Maps)
        {
            var map = Assets.HexMap.FromJson(files[mapName]);
            Assert.Empty(Assets.HexPathfinder.CheckMap(map));
            Assert.Equal(8, Assert.Single(map.Scenarios).TurnLimit);
        }

        var changed = new Dictionary<string, string>(files);
        var edited = Assets.HexMap.FromJson(changed[FordProjectAssets.Maps[0]]);
        edited.Terrain[0].MoveCosts[0] = 2;
        changed[FordProjectAssets.Maps[0]] = edited.ToJson();
        FordProjectAssets.AddHeaders(changed, "c64");
        Assert.NotEqual(files["ford_willow_map.h"], changed["ford_willow_map.h"]);
    }

    [Fact]
    public void EndingScriptsReachBothVictoriesAndQuit()
    {
        if (!HasCompiler()) return;
        var plan = GameTestGenerator.ForTemplate(FordProjectAssets.Id);
        var work = Directory.CreateTempSubdirectory("cms-ford-endings-");
        try
        {
            Assert.Equal(3, plan.Scripts.Count);
            var driver = new HostGameTestDriver(plan.Sources, work.FullName);
            foreach (var script in plan.Scripts)
            {
                var result = GameTestRunner.Run(script, driver);
                Assert.True(result.Status == GameTestStatus.Passed, $"{script.Name} {result.Message}");
            }
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    [Fact]
    public void MovementSightCombatAndComputerTurnsFollowTheMapRules()
    {
        if (!HasCompiler()) return;
        var work = Directory.CreateTempSubdirectory("cms-ford-rules-");
        var sources = GameTestGames.TemplateSources(FordProjectAssets.Id);
        try
        {
            var driver = new HostGameTestDriver(sources, work.FullName, """
                #include <assert.h>
                #define main ford_program
                #include "main.c"
                #undef main

                int main(void)
                {
                    FordMap map = ford_maps[0];
                    unsigned char placements[] = { 1, 0, 10, 0, 2, 0, 0,
                        1, 1, 10, 1, 1, 0, 0 };
                    unsigned char terrain[63];
                    unsigned char a, b, d, seen, i, turn, scenario_index;
                    unsigned char origin = 18, stop = 19, behind = 20;
                    map.unit_count = 2;
                    map.placement = placements;
                    map.terrain = terrain;
                    memset(terrain, 0, sizeof(terrain));

                    ford_start(&game, &map);
                    assert(ford_neighbour(&game, 4, 2) == FORD_NONE);
                    assert(ford_neighbour(&game, 10, 2) == 1);
                    assert(ford_neighbour(&game, 10, 3) == 2);
                    for (a = 0; a < game.cells; ++a) {
                        for (d = 0; d < FORD_DIRECTIONS; ++d) {
                            b = ford_neighbour(&game, a, d);
                            if (b == FORD_NONE) continue;
                            assert(ford_distance(&game, a, b) == 1);
                            seen = 0;
                            for (i = 0; i < FORD_DIRECTIONS; ++i) {
                                if (ford_neighbour(&game, b, i) == a) seen = 1;
                            }
                            assert(seen);
                        }
                    }

                    /* A strip of ridges and river makes the controlled hex the only route. */
                    memset(terrain, 3, sizeof(terrain));
                    terrain[origin] = 0;
                    terrain[stop] = 0;
                    terrain[behind] = 0;
                    terrain[10] = 0;
                    ford_reach(&game, 0);
                    assert(game.cost[stop] == 1 && game.cost[behind] == FORD_NONE);
                    map.zones = 0;
                    ford_reach(&game, 0);
                    assert(game.cost[behind] == 2);
                    assert(!ford_move(&game, 0, 10));
                    assert(ford_move(&game, 0, stop));
                    assert(!ford_move(&game, 0, behind));

                    memset(terrain, 0, sizeof(terrain));
                    placements[10] = 2;
                    placements[11] = 2;
                    terrain[stop] = 1;
                    ford_start(&game, &map);
                    assert(!ford_visible(&game, origin, behind));
                    assert(!ford_visible(&game, behind, origin));
                    assert(!ford_attack(&game, 0, 1));
                    terrain[stop] = 0;
                    terrain[behind] = 2;
                    assert(ford_visible(&game, origin, behind));
                    assert(ford_attack(&game, 0, 1));
                    assert(game.units[1].hp == 8);
                    assert(!ford_attack(&game, 0, 1));

                    for (scenario_index = 0; scenario_index < FORD_SCENARIOS; ++scenario_index) {
                        ford_start(&game, &ford_maps[scenario_index]);
                        for (turn = 0; turn < 16 && game.winner == FORD_NONE; ++turn) {
                            for (i = 0; i < game.map->unit_count; ++i) ford_computer(&game, i);
                            ford_end_turn(&game);
                        }
                        assert(game.winner != FORD_NONE);
                    }
                    puts("ending=ok");
                    return 0;
                }
                """);
            var script = new GameTestScript { Name = "rules", Game = FordProjectAssets.Id };
            Assert.Equal("ok", driver.Play(script, 0).Ending);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    private static bool HasCompiler()
    {
        if (HostGameTestDriver.FindGcc() is not null) return true;
        Assert.NotEqual("1", Environment.GetEnvironmentVariable("CMS_REQUIRE_GCC"));
        return false;
    }
}
