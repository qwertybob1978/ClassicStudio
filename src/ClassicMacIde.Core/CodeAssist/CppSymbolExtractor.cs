using System.Text.RegularExpressions;

namespace ClassicMacIde.Core.CodeAssist;

/// <summary>
/// The declarations of a C++ source or header, for code assistance: namespaces, classes with their bases, member
/// functions and data with their access, enum constants, free functions, variables and typedefs. It reads declarations
/// only and is not a compiler: it does not expand macros, instantiate templates or resolve overloads. Names are filed
/// under the simple name of their namespace or class (<see cref="CodeSymbol.Parent"/>).
/// </summary>
public static partial class CppSymbolExtractor
{
    private sealed record Token(string Text, int Start)
    {
        public bool IsName => char.IsLetter(Text[0]) || Text[0] == '_';
    }

    [GeneratedRegex(@"[A-Za-z_]\w*|\d[\w.]*|::|->|""""|''|\S")]
    private static partial Regex TokenPattern();

    [GeneratedRegex(@"^[ \t]*#(?:[^\n\\]|\\.)*(?:\\\r?\n(?:[^\n\\]|\\.)*)*", RegexOptions.Multiline)]
    private static partial Regex Preprocessor();

    public static IReadOnlyList<CodeSymbol> Extract(string text, string source)
    {
        var symbols = new List<CodeSymbol>();
        // Macros are the same in C and C++.
        symbols.AddRange(ProjectSymbolIndex.ExtractC(text, source).Where(symbol => symbol.Kind == CodeSymbolKind.Macro));
        var clean = Preprocessor().Replace(ProjectSymbolIndex.StripCommentsAndStrings(text), m => new string(' ', m.Length));
        // The text of string literals is blanked by now, so each literal is one token.
        clean = Regex.Replace(clean, "\"[^\"\n]*\"", m => "\"\"".PadRight(m.Length));
        var tokens = TokenPattern().Matches(clean).Select(m => new Token(m.Value, m.Index)).ToList();
        var parser = new Parser(tokens, clean, text, source, symbols);
        var at = 0;
        while (at < tokens.Count)
        {
            parser.Scope(ref at, string.Empty, isClass: false, hidden: false);
        }

        return symbols;
    }

    private sealed class Parser(List<Token> tokens, string clean, string original, string source, List<CodeSymbol> symbols)
    {
        /// <summary>Reads declarations up to the closing brace of the scope.</summary>
        public void Scope(ref int at, string scope, bool isClass, bool hidden)
        {
            var head = new List<Token>();
            while (at < tokens.Count)
            {
                var token = tokens[at];
                switch (token.Text)
                {
                    case "}":
                        at++;
                        return;
                    case "public" or "protected" or "private" when isClass && head.Count == 0 && at + 1 < tokens.Count && tokens[at + 1].Text == ":":
                        hidden = token.Text != "public";
                        at += 2;
                        continue;
                    case "(":
                        var close = Matching(at, "(", ")");
                        head.AddRange(tokens.GetRange(at, close - at + 1));
                        at = close + 1;
                        continue;
                    case ";":
                        Declaration(head, scope, isClass, hidden);
                        head.Clear();
                        at++;
                        continue;
                    case "{":
                        if (Block(ref at, head, scope, isClass, hidden))
                        {
                            head.Clear();
                        }

                        continue;
                    default:
                        head.Add(token);
                        at++;
                        continue;
                }
            }
        }

        private int Matching(int open, string left, string right)
        {
            var depth = 0;
            for (var i = open; i < tokens.Count; i++)
            {
                if (tokens[i].Text == left)
                {
                    depth++;
                }
                else if (tokens[i].Text == right && --depth == 0)
                {
                    return i;
                }
            }

            return tokens.Count - 1;
        }

        /// <summary>Handles a brace; returns true when it ended the declaration.</summary>
        private bool Block(ref int at, List<Token> head, string scope, bool isClass, bool hidden)
        {
            var words = WithoutTemplate(head);
            var first = words.Count > 0 ? words[0].Text : string.Empty;
            var hasParen = words.Any(t => t.Text == "(");
            if (first == "namespace")
            {
                var name = words.Count > 1 ? words[1].Text : string.Empty;
                if (name.Length > 0)
                {
                    Add(name, CodeSymbolKind.Namespace, $"namespace {name}", head, scope, false);
                }

                at++;
                Scope(ref at, name.Length > 0 ? name : scope, isClass: false, hidden: false);
                return true;
            }

            if (first == "extern" && words.Count == 2 && words[1].Text == "\"\"")
            {
                at++;
                Scope(ref at, scope, isClass, hidden);
                return true;
            }

            var kind = words.FirstOrDefault(t => t.Text is "class" or "struct" or "union" or "enum")?.Text;
            if (kind is not null && !hasParen)
            {
                var index = words.FindIndex(t => t.Text == kind);
                var name = index + 1 < words.Count && words[index + 1].IsName ? words[index + 1].Text : string.Empty;
                if (kind == "enum")
                {
                    var close = Matching(at, "{", "}");
                    Enumeration(at + 1, close, name, scope, head, hidden);
                    at = close + 1;
                }
                else
                {
                    var bases = string.Join(",", BaseNames(words, index));
                    if (name.Length > 0)
                    {
                        Add(name, CodeSymbolKind.Class, $"{kind} {name}{(bases.Length > 0 ? " : " + bases : string.Empty)}", head, scope, hidden, returnType: bases);
                    }

                    at++;
                    Scope(ref at, name.Length > 0 ? name : scope, isClass: true, hidden: kind == "class");
                }

                // A variable or typedef name may follow before the ';'.
                if (first == "typedef" && at < tokens.Count && tokens[at].IsName)
                {
                    Add(tokens[at].Text, CodeSymbolKind.Typedef, $"typedef {kind} {name} {tokens[at].Text}", head, scope, hidden, returnType: name);
                }

                while (at < tokens.Count && tokens[at].Text is not (";" or "}"))
                {
                    at++;
                }

                if (at < tokens.Count && tokens[at].Text == ";")
                {
                    at++;
                }

                return true;
            }

            var body = Matching(at, "{", "}");
            at = body + 1;
            if (hasParen && !words.Any(t => t.Text == "="))
            {
                Function(head, scope, isClass, hidden);
                return true;
            }

            return false; // an initializer: the declaration goes on to its ';'
        }

        private static IEnumerable<string> BaseNames(List<Token> words, int kind)
        {
            var colon = words.FindIndex(kind, t => t.Text == ":");
            if (colon < 0)
            {
                yield break;
            }

            string? last = null;
            var depth = 0;
            for (var i = colon + 1; i < words.Count; i++)
            {
                var text = words[i].Text;
                depth += text == "<" ? 1 : text == ">" ? -1 : 0;
                if (text == "," && depth == 0 && last is not null)
                {
                    yield return last;
                    last = null;
                }
                else if (depth == 0 && words[i].IsName && text is not ("public" or "private" or "protected" or "virtual"))
                {
                    last = text;
                }
            }

            if (last is not null)
            {
                yield return last;
            }
        }

        private void Enumeration(int from, int to, string tag, string scope, List<Token> head, bool hidden)
        {
            if (tag.Length > 0)
            {
                Add(tag, CodeSymbolKind.Enum, $"enum {tag}", head, scope, hidden);
            }

            var expectName = true;
            var depth = 0;
            for (var i = from; i < to; i++)
            {
                var text = tokens[i].Text;
                depth += text == "(" ? 1 : text == ")" ? -1 : 0;
                if (expectName && tokens[i].IsName)
                {
                    var end = i + 1;
                    while (end < to && tokens[end].Text != ",")
                    {
                        end++;
                    }

                    var signature = Slice(tokens[i], tokens[end - 1]);
                    Add(text, CodeSymbolKind.EnumConstant, signature, [tokens[i]], scope, hidden, returnType: tag,
                        description: tag.Length > 0 ? $"Constant of enum {tag}." : "Enum constant.");
                    expectName = false;
                }
                else if (text == "," && depth == 0)
                {
                    expectName = true;
                }
            }
        }

        /// <summary>Drops a leading <c>template &lt;...&gt;</c>.</summary>
        private static List<Token> WithoutTemplate(List<Token> head)
        {
            if (head.Count < 2 || head[0].Text != "template" || head[1].Text != "<")
            {
                return head;
            }

            var depth = 0;
            for (var i = 1; i < head.Count; i++)
            {
                depth += head[i].Text == "<" ? 1 : head[i].Text == ">" ? -1 : 0;
                if (depth == 0)
                {
                    return head.GetRange(i + 1, head.Count - i - 1);
                }
            }

            return head;
        }

        private void Declaration(List<Token> head, string scope, bool isClass, bool hidden)
        {
            var words = WithoutTemplate(head);
            if (words.Count < 2 || words[0].Text is "friend" or "using" or "return" || words[0].Text == "extern" && words[1].Text == "\"\"" && words.Count == 2)
            {
                return;
            }

            if (words.Count == 2 && words[0].Text is "class" or "struct" or "union" or "enum")
            {
                return; // a forward declaration
            }

            var paren = words.FindIndex(t => t.Text == "(");
            var equals = words.FindIndex(t => t.Text == "=");
            if (words[0].Text == "typedef")
            {
                var pointer = paren >= 0 && paren + 2 < words.Count && words[paren + 1].Text == "*" ? words[paren + 2] : null;
                var alias = pointer ?? words.LastOrDefault(t => t.IsName);
                if (alias is not null)
                {
                    var target = words.Skip(1).FirstOrDefault(t => t.IsName && t.Text is not ("const" or "unsigned" or "signed" or "struct"));
                    Add(alias.Text, CodeSymbolKind.Typedef, Slice(words[0], words[^1]), head, scope, hidden, returnType: target?.Text ?? string.Empty);
                }

                return;
            }

            if (paren >= 0 && (equals < 0 || paren < equals || words.Any(t => t.Text == "operator")))
            {
                Function(head, scope, isClass, hidden);
                return;
            }

            Variables(words, head, scope, isClass, hidden);
        }

        private void Variables(List<Token> words, List<Token> head, string scope, bool isClass, bool hidden)
        {
            // Split at the commas between declarators (not those of template arguments or array sizes).
            var parts = new List<List<Token>> { new() };
            var depth = 0;
            foreach (var token in words)
            {
                depth += token.Text is "<" or "[" or "(" ? 1 : token.Text is ">" or "]" or ")" ? -1 : 0;
                if (token.Text == "," && depth <= 0)
                {
                    parts.Add([]);
                }
                else
                {
                    parts[^1].Add(token);
                }
            }

            var type = string.Empty;
            for (var p = 0; p < parts.Count; p++)
            {
                var part = parts[p];
                var end = part.FindIndex(t => t.Text is "=" or "[" or ":");
                var name = part.Take(end < 0 ? part.Count : end).LastOrDefault(t => t.IsName);
                if (name is null)
                {
                    continue;
                }

                if (p == 0)
                {
                    var before = part.TakeWhile(t => t != name).ToList();
                    if (before.Count == 0)
                    {
                        return;
                    }

                    while (before.Count > 1 && before[^1].Text is "*" or "&")
                    {
                        before.RemoveAt(before.Count - 1);
                    }

                    type = Slice(before[0], before[^1]);
                }

                var signature = $"{type} {Slice(name, part[^1])}";
                if (p == 0 && words.Count > 0)
                {
                    signature = Slice(part[0], part[^1]);
                }

                Add(name.Text, isClass ? CodeSymbolKind.Member : CodeSymbolKind.Variable, signature, head, scope, hidden, returnType: type);
            }
        }

        private void Function(List<Token> head, string scope, bool isClass, bool hidden)
        {
            var words = WithoutTemplate(head);
            var paren = words.FindIndex(t => t.Text == "(");
            if (paren <= 0)
            {
                return;
            }

            // operator(), operator== and friends.
            var op = words.FindIndex(t => t.Text == "operator");
            if (op >= 0 && op + 1 == paren && paren + 2 < words.Count && words[paren + 1].Text == ")")
            {
                paren += 2;
            }

            var nameAt = op >= 0 ? op : paren - 1;
            var name = op >= 0 ? Slice(words[op], words[paren - 1]) : words[nameAt].Text;
            var depth = 0;
            var close = -1;
            for (var i = paren; i < words.Count; i++)
            {
                depth += words[i].Text == "(" ? 1 : words[i].Text == ")" ? -1 : 0;
                if (depth == 0)
                {
                    close = i;
                    break;
                }
            }

            if (close < 0)
            {
                return;
            }

            if (paren + 1 < close && words[paren + 1].Text == "*")
            {
                // A pointer to a function.
                var pointer = words[paren + 2];
                Add(pointer.Text, isClass ? CodeSymbolKind.Member : CodeSymbolKind.Variable, Slice(words[0], words[^1]), head, scope, hidden);
                return;
            }

            var start = nameAt;
            var destructor = start > 0 && words[start - 1].Text == "~";
            if (destructor)
            {
                name = "~" + name;
                start--;
            }

            if (op < 0 && !words[nameAt].IsName)
            {
                return;
            }

            if (start > 0 && words[start - 1].Text == "::")
            {
                return; // defined outside its class, which declares it
            }

            var returnType = start == 0 ? string.Empty : Slice(words[0], words[start - 1]);
            returnType = Regex.Replace(returnType, @"^(?:(?:virtual|static|inline|explicit)\s+)+|^(?:virtual|static|inline|explicit)$|^extern\s+""[^""]*""\s*", string.Empty).Trim();
            var arguments = close > paren + 1 ? Slice(words[paren + 1], words[close - 1]) : string.Empty;
            var parameters = CodeSymbol.SplitParameters(arguments);
            var variadic = parameters.Count > 0 && parameters[^1] == "...";
            if (variadic)
            {
                parameters = parameters.Take(parameters.Count - 1).ToArray();
            }

            var constant = close + 1 < words.Count && words[close + 1].Text == "const" ? " const" : string.Empty;
            var signature = $"{returnType} {name}({arguments}){constant}".Trim();
            Add(name, isClass ? CodeSymbolKind.Member : CodeSymbolKind.Function, signature, head, scope, hidden, parameters, returnType, variadic);
        }

        /// <summary>The source text from one token to another, on one line.</summary>
        private string Slice(Token from, Token to) =>
            Regex.Replace(clean[from.Start..(to.Start + to.Text.Length)], @"\s+", " ").Trim();

        private void Add(
            string name, CodeSymbolKind kind, string signature, List<Token> head, string scope, bool hidden,
            IReadOnlyList<string>? parameters = null, string returnType = "", bool variadic = false, string? description = null) =>
            symbols.Add(new CodeSymbol(
                name, kind, signature, description ?? (head.Count > 0 ? CommentBefore(head[0].Start) : string.Empty), source,
                parameters ?? [], returnType, scope, variadic, hidden));

        /// <summary>The comment that ends just before a declaration, as one line.</summary>
        private string CommentBefore(int offset)
        {
            var end = Math.Min(offset, original.Length);
            while (end > 0 && char.IsWhiteSpace(original[end - 1]))
            {
                end--;
            }

            if (end >= 2 && original[end - 1] == '/' && original[end - 2] == '*')
            {
                var open = original.LastIndexOf("/*", end - 2, StringComparison.Ordinal);
                return open < 0 ? string.Empty : Regex.Replace(original[(open + 2)..(end - 2)], @"\s*\n\s*\*?\s*", " ").Trim(' ', '*', '\r', '\n');
            }

            var lineStart = end == 0 ? 0 : original.LastIndexOf('\n', end - 1) + 1;
            var line = original[lineStart..end].Trim();
            return line.StartsWith("//", StringComparison.Ordinal) ? line.TrimStart('/', ' ') : string.Empty;
        }
    }
}
