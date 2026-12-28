using System.Globalization;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Tests;

internal sealed partial class Cc65GameEvidence(string mapPath, string labelPath)
{
    public string LabelPath { get; } = labelPath;

    public static (ToolCommand Command, Cc65GameEvidence? Evidence) AddTo(ToolCommand command)
    {
        // The build plan also contains packaging and assembler steps. Only the C link is measured.
        var tool = Path.GetFileNameWithoutExtension(command.FileName);
        var args = command.Arguments.ToList();
        var output = args.IndexOf("-o");
        if (!tool.Equals("cl65", StringComparison.OrdinalIgnoreCase) || output < 0 ||
            !args.Any(path => Path.GetExtension(path).Equals(".c", StringComparison.OrdinalIgnoreCase)))
            return (command, null);

        var binary = args[output + 1];
        var mapOption = args.IndexOf("-m");
        var map = mapOption >= 0 ? args[mapOption + 1] : binary + ".map";
        var labels = binary + ".lbl";
        if (mapOption < 0) args.InsertRange(0, ["-m", map]);
        args.InsertRange(0, ["-vm", "-Ln", labels]);
        return (command with { Arguments = args }, new(Path.GetFullPath(map, command.WorkingDirectory),
            Path.GetFullPath(labels, command.WorkingDirectory)));
    }

    public string CheckSize(int? vicMemoryStart)
    {
        if (!File.Exists(mapPath)) throw new InvalidOperationException("cc65 did not write the linker map");
        var map = File.ReadAllText(mapPath);
        var exportStart = map.IndexOf("Exports list by name:", StringComparison.Ordinal);
        var exportEnd = map.IndexOf("Exports list by value:", StringComparison.Ordinal);
        if (exportStart < 0 || exportEnd <= exportStart)
            throw new InvalidOperationException("cc65 linker map has no export table");

        var symbols = Export().Matches(map[exportStart..exportEnd]).ToDictionary(
            match => match.Groups[1].Value, match => Hex(match.Groups[2].Value), StringComparer.Ordinal);
        if (vicMemoryStart is { } ceiling)
        {
            // Some editions place their C stack immediately below their video reservation.
            if (symbols.TryGetValue("__HIMEM__", out var himem) && himem <= ceiling)
                ceiling = himem - Require("__STACKSIZE__");
            var end = Require("__BSS_RUN__") + Require("__BSS_SIZE__");
            if (end > ceiling)
                throw new InvalidOperationException($"BSS reaches ${end - 1:X4}; it must end below ${ceiling:X4}");
            return $"{ceiling - end} bytes before the VIC-II or C stack reservation";
        }

        // Other targets use ld65's target configuration for memory reservations and bank limits.
        // MAIN does not have the same meaning on every target, so only report it as such.
        if (symbols.TryGetValue("__MAIN_START__", out var start) &&
            symbols.TryGetValue("__MAIN_LAST__", out var endOfMain) &&
            symbols.TryGetValue("__MAIN_SIZE__", out var capacity))
        {
            var free = start + capacity - endOfMain;
            if (free < 0) throw new InvalidOperationException($"MAIN exceeds its linker region by {-free} bytes");
            return $"fits linker regions ({free} bytes free in MAIN)";
        }

        return "fits linker regions";

        int Require(string symbol) => symbols.TryGetValue(symbol, out var address)
            ? address : throw new InvalidOperationException($"cc65 linker map is missing {symbol}");
    }

    public int? Label(string name) => File.ReadLines(LabelPath).Select(line => line.Split(' ', StringSplitOptions.RemoveEmptyEntries))
        .Where(parts => parts.Length == 3 && parts[0] == "al" && parts[2] == "." + name)
        .Select(parts => (int?)Hex(parts[1])).FirstOrDefault();

    private static int Hex(string value) => int.Parse(value, NumberStyles.HexNumber, CultureInfo.InvariantCulture);

    [GeneratedRegex(@"\b(__[A-Za-z0-9_]+__)\s+([0-9A-Fa-f]{6})\s+[A-Z]+\b")]
    private static partial Regex Export();
}
