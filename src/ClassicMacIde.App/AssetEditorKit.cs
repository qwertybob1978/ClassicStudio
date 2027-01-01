using System.IO;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using Microsoft.Win32;

namespace ClassicMacIde.App;

/// <summary>What the Mesh, Generator and Config editors share: choosing a file, exporting C and the size budget of the set.</summary>
internal static class AssetEditorKit
{
    internal static string? PickAsset(IEditorHost host, string title, string extension)
    {
        var dialog = new OpenFileDialog
        {
            Title = title,
            Filter = $"{title}|*{extension}|All files|*.*",
            DefaultExt = extension.Split(';')[0],
            InitialDirectory = host.AssetsDirectory ?? host.ProjectFolder ?? "",
        };
        return dialog.ShowDialog(host.Window) == true ? dialog.FileName : null;
    }

    internal static void WriteExport(IEditorHost host, string stem, (string Header, string Source) pair, TextBlock status, int bytes, params string[] runtime)
    {
        if (host.ProjectFolder is not { } project) { status.Text = "Open a game project first."; return; }
        var directory = Path.Combine(project, host.SourceFolder);
        Directory.CreateDirectory(directory);
        foreach (var file in runtime)
        {
            var path = Path.Combine(directory, file);
            if (!File.Exists(path)) File.WriteAllText(path, EditorAssetExport.RuntimeFile(file));
        }
        File.WriteAllText(Path.Combine(directory, stem + ".h"), pair.Header);
        File.WriteAllText(Path.Combine(directory, stem + ".c"), pair.Source);
        host.RefreshProjectTree();
        status.Text = $"Exported {stem}.h and {stem}.c. {EditorAssetExport.SizeLine(bytes, host.AssetPlatformId)}.";
    }

    internal static IEnumerable<string> Files(IEditorHost host, string extension)
    {
        if (host.AssetsDirectory is { } folder && Directory.Exists(folder))
            return Directory.EnumerateFiles(folder, "*" + extension, SearchOption.AllDirectories);
        return [];
    }

    internal static void CheckAssetSet(IEditorHost host, string extension, string? openPath, string name, int bytes, bool meshTable = false)
    {
        var includesMesh = meshTable;
        var total = bytes;
        var kinds = new[] { MeshDocument.FileExtension, GeneratorDocument.FileExtension, ConfigDocument.FileExtension };
        foreach (var kind in kinds)
            foreach (var path in Files(host, kind).Where(p => !string.Equals(p, openPath, StringComparison.OrdinalIgnoreCase)))
            {
                if (kind == MeshDocument.FileExtension)
                {
                    if (!MeshDocument.Supports(host.AssetPlatformId, host.HardwareId)) continue;
                    includesMesh = true;
                }
                var (otherName, size) = kind switch
                {
                    MeshDocument.FileExtension => ReadMesh(path),
                    GeneratorDocument.FileExtension => ReadGenerator(path),
                    _ => ReadConfig(path),
                };
                if (kind == extension && otherName == name)
                    throw new InvalidDataException($"The asset name '{name}' is also used in {Path.GetFileName(path)}.");
                total += size;
            }
        if (includesMesh) total += 512;
        if (total > EditorAssetExport.StaticBudget(host.AssetPlatformId))
            throw new InvalidDataException(EditorAssetExport.SizeLine(total, host.AssetPlatformId) + " for this asset set exceeds the target budget.");

        static (string, int) ReadMesh(string path) { var d = MeshDocument.Load(path); return (d.Name, d.StaticBytes()); }
        static (string, int) ReadGenerator(string path) { var d = GeneratorDocument.Load(path); return (d.Name, d.StaticBytes()); }
        static (string, int) ReadConfig(string path) { var d = ConfigDocument.Load(path); return (d.Name, d.StaticBytes()); }
    }
}
