using System.Text.RegularExpressions;

namespace ClassicMacIde.Core.CodeAssist;

// The C++ side of the completion engine: the class the caret is in, member and scope lists with inheritance and
// access, and name lookup for signature help and hover.
public sealed partial class CompletionEngine
{
    private static readonly string[] CppKeywords =
    [
        "bool", "catch", "class", "const_cast", "delete", "dynamic_cast", "explicit", "false", "friend", "inline", "mutable",
        "namespace", "new", "operator", "private", "protected", "public", "reinterpret_cast", "static_cast", "template",
        "this", "throw", "true", "try", "typeid", "typename", "using", "virtual", "wchar_t",
    ];

    private static readonly Lazy<IReadOnlyList<CodeSymbol>> PanelsPP = new(LoadPanelsPP);

    /// <summary>The public API of PanelsPP, read from the library's own headers (embedded in this assembly).</summary>
    public static IReadOnlyList<CodeSymbol> PanelsPPSymbols => PanelsPP.Value;

    private static IReadOnlyList<CodeSymbol> LoadPanelsPP()
    {
        var assembly = typeof(CompletionEngine).Assembly;
        var symbols = new List<CodeSymbol>();
        foreach (var resource in assembly.GetManifestResourceNames().Where(n => n.StartsWith("PanelsPP/", StringComparison.Ordinal)).Order(StringComparer.Ordinal))
        {
            using var stream = assembly.GetManifestResourceStream(resource)!;
            using var reader = new StreamReader(stream);
            symbols.AddRange(CppSymbolExtractor.Extract(reader.ReadToEnd(), resource["PanelsPP/".Length..]));
        }

        return symbols;
    }

    private static IEnumerable<string> PanelsPPHeaders => PanelsPPSymbols.Select(s => "pp/" + s.Source).Distinct();

    private bool UsesPanelsPP(string text) =>
        Regex.IsMatch(text, @"[<""]pp/|\bPP_PROGRAM\b|\bpp::") || Index.UsesPanelsPP;

    /// <summary>The project's symbols, plus PanelsPP's when the sources use it.</summary>
    private IReadOnlyList<CodeSymbol> CppSymbols(string text)
    {
        var project = Index.Snapshot();
        return UsesPanelsPP(text) ? [.. project, .. PanelsPPSymbols.Where(s => s.Kind != CodeSymbolKind.Macro || !s.Name.EndsWith("_HPP", StringComparison.Ordinal))] : project;
    }

    // ---- where the caret is ----

    /// <summary>
    /// The class whose body or member function surrounds the position: from <c>class X {</c> or <c>X::name(...) {</c>.
    /// Null outside a class.
    /// </summary>
    public static string? EnclosingClass(string text, int caret)
    {
        var clean = ProjectSymbolIndex.StripCommentsAndStrings(text[..Math.Clamp(caret, 0, text.Length)]);
        var heads = new Stack<string>();
        var start = 0;
        for (var i = 0; i < clean.Length; i++)
        {
            if (clean[i] == '{')
            {
                heads.Push(clean[start..i]);
                start = i + 1;
            }
            else if (clean[i] == '}')
            {
                heads.TryPop(out _);
                start = i + 1;
            }
            else if (clean[i] == ';')
            {
                start = i + 1;
            }
        }

        foreach (var head in heads)
        {
            var outside = Regex.Match(head, @"([A-Za-z_]\w*)(?:<[^<>]*>)?::~?[A-Za-z_]\w*\s*\(");
            if (outside.Success)
            {
                return outside.Groups[1].Value;
            }

            var inside = Regex.Match(head, @"\b(?:class|struct)\s+([A-Za-z_]\w*)\s*(?::(?!:)[^()]*)?$");
            if (inside.Success)
            {
                return inside.Groups[1].Value;
            }
        }

        return null;
    }

    /// <summary>A class and its bases, nearest first.</summary>
    private static List<string> Lineage(IReadOnlyList<CodeSymbol> symbols, string type)
    {
        var result = new List<string> { type };
        for (var i = 0; i < result.Count && i < 32; i++)
        {
            var bases = symbols.Where(s => s.Kind == CodeSymbolKind.Class && s.Name == result[i])
                .SelectMany(s => s.ReturnType.Split(',', StringSplitOptions.RemoveEmptyEntries));
            result.AddRange(bases.Where(b => !result.Contains(b)).ToList());
        }

        return result;
    }

    /// <summary>The members of a class and its bases; a derived member hides a base member of the same name.</summary>
    private static IEnumerable<CodeSymbol> CppMembers(IReadOnlyList<CodeSymbol> symbols, string type, bool inside)
    {
        var seen = new HashSet<string>(StringComparer.Ordinal);
        foreach (var owner in Lineage(symbols, type))
        {
            foreach (var member in symbols.Where(s => s.Parent == owner && (s.Kind is CodeSymbolKind.Member or CodeSymbolKind.EnumConstant)))
            {
                // Constructors and destructors are not picked from a list.
                if (member.Name != owner && !member.Name.StartsWith('~') && !member.Name.StartsWith("operator", StringComparison.Ordinal)
                    && (inside || !member.Hidden) && seen.Add(member.Name))
                {
                    yield return member;
                }
            }
        }
    }

    private static string? CppTypeName(string declared)
    {
        var plain = declared;
        for (var previous = string.Empty; previous != plain;)
        {
            previous = plain;
            plain = Regex.Replace(plain, @"<[^<>]*>", " ");
        }

        var words = Regex.Matches(plain, @"[A-Za-z_]\w*").Select(m => m.Value)
            .Where(w => w is not ("const" or "static" or "extern" or "volatile" or "struct" or "union" or "enum" or "unsigned" or "signed" or "virtual" or "inline" or "mutable" or "class" or "typename"))
            .ToArray();
        return words.Length == 0 ? null : words[^1];
    }

    /// <summary>The type of a name: a local or parameter before the caret, else a member of the class, else a global.</summary>
    private static string? CppTypeOfName(IReadOnlyList<CodeSymbol> symbols, string text, int caret, string name)
    {
        var clean = ProjectSymbolIndex.StripCommentsAndStrings(text[..Math.Clamp(caret, 0, text.Length)]);
        var declaration = Regex.Matches(clean,
            $@"(?<type>[A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)*(?:\s*<[^;(){{}}]*>)?)(?:\s*[\*&]\s*|\s+)(?:const\s+)?\b{Regex.Escape(name)}\b\s*(?:\[[^\]]*\])?\s*[;,=\)\(]");
        foreach (var match in declaration.Cast<Match>().Reverse())
        {
            var type = CppTypeName(match.Groups["type"].Value);
            if (type is not null && type is not ("return" or "else" or "case" or "new" or "delete"))
            {
                return type;
            }
        }

        var enclosing = EnclosingClass(text, caret);
        var member = enclosing is null ? null : CppMembers(symbols, enclosing, true).FirstOrDefault(s => s.Name == name);
        member ??= symbols.FirstOrDefault(s => s.Name == name && s.Kind == CodeSymbolKind.Variable);
        return member is null ? null : CppTypeName(member.ReturnType);
    }

    /// <summary>The type of an expression such as <c>this-&gt;view.title()</c> or <c>items[2].name</c>.</summary>
    private static string? CppTypeOfExpression(IReadOnlyList<CodeSymbol> symbols, string text, int caret, string expression)
    {
        for (var previous = string.Empty; previous != expression;)
        {
            previous = expression;
            expression = Regex.Replace(expression, @"\[[^\[\]]*\]|\([^()]*\)|<[^<>]*>(?=\s*(?:\.|->|::|$))", string.Empty);
        }

        var parts = Regex.Split(expression, @"\.|->").Select(p => p.Trim()).Where(p => p.Length > 0).ToArray();
        if (parts.Length == 0)
        {
            return null;
        }

        var head = CppTypeName(parts[0]) ?? parts[0];
        string? type;
        if (head == "this")
        {
            type = EnclosingClass(text, caret);
        }
        else
        {
            // A variable, or a call of a function of this class or a free function.
            type = CppTypeOfName(symbols, text, caret, head);
            type ??= symbols.Where(s => s.Name == head && s.Kind == CodeSymbolKind.Function).Select(s => CppTypeName(s.ReturnType)).FirstOrDefault();
        }

        for (var i = 1; i < parts.Length && type is not null; i++)
        {
            var member = CppMembers(symbols, type, true).FirstOrDefault(s => s.Name == parts[i]);
            type = member is null ? null : CppTypeName(member.ReturnType);
        }

        return type;
    }

    /// <summary>The expression that ends right before a "." or "->", including calls, indexes and template arguments.</summary>
    private static string ExpressionBefore(string text, int end)
    {
        var at = end;
        while (at > 0)
        {
            var c = text[at - 1];
            if (c is ')' or ']')
            {
                var open = c == ')' ? '(' : '[';
                var depth = 0;
                while (at > 0)
                {
                    at--;
                    depth += text[at] == c ? 1 : text[at] == open ? -1 : 0;
                    if (depth == 0)
                    {
                        break;
                    }
                }
            }
            else if (char.IsLetterOrDigit(c) || c is '_' or '.')
            {
                at--;
            }
            else if ((c == '>' && at >= 2 && text[at - 2] == '-') || (c == ':' && at >= 2 && text[at - 2] == ':'))
            {
                at -= 2;
            }
            else
            {
                break;
            }
        }

        return text[at..end];
    }

    // ---- completion ----

    private IEnumerable<CompletionItem> CppMemberItems(string text, int caret, CompletionContext context)
    {
        var symbols = CppSymbols(text);
        var type = CppTypeOfExpression(symbols, text, caret, context.MemberExpression ?? string.Empty);
        if (type is null)
        {
            foreach (var member in symbols.Where(s => s.Kind == CodeSymbolKind.Member && !s.Hidden).DistinctBy(s => s.Name))
            {
                yield return Item(member, $"Member of {member.Parent}.", 1);
            }

            yield break;
        }

        var inside = EnclosingClass(text, caret) is { } own && Lineage(symbols, own).Contains(type);
        foreach (var member in CppMembers(symbols, type, inside).Where(m => m.Kind == CodeSymbolKind.Member))
        {
            yield return Item(member, member.Description.Length > 0 ? member.Description : $"Member of {member.Parent}.", 14);
        }
    }

    private IEnumerable<CompletionItem> ScopeItems(string text, int caret, CompletionContext context)
    {
        var symbols = CppSymbols(text);
        var scope = CppTypeName(context.MemberExpression ?? string.Empty);
        if (scope is null)
        {
            yield break;
        }

        var inside = EnclosingClass(text, caret) is { } own && Lineage(symbols, own).Contains(scope);
        var owners = Lineage(symbols, scope);
        foreach (var symbol in symbols.Where(s => owners.Contains(s.Parent) && (inside || !s.Hidden)).DistinctBy(s => s.Name))
        {
            if (symbol.Name != symbol.Parent && !symbol.Name.StartsWith('~') && symbol.Kind != CodeSymbolKind.Macro)
            {
                yield return Item(symbol, symbol.Description.Length > 0 ? symbol.Description : $"In {symbol.Parent}.", 14);
            }
        }
    }

    private static CompletionItem Item(CodeSymbol symbol, string documentation, double weight) =>
        new(symbol.Name, symbol.Name, symbol.Kind, symbol.Signature, documentation, weight, "project", symbol);

    // ---- lookup ----

    /// <summary>
    /// What the name at <paramref name="nameStart"/> means in C++: a member of the object or scope written before it,
    /// else a member of the surrounding class, else a global of the project, PanelsPP or the platform. A class name
    /// that is being called gives its constructor.
    /// </summary>
    private CodeSymbol? LookupCpp(string text, int nameStart, string name, bool called)
    {
        var symbols = CppSymbols(text);
        var before = nameStart;
        while (before > 0 && text[before - 1] is ' ' or '\t')
        {
            before--;
        }

        CodeSymbol? found = null;
        if (before >= 1 && (text[before - 1] == '.' || (before >= 2 && text.Substring(before - 2, 2) == "->")))
        {
            var operatorStart = text[before - 1] == '.' ? before - 1 : before - 2;
            var type = CppTypeOfExpression(symbols, text, nameStart, ExpressionBefore(text, operatorStart));
            return type is null
                ? symbols.FirstOrDefault(s => s.Name == name && s.Kind == CodeSymbolKind.Member)
                : CppMembers(symbols, type, true).FirstOrDefault(s => s.Name == name);
        }

        if (before >= 2 && text.Substring(before - 2, 2) == "::")
        {
            var scope = CppTypeName(ExpressionBefore(text, before - 2));
            found = scope is null ? null : symbols.FirstOrDefault(s => s.Name == name && s.Parent == scope && s.Name != s.Parent);
        }
        else if (EnclosingClass(text, nameStart) is { } own)
        {
            found = CppMembers(symbols, own, true).FirstOrDefault(s => s.Name == name);
        }

        found ??= symbols.Where(s => s.Name == name && s.Kind != CodeSymbolKind.Member && s.Kind != CodeSymbolKind.Namespace)
            .OrderBy(s => s.Kind == CodeSymbolKind.Function ? 0 : 1).FirstOrDefault();
        if (found is null && called)
        {
            // "Rect bounds(" declares an object: show the constructor of its type.
            var declared = Regex.Match(text[..before], @"([A-Za-z_]\w*)(?:\s*<[^;(){}]*>)?$").Groups[1].Value;
            found = symbols.FirstOrDefault(s => s.Name == declared && s.Kind == CodeSymbolKind.Class);
        }

        if (found is { Kind: CodeSymbolKind.Class } && called)
        {
            return symbols.Where(s => s.Kind == CodeSymbolKind.Member && s.Parent == found.Name && s.Name == found.Name)
                .OrderByDescending(s => s.Parameters.Count).FirstOrDefault() ?? found;
        }

        return found
            ?? External.FirstOrDefault(s => s.Name == name)
            ?? SymbolCatalog.Find(PlatformId, name)
            ?? symbols.FirstOrDefault(s => s.Name == name);
    }
}
