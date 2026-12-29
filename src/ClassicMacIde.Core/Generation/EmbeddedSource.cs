using System.Reflection;

namespace ClassicMacIde.Core.Generation;

internal static class EmbeddedSource
{
    public static Stream Open(Assembly assembly, string logicalName) =>
        assembly.GetManifestResourceStream(logicalName)
        ?? throw new InvalidOperationException($"Embedded source '{logicalName}' was not found in '{assembly.GetName().Name}'.");
}
