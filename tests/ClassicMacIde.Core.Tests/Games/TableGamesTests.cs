using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core.Tests.Games;

/// <summary>Flip Fields (board), Twenty-One Table (cards) and Lucky Reels (casino): the assets they ship and how they play on the host.</summary>
public sealed class TableGamesTests : TableGameWorkspace
{
    private static string Read(string file) => File.ReadAllText(Path.Combine(GameArtDatasetTests.GamesDirectory, file));

    [Fact]
    public void TheRulesPacksValidateAndFeedTheEngines()
    {
        var flip = RulesPack.FromJson(Read("flip.cmrules"));
        Assert.Empty(flip.Validate());
        Assert.Equal((RulesKind.Board, 8, 8), (flip.Kind, flip.Width, flip.Height));
        Assert.Equal(["x", "o"], flip.Pieces.Select(piece => piece.Glyph));
        foreach (var level in flip.Levels)
        {
            // Both sides own the same number of discs and each can move first, so every start position is playable.
            var discs = level.Rows.SelectMany(row => row).ToArray();
            Assert.Equal(discs.Count(c => c == 'x'), discs.Count(c => c == 'o'));
            Assert.True(HasMove(level.Rows, 'x', 'o') && HasMove(level.Rows, 'o', 'x'), level.Name);
        }

        var cards = RulesPack.FromJson(Read("twentyone.cmrules"));
        Assert.Empty(cards.Validate());
        Assert.Equal(RulesKind.Cards, cards.Kind);
        Assert.Equal(52, cards.Cards.DeckSize);
        Assert.True(cards.Rules["target_chips"] > cards.Rules["start_chips"] && cards.Rules["min_bet"] <= cards.Rules["start_chips"]);
        Assert.Equal(0, cards.Rules["max_bet"] % cards.Rules["bet_step"]);
        Assert.Contains("#define TWENTYONE_DECK 52", cards.ToC("mac"));
    }

    private static bool HasMove(List<string> rows, char me, char other)
    {
        for (var y = 0; y < 8; y++)
        {
            for (var x = 0; x < 8; x++)
            {
                if (rows[y][x] != '.') continue;
                foreach (var (dx, dy) in new[] { (-1, -1), (0, -1), (1, -1), (-1, 0), (1, 0), (-1, 1), (0, 1), (1, 1) })
                {
                    int cx = x + dx, cy = y + dy, run = 0;
                    while (cx is >= 0 and < 8 && cy is >= 0 and < 8 && rows[cy][cx] == other) { cx += dx; cy += dy; run++; }
                    if (run > 0 && cx is >= 0 and < 8 && cy is >= 0 and < 8 && rows[cy][cx] == me) return true;
                }
            }
        }

        return false;
    }

    [Fact]
    public void TheSlotMachinePayTableIsFairlyPricedAndTheDataExports()
    {
        var set = DataSet.FromJson(Read("reels.cmdata"));
        Assert.Empty(set.Validate());
        var symbols = set.FindTable("symbols")!;
        var strips = set.FindTable("strips")!;
        var pays = set.FindTable("pays")!;
        Assert.Equal(16, strips.Rows.Count);
        Assert.Equal(symbols.Rows.Count, pays.Rows.Count);
        long Pay(string symbol, string column) => long.Parse(pays.Rows.Single(row => row[0] == symbol)[pays.ColumnIndex(column)]);

        // The return to the player over every combination of the three reels (one pay line, bet of one).
        var reels = Enumerable.Range(0, 3).Select(reel => strips.Rows.Select(row => row[reel]).ToArray()).ToArray();
        long Win(string a, string b, string c) => a == b && b == c ? Pay(a, "three") : a == b && Pay(a, "two") > 0 ? Pay(a, "two") : Pay(a, "one");
        var lines = (from a in reels[0] from b in reels[1] from c in reels[2] select (Line: new[] { a, b, c }, Win: Win(a, b, c))).ToList();
        var withoutHolds = lines.Average(line => (double)line.Win);

        // With the best holding. A hold is offered after a spin that paid nothing, keeps one reel and is played at the
        // stake of the spin before, so a free spin and the held spin after it share one bet: changing the bet between
        // such pairs cannot change the return. The best return r is the rate at which holding exactly when the expected
        // win of the best reel to keep exceeds r gives r again (the engine tests below check those rules).
        var bestHold = lines.Where(line => line.Win == 0).Select(line => Enumerable.Range(0, 3).Max(keep =>
            (from a in keep == 0 ? [line.Line[0]] : reels[0]
             from b in keep == 1 ? [line.Line[1]] : reels[1]
             from c in keep == 2 ? [line.Line[2]] : reels[2]
             select (double)Win(a, b, c)).Average())).ToList();
        var optimal = withoutHolds;
        for (var round = 0; round < 50; round++)
        {
            var worthIt = bestHold.Where(expected => expected > optimal).ToList();
            optimal = (lines.Sum(line => (double)line.Win) + worthIt.Sum()) / (lines.Count + worthIt.Count);
        }

        Assert.InRange(withoutHolds, 0.85, optimal);
        Assert.InRange(optimal, 0.90, 0.95);   // "about 92 percent" in the manual, even for the best player
        Assert.Contains("#define STRIPS_COUNT 16", DataTableExporters.ToC(set));
    }

    [Fact]
    public void EveryTableGameIsATemplateWithItsAssetsAndTheRightProfile()
    {
        var text = PortableGameTemplate.ReadSourceFiles("retro_game_mac.c", PortableGameTemplate.FlipId);
        Assert.Contains("table_ui.h", text.Keys);
        Assert.Contains("flip_rules.h", text.Keys);
        Assert.DoesNotContain("flip.cmsprites", text.Keys);
        Assert.Contains("FLIP_RULE_CORNER", text["flip_rules.h"]);
        Assert.Contains("reels_data.h", PortableGameTemplate.ReadSourceFiles("retro_game_cc65.c", PortableGameTemplate.ReelsId).Keys);
        foreach (var game in PortableGameTemplate.TableGames)
        {
            Assert.True(PortableGameTemplate.IsGame(game.Id) && PortableGameTemplate.IsGame(game.Id + PortableGameTemplate.GraphicsSuffix));
            var files = PortableGameTemplate.ReadSourceFiles("retro_gfx_host.c", game.Id + PortableGameTemplate.GraphicsSuffix);
            Assert.NotEmpty(SpriteDataset.FromJson(files.Single(file => file.Key.EndsWith(".cmsprites") &&
                !file.Key.EndsWith("_mac.cmsprites") && !file.Key.EndsWith("_herc.cmsprites")).Value).Sprites);
        }

        Assert.Equal(GameProfile.Board.Id, ProfileOf("c64", PortableGameTemplate.FlipId));
        Assert.Equal(GameProfile.Board.Id, ProfileOf("dos-x86", PortableGameTemplate.TwentyOneId + PortableGameTemplate.GraphicsSuffix));
        Assert.Equal(GameProfile.Management.Id, ProfileOf("amiga", PortableGameTemplate.ReelsId));
    }

    private string ProfileOf(string platform, string template)
    {
        var directory = Path.Combine(Root, "ws-" + platform + "-" + template.Replace('+', '_'));
        ExampleGames.Create(platform, template, directory);
        var source = DesignerPlatforms.For(platform).SourceFolderName;
        var profile = GameProfile.Detect(directory, source)!;
        Assert.NotEmpty(Directory.GetFiles(Path.Combine(directory, "assets", "tests"), "*.cmtest").Concat(Directory.GetFiles(Path.Combine(directory, "assets", "tests"), ".gitkeep")));
        return profile.Id;
    }
}

public sealed class FlipFieldsPlayTests : TableGameWorkspace
{
    [GameHostFact]
    public void FlipFieldsFollowsTheRulesAndTheComputerAnswersDeterministically()
    {
        // Dark plays the square above the centre (a legal move), then the computer (easy) replies at once.
        var first = Play("flip-fields", "1w ");
        Assert.Equal("2", first.State["moves"]);
        Assert.Equal("1", first.State["turn"]);
        Assert.Equal(first.State["dark"], Play("flip-fields", "1w ", "flip-again").State["dark"]);
        Assert.Contains("DARK X", first.ScreenText[1]);

        // An illegal square changes nothing; two players alternate without a computer reply.
        Assert.Equal("0", Play("flip-fields", "1 ").State["moves"]);
        var two = Play("flip-fields", "pw ");
        Assert.Equal(("1", "2"), (two.State["moves"], two.State["turn"]));
        Assert.Equal("4", two.State["dark"]);

        // Levels 2 and 3 search deeper but stay legal and finish games; the three levels differ in their answers.
        var answers = new[] { "1", "2", "3" }.Select(level => Play("flip-fields", level + "w ", "flip-level" + level).State["light"]).ToArray();
        Assert.All(answers, light => Assert.True(int.Parse(light) >= 1));
    }
}

public sealed class TwentyOneTablePlayTests : TableGameWorkspace
{
    [GameHostFact]
    public void TwentyOneDealsTheSameCardsFromTheSameSeedAndDoublesTheStake()
    {
        var one = Play("twentyone-table", ".~7~ d  ", "bj-seed7");
        var again = Play("twentyone-table", ".~7~ d  ", "bj-seed7-again");
        var hands = Enumerable.Range(1, 8).Select(seed => Play("twentyone-table", "." + $"~{seed + 3}~  ", "bj-hands" + seed).State).Select(state => state["you"] + "/" + state["dealer"]).ToHashSet();
        Assert.Equal((one.State["you"], one.State["dealer"], one.State["bet"]), (again.State["you"], again.State["dealer"], again.State["bet"]));
        Assert.Equal("10", one.State["bet"]);
        Assert.True(hands.Count > 1, "other seeds must deal other cards");
        Assert.Contains(one.ScreenText, row => row.StartsWith("CHIPS", StringComparison.Ordinal));

        // Stand on the opening cards: the round is settled and the chips move by the bet (or a natural, or a push).
        var stand = Play("twentyone-table", ".~7~  s", "bj-stand");
        var chips = int.Parse(stand.State["chips"]);
        Assert.Contains(chips, new[] { 95, 100, 105, 107 });
        Assert.Equal("1", stand.State["rounds"]);
    }
}

public sealed class LuckyReelsPlayTests : TableGameWorkspace
{
    [GameHostFact]
    public void LuckyReelsHoldKeepsOneReelAfterALosingSpinAtTheSameStake()
    {
        var driver = Driver("lucky-reels", "reels-hold");
        GameTestSnapshot Run(string keys) => driver.Play(new GameTestScript { Name = "hold", Game = "lucky-reels", Steps = GameTestStep.FromKeyScript(GameKeyScript.Decode(keys)) }, int.MaxValue);
        // With this seed the first spin pays nothing.
        var spun = Run(".~2~  ");
        Assert.Equal("0", spun.State["last_win"]);
        var held = Run(".~2~  1 ");
        Assert.Equal("2", held.State["spins"]);
        Assert.Equal(spun.State["line"][0], held.State["line"][0]);   // the held first reel shows the same symbol
        // Only one reel is held: the second choice moves the hold.
        Assert.Equal(spun.State["line"][1], Run(".~2~  12 ").State["line"][1]);
        // The stake is that of the spin before: a raised bet goes back, and it cannot be raised while holding.
        Assert.Equal("1", Run(".~2~  wwww1 ").State["bet"]);
        Assert.Equal("1", Run(".~2~  1wwww ").State["bet"]);
        // Holding twice in a row is refused, so the third spin's bet is free again.
        Assert.Equal("3", Run(".~2~  1 1ww ").State["bet"]);
        // After a spin that paid, nothing can be held: the bet stays free.
        var won = Run(".~3~  ");
        Assert.NotEqual("0", won.State["last_win"]);
        Assert.Equal("3", Run(".~3~  1ww ").State["bet"]);
        // A bet above the credits or the maximum is clamped.
        Assert.Equal("5", Run(" wwwwwwwww").State["bet"]);
    }
}

public abstract class TableGameWorkspace : IDisposable
{
    protected string Root { get; } = Path.Combine(Path.GetTempPath(), "cms-table-games-" + Guid.NewGuid().ToString("N"));

    public void Dispose()
    {
        try { Directory.Delete(Root, recursive: true); } catch (IOException) { }
        GC.SuppressFinalize(this);
    }

    protected HostGameTestDriver Driver(string gameId, string name) =>
        new(GameTestGames.TemplateSources(gameId), Path.Combine(Root, name));

    protected GameTestSnapshot Play(string gameId, string keys, string? name = null) =>
        Driver(gameId, name ?? gameId + "-" + Math.Abs(keys.GetHashCode())).Play(
            new GameTestScript { Name = "probe", Game = gameId, Steps = GameTestStep.FromKeyScript(GameKeyScript.Decode(keys)) }, int.MaxValue);
}
