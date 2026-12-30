using System.Security.Cryptography;
using System.Text;

namespace ClassicMacIde.Core.Tests.Snapshots;

internal static class GeneratorRawRecord
{
    internal static void Verify(string name, Func<string, IEnumerable<string>> capture)
    {
        var folder = Environment.GetEnvironmentVariable("CMS_GEN_RAW");
        if (string.IsNullOrWhiteSpace(folder))
        {
            return;
        }

        var work = Directory.CreateTempSubdirectory("cms-gen-raw-");
        try
        {
            var lines = capture(work.FullName).Order(StringComparer.Ordinal).ToArray();
            Assert.NotEmpty(lines);
            var path = Path.Combine(folder, name + ".raw.txt");
            if (!File.Exists(path))
            {
                Directory.CreateDirectory(folder);
                File.WriteAllText(path, string.Join('\n', lines) + "\n", Encoding.UTF8);
                return;
            }

            Assert.Equal(File.ReadAllLines(path), lines);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    internal static string[] Files(string directory, string prefix) =>
        Directory.EnumerateFiles(directory, "*", SearchOption.AllDirectories)
            .Select(path =>
            {
                var relative = Path.GetRelativePath(directory, path).Replace('\\', '/');
                return Bytes($"{prefix}/{relative}", File.ReadAllBytes(path));
            })
            .Order(StringComparer.Ordinal)
            .ToArray();

    internal static string Bytes(string path, byte[] bytes) =>
        FormattableString.Invariant($"{path} {bytes.Length} {Convert.ToHexString(SHA256.HashData(bytes))}");
}
