using ClassicMacIde.Core.Platforms;
using ClassicMacIde.Core.Testing;

namespace ClassicMacIde.Core.Tests;

public sealed class CodeReviewTests
{
    [Fact]
    public void ReviewStandsWhereThereIsNoDesigner()
    {
        var without = EditorLayout.From([EditorIds.Sprites]);
        Assert.True(CodeReview.Applies(without, ProjectKind.Game));
        Assert.False(CodeReview.Applies(without, ProjectKind.Sound));
        Assert.False(CodeReview.Applies(EditorLayout.From([EditorIds.Designer]), ProjectKind.Application));
    }

    [Fact]
    public void TheSketchReadsWindowsLabelsAndText()
    {
        var items = CodeReview.Sketch(new Dictionary<string, string>
        {
            ["app.c"] = "void f(void) { w = dwm_open(\"Clock\", 200, 80); dwm_label(w, 6, 12, \"Time\"); /* puts(\"no\"); */ puts(\"Bye\\n\"); }",
        });
        Assert.Equal(["window", "label", "text"], items.Select(item => item.Kind));
        Assert.Equal((6, 12), (items[1].X, items[1].Y));
        Assert.Equal("Bye", items[2].Text);
    }

    [Fact]
    public void CEscapesThatARegexDoesNotKnowAreTolerated()
    {
        var items = CodeReview.Sketch(new Dictionary<string, string> { ["a.c"] = "void f(void) { puts(\"A\\pB\\x41\\\"C\"); }" });
        Assert.Equal("AB\"C", Assert.Single(items).Text);
    }

    [Fact]
    public void APlainProgramShowsWhatItPrints()
    {
        var folder = Directory.CreateTempSubdirectory("cms-review-").FullName;
        try
        {
            File.WriteAllText(Path.Combine(folder, "main.c"), "#include <stdio.h>\nint main(void) { puts(\"Hello, review\"); return 0; }\n");
            var result = CodeReview.Render(folder, Path.Combine(folder, "work"));
            if (HostGameTestDriver.FindGcc() is null) Assert.Equal(ReviewMethod.Sketch, result.Method);
            else Assert.Contains("Hello, review", result.Output);
        }
        finally
        {
            Directory.Delete(folder, recursive: true);
        }
    }

    [Fact]
    public void AGraphicsGameDrawsAFrame()
    {
        if (HostGameTestDriver.FindGcc() is null) return;
        var folder = Directory.CreateTempSubdirectory("cms-review-").FullName;
        try
        {
            var amiga = DesignerPlatforms.For("amiga");
            GameWorkspace.CreateProject(amiga, Platforms.Source.PortableGameTemplate.MazeId,
                amiga.TargetProfiles.Single(item => item.Id == "amiga-1200"), Path.Combine(folder, "maze.cmideproj"));
            var result = CodeReview.Render(Path.Combine(folder, "src"), Path.Combine(folder, "work"));
            Assert.True(result.Method == ReviewMethod.Frame, string.Join(" ", result.Notes));
            Assert.True(new FileInfo(result.PicturePath!).Length > 500);
        }
        finally
        {
            Directory.Delete(folder, recursive: true);
        }
    }
}
