using System.Reflection;

namespace ClassicMacIde.Core.Generation;

internal static class EmbeddedSource
{
    public static Stream Open(Assembly assembly, string logicalName) =>
        assembly.GetManifestResourceStream(logicalName)
        ?? throw new InvalidOperationException($"Embedded source '{logicalName}' was not found in '{assembly.GetName().Name}'.");

    public static string ReadText(Assembly assembly, string logicalName)
    {
        using var stream = Open(assembly, logicalName);
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
