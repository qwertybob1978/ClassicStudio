using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Basic;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Tests.Basic;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class IndependentEmitterRawSnapshotTests
{
    private static readonly string[] BasicBackends = ["dos", "stdio"];

    [Fact]
    public void RetroBasicBuildStagesKeepGeneratedCAndHeaders()
    {
        GeneratorRawRecord.Verify("retrobasic-stage", root =>
        {
            var records = new List<string>();
            foreach (var fixture in Directory.GetFiles(ConformanceTests.Folder, "*.bas").Order(StringComparer.Ordinal))
            {
                RecordBasicStage(root, Path.GetFileNameWithoutExtension(fixture), File.ReadAllText(fixture), records);
            }

            RecordBasicStage(root, "boundaries", """
                DIM byteValue AS BYTE
                byteValue = 255
                PRINT -32768; 32767; byteValue
                PRINT "quote ""and"" slash\"
                """, records);
            RecordBasicStage(root, "empty", string.Empty, records);
            return records;
        });
    }

    private static void RecordBasicStage(string root, string name, string input, List<string> records)
    {
        // A stable source path keeps the #line directives identical in both recordings.
        var project = Path.Combine(ConformanceTests.Folder, "raw-inputs", name);
        var sources = new DiskBasicFiles(new Dictionary<string, string>(StringComparer.Ordinal)
        {
            [BasicFrontEnd.MainPath(project)] = input,
        });
        var analysis = BasicFrontEnd.Analyze(project, BasicTargets.For("dos-x86", ""), sources);
        Assert.True(analysis.Program is not null, name + ": " + string.Join("\n", analysis.Diagnostics));

        foreach (var backend in BasicBackends)
        {
            var stage = Path.Combine(root, name, backend);
            BasicBuild.WriteStage(stage, BasicBuild.Translate(analysis.Program, backend));
            records.AddRange(GeneratorRawRecord.Files(Path.Combine(stage, "src"), $"{name}/{backend}"));
        }
    }

    [Theory]
    [InlineData(false)]
    [InlineData(true)]
    public void DataTableExportsKeepNumbersStringsAndEmptyRows(bool alternateNegativeSign)
    {
        GeneratorRawRecord.Verify(alternateNegativeSign ? "data-table-alternate-sign" : "data-table-headers", _ =>
        {
            var original = CultureInfo.CurrentCulture;
            var culture = (CultureInfo)CultureInfo.InvariantCulture.Clone();
            if (alternateNegativeSign) culture.NumberFormat.NegativeSign = "~";
            CultureInfo.CurrentCulture = culture;
            try
            {
                var set = DataSet.CreateSample();
                var limits = new DataTable
                {
                    Name = "limits",
                    Columns =
                    [
                        new() { Name = "small", Type = DataColumnType.Int8 },
                        new() { Name = "medium", Type = DataColumnType.Int16 },
                        new() { Name = "large", Type = DataColumnType.Int32 },
                        new() { Name = "unsignedValue", Type = DataColumnType.UInt32 },
                        new() { Name = "message", Type = DataColumnType.String, StringLength = 24 },
                    ],
                    Rows =
                    [
                        ["-128", "-32768", "-2147483648", "4294967295", "quote \"\\?\r\n\té"],
                        ["127", "32767", "2147483647", "0", ""],
                    ],
                };
                set.Tables.Add(limits);
                set.Tables.Add(new DataTable
                {
                    Name = "empty",
                    Columns = [new() { Name = "name", Type = DataColumnType.String }, new() { Name = "value", Type = DataColumnType.Int16 }],
                });

                return
                [
                    Record("default.h", DataTableExporters.ToC(set)),
                    Record("dos.h", DataTableExporters.ToC(set, DataCExportOptions.For("dos-x86"))),
                    Record("selected.h", DataTableExporters.ToC(set, new DataCExportOptions(UseConst: false), ["limits", "empty"])),
                    Record("no-tables.h", DataTableExporters.ToC(new DataSet())),
                    Record("limits-template.r", DataTableExporters.ToMacTemplate(set, "limits", -128)),
                    Record("limits-data.r", DataTableExporters.ToMacResourceData(set, "limits", "TEST", -128)),
                    Record("limits.csv", DataTableExporters.ToCsv(limits)),
                ];
            }
            finally
            {
                CultureInfo.CurrentCulture = original;
            }
        });
    }

    private static string Record(string file, string content) => GeneratorRawRecord.Bytes(file, Encoding.UTF8.GetBytes(content));
}
