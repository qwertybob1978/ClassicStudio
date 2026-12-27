using ClassicMacIde.Core.CodeAssist;

namespace ClassicMacIde.Core.Tests;

/// <summary>Code assistance in C++ files: extraction, completion after "." "-&gt;" "::", signature help and hover.</summary>
public sealed class CppCodeAssistTests
{
    private const string Header = """
        #ifndef PLAYER_HPP
        #define PLAYER_HPP
        namespace game
        {
        const int LIMIT = 9;

        class Entity
        {
          public:
            /** Where it is. */
            int position() const
            {
                return x_;
            }

          protected:
            int x_;
        };

        /* The player of the game. */
        class Player : public Entity
        {
          public:
            enum State { IDLE, RUNNING };
            Player(int lives, int speed);
            ~Player();
            /** Moves by a step. */
            void move(int dx, int dy = 0);
            Entity &target();
            static int count();

          private:
            void hidden_helper();
            int lives_, speed_;
            Entity *target_;
        };
        } // namespace game
        #endif
        """;

    private static CompletionEngine Engine()
    {
        var index = new ProjectSymbolIndex();
        index.UpdateFile("player.hpp", Header);
        return new CompletionEngine(index, platformId: "dos-x86");
    }

    /// <summary>The labels offered at the "|" of the text, indexed as the editor indexes the open file.</summary>
    private static string[] At(string marked, CompletionEngine? engine = null)
    {
        var caret = marked.IndexOf('|');
        var text = marked.Remove(caret, 1);
        engine ??= Engine();
        engine.Index.UpdateFile("main.cpp", text);
        return engine.Complete(text, caret, forced: true, limit: 2000, cpp: true).Select(item => item.Label).ToArray();
    }

    [Fact]
    public void ClassesBasesMembersAndNamespacesAreExtracted()
    {
        var symbols = CppSymbolExtractor.Extract(Header, "player.hpp");
        var player = symbols.Single(s => s.Name == "Player" && s.Kind == CodeSymbolKind.Class);
        Assert.Equal("Entity", player.ReturnType);
        Assert.Equal("game", player.Parent);
        Assert.Equal("The player of the game.", player.Description);
        var move = symbols.Single(s => s.Name == "move");
        Assert.Equal(["int dx", "int dy = 0"], move.Parameters);
        Assert.Equal("Moves by a step.", move.Description);
        Assert.True(symbols.Single(s => s.Name == "speed_").Hidden);
        Assert.False(symbols.Single(s => s.Name == "position").Hidden);
        Assert.Contains(symbols, s => s.Name == "RUNNING" && s.Parent == "Player");
        Assert.Contains(symbols, s => s.Name == "~Player" && s.Parent == "Player");
    }

    [Fact]
    public void MembersAfterDotAndArrowIncludeTheBaseAndLeaveOutPrivate()
    {
        var names = At("void f()\n{\n    game::Player hero(3, 1);\n    hero.|");
        Assert.Contains("move", names);
        Assert.Contains("position", names);
        Assert.DoesNotContain("hidden_helper", names);
        Assert.DoesNotContain("x_", names);
        Assert.DoesNotContain("Player", names);
        Assert.Contains("move", At("void f(game::Player *hero)\n{\n    hero->mo|"));
        Assert.Contains("position", At("void f(const game::Player &hero)\n{\n    hero.target().|"));
    }

    [Fact]
    public void InsideTheClassItsOwnMembersAreOfferedWithoutAnObject()
    {
        var names = At("void game::Player::move(int dx, int dy)\n{\n    |");
        Assert.Contains("lives_", names);
        Assert.Contains("hidden_helper", names);
        Assert.Contains("x_", names);
        Assert.Contains("class", names);
        Assert.Contains("virtual", names);
        Assert.Contains("x_", At("void game::Player::move(int dx, int dy)\n{\n    this->|"));
        Assert.Contains("position", At("void game::Player::move(int dx, int dy)\n{\n    this->target_->pos|"));
        Assert.DoesNotContain("lives_", At("void free_function()\n{\n    liv|"));
    }

    [Fact]
    public void ScopeCompletionListsTheMembersOfAClassOrNamespace()
    {
        var members = At("game::Player::|");
        Assert.Contains("IDLE", members);
        Assert.Contains("count", members);
        var scope = At("game::|");
        Assert.Contains("Player", scope);
        Assert.Contains("LIMIT", scope);
    }

    [Fact]
    public void SignatureHelpKnowsMethodsAndConstructors()
    {
        var engine = Engine();
        var text = "void f(game::Player &hero)\n{\n    hero.move(1, ";
        var method = engine.Signature(text, text.Length, cpp: true)!;
        Assert.Equal("void move(int dx, int dy = 0)", method.Label);
        Assert.Equal(1, method.ActiveParameter);
        var construction = "void f()\n{\n    game::Player hero(";
        Assert.Equal("Player(int lives, int speed)", engine.Signature(construction, construction.Length, cpp: true)!.Label);
    }

    [Fact]
    public void HoverShowsTheMemberOfTheObject()
    {
        var text = "void f(game::Player &hero)\n{\n    hero.position();\n}";
        var info = Engine().QuickInfoAt(text, text.IndexOf("position", StringComparison.Ordinal) + 2, cpp: true)!;
        Assert.Contains("int position() const", info);
        Assert.Contains("Where it is.", info);
    }

    [Fact]
    public void ThePanelsPPApiIsKnownWhenASourceUsesIt()
    {
        const string Start = "#include \"pp/window.hpp\"\nclass Main : public pp::Window\n{\n    void go()\n    {\n        ";
        var engine = Engine();
        Assert.Contains("add", At(Start + "|", engine));
        Assert.Contains("open", At(Start + "this->|", engine));
        Assert.Contains("Button", At(Start + "pp::|", engine));
        Assert.Contains("set_text", At(Start + "pp::Label *label = 0;\n        label->|", engine));
        Assert.Contains("append_number", At(Start + "pp::Text<24> line;\n        line.|", engine));
        Assert.Contains("pp/window.hpp", At("#include \"pp/|", engine));
    }

    [Fact]
    public void CFilesKeepTheirCBehaviour()
    {
        var engine = new CompletionEngine(new ProjectSymbolIndex(), platformId: "dos-x86");
        var names = engine.Complete("cla", 3, forced: true, limit: 500).Select(item => item.Label).ToArray();
        Assert.DoesNotContain("class", names);
        Assert.Contains("class", At("cla|", engine));
    }

    [Fact]
    public void TheRepositoryCppGamesAreUnderstood()
    {
        var root = AppContext.BaseDirectory;
        while (!Directory.Exists(Path.Combine(root, "platforms", "cpp")))
        {
            root = Path.GetDirectoryName(root)!;
        }

        var index = new ProjectSymbolIndex();
        var folder = Path.Combine(root, "platforms", "cpp", "games", "pong-duel");
        index.Refresh(folder);
        var engine = new CompletionEngine(index, platformId: "dos-x86");
        var names = At("#include \"match.hpp\"\nvoid f(const pong::Match &match)\n{\n    match.|", engine);
        Assert.Superset(
            new HashSet<string> { "start", "change", "step", "ball_x", "bat", "points", "ending" }, names.ToHashSet());
        Assert.DoesNotContain("serve", names);
    }
}
