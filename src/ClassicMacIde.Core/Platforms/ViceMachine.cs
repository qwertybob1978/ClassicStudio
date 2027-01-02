namespace ClassicMacIde.Core.Platforms;

/// <summary>
/// Configuration for a platform that runs in a VICE program of its own. The arguments are made from the profile id and
/// the program path.
/// </summary>
internal sealed record ViceMachine(string PlatformId, string Executable, Func<string, string, string[]> Arguments);
