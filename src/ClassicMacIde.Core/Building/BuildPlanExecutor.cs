using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Building;

/// <summary>Identifies the first failed command, or has no failed command and a zero exit code on success.</summary>
public sealed record BuildPlanResult(ToolCommand? FailedStep, int ExitCode);

/// <summary>Prepares and builds a source project in its existing workspace.</summary>
public sealed class BuildPlanExecutor(IProcessRunner processRunner)
{
    public async Task<BuildPlanResult> ExecuteAsync(
        SourceBuildPlan plan,
        string projectDirectory,
        Action<string, ProcessOutputStream>? reportOutput = null,
        Action? onPrepared = null,
        Action<ToolCommand>? onStepStarting = null,
        CancellationToken cancellationToken = default)
    {
        cancellationToken.ThrowIfCancellationRequested();
        if (!plan.CanBuild)
        {
            throw new InvalidOperationException("Cannot build, missing: " + string.Join("; ", plan.Missing));
        }

        Directory.CreateDirectory(Path.Combine(projectDirectory, "build"));
        foreach (var copy in plan.Copies)
        {
            cancellationToken.ThrowIfCancellationRequested();
            File.Copy(copy.Source, copy.Destination, overwrite: true);
        }

        foreach (var file in plan.Files)
        {
            cancellationToken.ThrowIfCancellationRequested();
            File.WriteAllText(file.Path, file.Content);
        }

        cancellationToken.ThrowIfCancellationRequested();
        onPrepared?.Invoke();
        foreach (var step in plan.Steps)
        {
            cancellationToken.ThrowIfCancellationRequested();
            onStepStarting?.Invoke(step);
            var exitCode = await processRunner.RunAsync(step, reportOutput, cancellationToken).ConfigureAwait(false);
            if (exitCode != 0)
            {
                return new BuildPlanResult(step, exitCode);
            }
        }

        foreach (var action in plan.PostSteps ?? [])
        {
            cancellationToken.ThrowIfCancellationRequested();
            action();
        }

        cancellationToken.ThrowIfCancellationRequested();
        return new BuildPlanResult(null, 0);
    }
}
