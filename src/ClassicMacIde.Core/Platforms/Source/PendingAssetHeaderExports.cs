namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Keeps the saved documents whose generated outputs still need to reach disk in the current workspace.</summary>
public sealed class PendingAssetHeaderExports
{
    private readonly HashSet<string> _pending = new(StringComparer.OrdinalIgnoreCase);

    public void Refresh(string project, string sourceFolder, string platformId, IEnumerable<string> savedAssets, string? hardwareId = null)
    {
        _pending.UnionWith(savedAssets);
        SavedAssetHeaders.Refresh(project, sourceFolder, platformId, _pending, hardwareId);
        Clear();
    }

    public void Clear() => _pending.Clear();
}
