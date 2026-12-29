using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Tests.Building;

public sealed class BuildPlanExecutorTests : IDisposable
{
    private readonly DirectoryInfo _project = Directory.CreateTempSubdirectory("cms-build-");

    [Fact]
    public async Task PreparesFilesAndRunsCommandsAndPostStepsInOrder()
    {
        var source = Path.Combine(_project.FullName, "template");
        var build = Path.Combine(_project.FullName, "build");
        var copy = Path.Combine(build, "copy");
        var generated = Path.Combine(build, "generated");
        File.WriteAllText(source, "template");
        var compile = new ToolCommand("compiler", ["file with spaces"], _project.FullName,
            new Dictionary<string, string> { ["CONFIG"] = "value" }, generated);
        var package = new ToolCommand("packager", [], build);
        var events = new List<string>();
        var lines = new List<(string, ProcessOutputStream)>();
        using var cancellation = new CancellationTokenSource();
        var runner = new FakeProcessRunner((command, report, token) =>
        {
            Assert.Equal(cancellation.Token, token);
            events.Add(command.FileName);
            report?.Invoke(command.FileName, ProcessOutputStream.StandardOutput);
            return 0;
        });
        var plan = new SourceBuildPlan(
            [new(source, copy)], [new(generated, "input")], [compile, package], Path.Combine(build, "program"), "emulator", [],
            [() => events.Add("post 1"), () => events.Add("post 2")]);

        var result = await new BuildPlanExecutor(runner).ExecuteAsync(
            plan, _project.FullName,
            (line, stream) => lines.Add((line, stream)),
            onPrepared: () =>
            {
                Assert.Equal("template", File.ReadAllText(copy));
                Assert.Equal("input", File.ReadAllText(generated));
                events.Add("prepared");
            },
            onStepStarting: step => events.Add("starting " + step.FileName),
            cancellationToken: cancellation.Token);

        Assert.Null(result.FailedStep);
        Assert.Equal(0, result.ExitCode);
        Assert.Collection(runner.Commands, step => Assert.Same(compile, step), step => Assert.Same(package, step));
        Assert.Equal(["prepared", "starting compiler", "compiler", "starting packager", "packager", "post 1", "post 2"], events);
        Assert.Equal([("compiler", ProcessOutputStream.StandardOutput), ("packager", ProcessOutputStream.StandardOutput)], lines);
    }

    [Fact]
    public async Task ReportsFirstFailureAndSkipsTheRemainingSteps()
    {
        var compile = new ToolCommand("compiler", [], _project.FullName);
        var link = new ToolCommand("linker", [], _project.FullName);
        var package = new ToolCommand("packager", [], _project.FullName);
        var ranPostStep = false;
        var plan = new SourceBuildPlan([], [], [compile, link, package], "program", null, [], [() => ranPostStep = true]);
        var runner = new FakeProcessRunner((command, _, _) => command == link ? 7 : 0);

        var result = await new BuildPlanExecutor(runner).ExecuteAsync(plan, _project.FullName);

        Assert.Same(link, result.FailedStep);
        Assert.Equal(7, result.ExitCode);
        Assert.Equal([compile, link], runner.Commands);
        Assert.False(ranPostStep);
    }

    [Fact]
    public async Task CancellationSkipsPostSteps()
    {
        using var cancellation = new CancellationTokenSource();
        var ranPostStep = false;
        var plan = new SourceBuildPlan([], [], [new("compiler", [], _project.FullName)], "program", null, [],
            [() => ranPostStep = true]);
        var runner = new FakeProcessRunner((_, _, _) =>
        {
            cancellation.Cancel();
            return 0;
        });

        await Assert.ThrowsAnyAsync<OperationCanceledException>(() =>
            new BuildPlanExecutor(runner).ExecuteAsync(plan, _project.FullName, cancellationToken: cancellation.Token));

        Assert.False(ranPostStep);
    }

    public void Dispose() => _project.Delete(recursive: true);

    private sealed class FakeProcessRunner(Func<ToolCommand, Action<string, ProcessOutputStream>?, CancellationToken, int> run)
        : IProcessRunner
    {
        public List<ToolCommand> Commands { get; } = [];

        public Task<int> RunAsync(
            ToolCommand command,
            Action<string, ProcessOutputStream>? reportOutput,
            CancellationToken cancellationToken)
        {
            Commands.Add(command);
            return Task.FromResult(run(command, reportOutput, cancellationToken));
        }
    }
}
