using System.Globalization;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>
/// The boot loader of a Commodore 128 cartridge (Magic Desk 128, 16 KB banks) that fills the REU and starts a cc65 program:
/// it copies the data (the manual) into the REU by DMA straight from the cartridge ROM, copies the program to $1C01 and
/// calls it. Without an REU it writes a message on both screens and stops.
/// </summary>
public static class ReuCartridge
{
    public const int BankSize = 0x4000;

    /// <summary>The REU address the data is put at (dualscreen.h).</summary>
    public const int ReuDataAddress = 0x010000;

    /// <summary>The REU address of the bitmap manual pages (dualscreen.c).</summary>
    public const int BitmapManualAddress = 0x040000;

    /// <summary>
    /// The ca65 source of the cartridge image: bank 0 holds the loader, the data starts at bank 1 and the program follows it at
    /// the next bank boundary. <paramref name="programPath"/> is the .prg cl65 writes (its two byte load address is skipped).
    /// </summary>
    public static string C128Loader(string programPath, byte[] data, byte[]? second = null, int secondAddress = 0)
    {
        ArgumentNullException.ThrowIfNull(data);
        // Each data bank is one DMA to its own REU address: the second block (bitmap manual pages) lies elsewhere.
        var addresses = new List<int>();
        var blocks = new List<(byte[] Bytes, int Banks)>();
        void Add(byte[] bytes, int address)
        {
            var count = Math.Max(1, (bytes.Length + BankSize - 1) / BankSize);
            blocks.Add((bytes, count));
            addresses.AddRange(Enumerable.Range(0, count).Select(bank => address + (bank * BankSize)));
        }

        Add(data, ReuDataAddress);
        if (second is not null) Add(second, secondAddress);
        var dataBanks = addresses.Count;
        var programBank = 1 + dataBanks;
        var middle = string.Join(',', addresses.Select(address => (address >> 8) & 0xFF));
        var high = string.Join(',', addresses.Select(address => address >> 16));
        var loader = SourceTemplate.Render("c128_reu_loader.s", new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["DATA_BANKS"] = dataBanks.ToString(CultureInfo.InvariantCulture),
            ["PROGRAM_BANK"] = programBank.ToString(CultureInfo.InvariantCulture),
            ["REU_MIDDLE"] = middle,
            ["REU_HIGH"] = high,
            ["BANK_SIZE"] = BankSize.ToString(CultureInfo.InvariantCulture),
        }, includeFinalLineEnding: true);
        var text = new CodeWriter("\n").Append(loader);
        for (var block = 0; block < blocks.Count; block++)
        {
            var (bytes, count) = blocks[block];
            text.AppendInvariant($"data{block}:\n");
            for (var at = 0; at < bytes.Length; at += 32)
            {
                text.Append("    .byte ").AppendLine(string.Join(',', bytes.Skip(at).Take(32).Select(b => b.ToString(CultureInfo.InvariantCulture))));
            }

            text.AppendInvariant($"    .res {count * BankSize} - (* - data{block}), $FF\n");
        }
        text.AppendInvariant($"program:\n    .incbin \"{programPath.Replace('\\', '/')}\", 2\nprogram_end:\n");
        return text.ToString();
    }

    /// <summary>The image of the assembled loader as a .crt file (padded to whole banks).</summary>
    public static byte[] C128Crt(string name, byte[] image)
    {
        ArgumentNullException.ThrowIfNull(image);
        var count = Math.Max(1, (image.Length + BankSize - 1) / BankSize);
        var banks = Enumerable.Range(0, count).Select(bank =>
        {
            var part = new byte[BankSize];
            Array.Fill(part, (byte)0xFF);
            var at = bank * BankSize;
            Array.Copy(image, at, part, 0, Math.Min(BankSize, image.Length - at));
            return part;
        }).ToArray();
        return CrtWriter.C128MagicDesk(name, banks);
    }
}
