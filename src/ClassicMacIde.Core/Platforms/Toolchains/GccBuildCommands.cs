namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>The compiler commands and generated inputs for a GCC build.</summary>
internal sealed record GccBuildCommands(
    string ProgramPath, IReadOnlyList<ToolCommand> Steps, IReadOnlyList<BuildFile> Files, IReadOnlyList<string> Missing)
{
    public void AddTo(SourceBuildPlan.BuildActions actions)
    {
        actions.Steps.AddRange(Steps);
        actions.Files.AddRange(Files);
        actions.Missing.AddRange(Missing);
    }

    public const string MissingLvglSources =
        "the LVGL sources of a ClassicStudio checkout (platforms/dos/runtime/third_party/lvgl-v8.3)";
}
