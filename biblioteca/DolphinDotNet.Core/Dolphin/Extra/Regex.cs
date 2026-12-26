#pragma warning disable CS0436
using System.Collections;
using System.Collections.Generic;
using System.Text;
namespace System.Text.RegularExpressions;

[Flags] public enum RegexOptions { None = 0, IgnoreCase = 1, Multiline = 2, ExplicitCapture = 4, Compiled = 8, Singleline = 16, IgnorePatternWhitespace = 32, RightToLeft = 64, ECMAScript = 256, CultureInvariant = 512 }
public class Capture
{
    internal string source;
    internal Capture(string source, int index, int length) { this.source = source; Index = index; Length = length; }
    public int Index { get; }
    public int Length { get; }
    public string Value => source.Substring(Index, Length);
    public override string ToString() => Value;
}
public class Group : Capture
{
    internal Group(string source, int index, int length, bool success) : base(source, index, length) { Success = success; }
    public bool Success { get; }
}
public class GroupCollection
{
    private readonly Group[] groups; private readonly List<string> names;
    internal GroupCollection(Group[] groups, List<string> names) { this.groups = groups; this.names = names; }
    public int Count => groups.Length;
    public Group this[int index] => index >= 0 && index < groups.Length ? groups[index] : new Group("", 0, 0, false);
    public Group this[string name]
    {
        get
        {
            for (int i = 1; i < groups.Length; i++) if (names[i] == name) return groups[i];
            return int.TryParse(name, out int number) ? this[number] : new Group("", 0, 0, false);
        }
    }
}
public class Match : Group
{
    private readonly Regex? regex;
    internal Match(Regex? regex, string source, int index, int length, bool success, GroupCollection groups) : base(source, index, length, success) { this.regex = regex; Groups = groups; }
    public GroupCollection Groups { get; }
    public Match NextMatch() => regex == null || !Success ? this : regex.Match(source, Length == 0 ? Index + 1 : Index + Length);
}
public class MatchCollection : IEnumerable<Match>
{
    private readonly List<Match> items;
    internal MatchCollection(List<Match> items) { this.items = items; }
    public int Count => items.Count;
    public virtual Match this[int index] => items[index];
    public IEnumerator GetEnumerator() => items.GetEnumerator();
    IEnumerator<Match> IEnumerable<Match>.GetEnumerator() => items.GetEnumerator();
}
/// <summary>Motor propio con vuelta atras: cubre lo habitual (clases, grupos, alternativas, repeticiones, anclas y miradas).</summary>
public class Regex
{
    private enum Kind { Char, Any, Set, Start, End, Boundary, NotBoundary, Open, Close, Back, Split, Jump, Loop, Look, Accept }
    private sealed class Node
    {
        public Kind Kind; public char C; public List<Node>? Items; public List<Node>? Other; public int Min, Max, Index; public bool Lazy, Negate, Behind;
        public string? Ranges; public string? Classes;
    }
    private readonly string pattern; private readonly RegexOptions options; private int at; private readonly List<string> names = new List<string> { "0" }; private readonly Node root;
    public Regex(string pattern) : this(pattern, RegexOptions.None) { }
    public Regex(string pattern, RegexOptions options)
    {
        this.pattern = pattern; this.options = options; root = Alternation();
        if (at < pattern.Length) throw new ArgumentException("Patron no valido: " + pattern);
    }
    public override string ToString() => pattern;
    // Una rama es Split(Items, Other); una secuencia es Jump(Items).
    private Node Alternation()
    {
        var left = Sequence();
        while (at < pattern.Length && pattern[at] == '|') { at++; var right = Sequence(); left = new Node { Kind = Kind.Split, Items = new List<Node> { left }, Other = new List<Node> { right } }; }
        return left;
    }
    private Node Sequence()
    {
        var items = new List<Node>();
        while (at < pattern.Length && pattern[at] != '|' && pattern[at] != ')')
        {
            if ((options & RegexOptions.IgnorePatternWhitespace) != 0 && pattern[at] <= ' ') { at++; continue; }
            var atom = Atom();
            while (at < pattern.Length && Quantifier(out int min, out int max)) { bool lazy = at < pattern.Length && pattern[at] == '?'; if (lazy) at++; atom = new Node { Kind = Kind.Loop, Items = new List<Node> { atom }, Min = min, Max = max, Lazy = lazy }; }
            items.Add(atom);
        }
        return new Node { Kind = Kind.Jump, Items = items };
    }
    private bool Quantifier(out int min, out int max)
    {
        min = 0; max = int.MaxValue; char c = pattern[at];
        if (c == '*') { at++; return true; }
        if (c == '+') { at++; min = 1; return true; }
        if (c == '?') { at++; max = 1; return true; }
        if (c != '{') return false;
        int p = at + 1, first = 0, digits = 0; while (p < pattern.Length && pattern[p] >= '0' && pattern[p] <= '9') { first = first * 10 + pattern[p++] - '0'; digits++; }
        if (digits == 0 || p >= pattern.Length) return false;
        min = max = first;
        if (pattern[p] == ',') { p++; max = 0; digits = 0; while (p < pattern.Length && pattern[p] >= '0' && pattern[p] <= '9') { max = max * 10 + pattern[p++] - '0'; digits++; } if (digits == 0) max = int.MaxValue; }
        if (p >= pattern.Length || pattern[p] != '}') return false;
        at = p + 1; return true;
    }
    private Node Atom()
    {
        char c = pattern[at++];
        switch (c)
        {
            case '.': return new Node { Kind = Kind.Any };
            case '^': return new Node { Kind = Kind.Start };
            case '$': return new Node { Kind = Kind.End };
            case '[': return ReadSet();
            case '(': return Grouping();
            case '\\': return Escape();
            default: return new Node { Kind = Kind.Char, C = Fold(c) };
        }
    }
    private Node Grouping()
    {
        var node = new Node { Kind = Kind.Jump, Index = -1 };
        if (at + 1 < pattern.Length && pattern[at] == '?')
        {
            at++; char c = pattern[at++];
            if (c == ':') { }
            else if (c == '=' || c == '!') { node.Kind = Kind.Look; node.Negate = c == '!'; }
            else if (c == '<' && (pattern[at] == '=' || pattern[at] == '!')) { node.Kind = Kind.Look; node.Behind = true; node.Negate = pattern[at++] == '!'; }
            else if (c == '<' || c == '\'' || c == 'P') { if (c == 'P') at++; int start = at; while (pattern[at] != '>' && pattern[at] != '\'') at++; node.Index = names.Count; names.Add(pattern.Substring(start, at - start)); at++; }
            else throw new NotSupportedException("Grupo no cubierto en " + pattern);
        }
        else if ((options & RegexOptions.ExplicitCapture) == 0) { node.Index = names.Count; names.Add(node.Index.ToString()); }
        var inner = Alternation();
        if (at >= pattern.Length || pattern[at++] != ')') throw new ArgumentException("Falta ) en " + pattern);
        if (node.Kind == Kind.Look) { node.Items = new List<Node> { inner }; return node; }
        node.Items = node.Index < 0 ? new List<Node> { inner } : new List<Node> { new Node { Kind = Kind.Open, Index = node.Index }, inner, new Node { Kind = Kind.Close, Index = node.Index } };
        return node;
    }
    private Node Escape()
    {
        char c = pattern[at++];
        if (c == 'b') return new Node { Kind = Kind.Boundary };
        if (c == 'B') return new Node { Kind = Kind.NotBoundary };
        if (c == 'A') return new Node { Kind = Kind.Start, Negate = true };
        if (c == 'z' || c == 'Z') return new Node { Kind = Kind.End, Negate = true };
        if (c >= '1' && c <= '9') return new Node { Kind = Kind.Back, Index = c - '0' };
        if (c == 'k') { int start = ++at; while (pattern[at] != '>') at++; string name = pattern.Substring(start, at++ - start); for (int i = 1; i < names.Count; i++) if (names[i] == name) return new Node { Kind = Kind.Back, Index = i }; }
        if (IsClass(c)) return new Node { Kind = Kind.Set, Ranges = "", Classes = ClassName(c) };
        return new Node { Kind = Kind.Char, C = Fold(Plain(c)) };
    }
    private static bool IsClass(char c) => c == 'd' || c == 'D' || c == 'w' || c == 'W' || c == 's' || c == 'S' || c == 'p' || c == 'P';
    // \p{L} y parecidos se guardan como la inicial de su categoria.
    private string ClassName(char c)
    {
        if (c != 'p' && c != 'P') return c.ToString();
        int start = at + 1; while (pattern[at] != '}') at++; string name = pattern.Substring(start, at++ - start);
        string kind = name[0] == 'L' ? "l" : name[0] == 'N' ? "d" : name[0] == 'P' ? "q" : name[0] == 'Z' ? "s" : "w";
        return c == 'p' ? kind : kind.ToUpperInvariant();
    }
    private char Plain(char c)
    {
        switch (c)
        {
            case 'n': return '\n'; case 'r': return '\r'; case 't': return '\t'; case 'f': return '\f'; case 'v': return '\v'; case '0': return '\0'; case 'e': return '\u001b';
            case 'x': return Hex(2); case 'u': return Hex(4); default: return c;
        }
    }
    private char Hex(int count) { int value = 0; for (int i = 0; i < count; i++) { char c = pattern[at++]; value = value * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10); } return (char)value; }
    private Node ReadSet()
    {
        var node = new Node { Kind = Kind.Set }; var ranges = new StringBuilder(); string classes = "";
        if (pattern[at] == '^') { node.Negate = true; at++; }
        for (bool first = true; pattern[at] != ']' || first; first = false)
        {
            char c = pattern[at++];
            if (c == '\\') { c = pattern[at++]; if (IsClass(c)) { classes += ClassName(c); continue; } c = c == 'b' ? '\b' : Plain(c); }
            char last = c;
            if (pattern[at] == '-' && pattern[at + 1] != ']') { at++; last = pattern[at++]; if (last == '\\') last = Plain(pattern[at++]); }
            ranges.Append(c); ranges.Append(last);
        }
        at++; node.Ranges = ranges.ToString(); node.Classes = classes; return node;
    }
    private char Fold(char c) => (options & RegexOptions.IgnoreCase) != 0 ? char.ToLowerInvariant(c) : c;
    private static bool Word(char c) => char.IsLetterOrDigit(c) || c == '_';
    private bool InSet(Node set, char c)
    {
        bool found = false; string ranges = set.Ranges!; string classes = set.Classes!;
        for (int i = 0; i < ranges.Length && !found; i += 2) found = c >= ranges[i] && c <= ranges[i + 1];
        if (!found && (options & RegexOptions.IgnoreCase) != 0) { char low = char.ToLowerInvariant(c), up = char.ToUpperInvariant(c); for (int i = 0; i < ranges.Length && !found; i += 2) found = low >= ranges[i] && low <= ranges[i + 1] || up >= ranges[i] && up <= ranges[i + 1]; }
        for (int i = 0; i < classes.Length && !found; i++)
            switch (classes[i])
            {
                case 'd': found = char.IsDigit(c); break; case 'D': found = !char.IsDigit(c); break;
                case 'w': found = Word(c); break; case 'W': found = !Word(c); break;
                case 's': found = char.IsWhiteSpace(c); break; case 'S': found = !char.IsWhiteSpace(c); break;
                case 'l': found = char.IsLetter(c); break; case 'L': found = !char.IsLetter(c); break;
                case 'q': found = char.IsPunctuation(c); break; case 'Q': found = !char.IsPunctuation(c); break;
            }
        return found != set.Negate;
    }
    // Lo que falta reconocer despues de un nodo: una lista enlazada, sin copiar ni compilar nada.
    private sealed class Rest
    {
        public readonly List<Node> Items; public readonly int Position; public readonly Rest? Next; public readonly Node? Loop; public readonly int Count, From;
        public Rest(List<Node> items, int position, Rest? next) { Items = items; Position = position; Next = next; }
        public Rest(Node loop, int count, int from, Rest? next) { Items = loop.Items!; Loop = loop; Count = count; From = from; Next = next; }
    }
    private int[] marks = new int[0];
    private int End(string text, int p, Rest? rest)
    {
        while (rest != null)
        {
            if (rest.Loop != null)
            {
                if (p == rest.From && rest.Count > rest.Loop.Min) return -1;
                return Repeat(text, p, rest.Loop, rest.Count, rest.Next);
            }
            if (rest.Position >= rest.Items.Count) { rest = rest.Next; continue; }
            var node = rest.Items[rest.Position]; rest = rest.Position + 1 < rest.Items.Count ? new Rest(rest.Items, rest.Position + 1, rest.Next) : rest.Next;
            switch (node.Kind)
            {
                case Kind.Char: if (p >= text.Length || Fold(text[p]) != node.C) return -1; p++; break;
                case Kind.Any: if (p >= text.Length || text[p] == '\n' && (options & RegexOptions.Singleline) == 0) return -1; p++; break;
                case Kind.Set: if (p >= text.Length || !InSet(node, text[p])) return -1; p++; break;
                case Kind.Start: if (p != 0 && (node.Negate || (options & RegexOptions.Multiline) == 0 || text[p - 1] != '\n')) return -1; break;
                case Kind.End: if (p != text.Length && !(p == text.Length - 1 && text[p] == '\n') && (node.Negate || (options & RegexOptions.Multiline) == 0 || text[p] != '\n')) return -1; break;
                case Kind.Boundary: case Kind.NotBoundary: { bool edge = (p > 0 && Word(text[p - 1])) != (p < text.Length && Word(text[p])); if (edge != (node.Kind == Kind.Boundary)) return -1; break; }
                case Kind.Open: { int old = marks[node.Index * 2]; marks[node.Index * 2] = p; int end = End(text, p, rest); if (end < 0) marks[node.Index * 2] = old; return end; }
                case Kind.Close: { int old = marks[node.Index * 2 + 1], start = marks[names.Count * 2 + node.Index]; marks[node.Index * 2 + 1] = p; marks[names.Count * 2 + node.Index] = marks[node.Index * 2]; int end = End(text, p, rest); if (end < 0) { marks[node.Index * 2 + 1] = old; marks[names.Count * 2 + node.Index] = start; } return end; }
                case Kind.Back:
                {
                    int from = marks[names.Count * 2 + node.Index], to = marks[node.Index * 2 + 1]; if (to < 0) return -1;
                    for (; from < to; from++, p++) if (p >= text.Length || Fold(text[p]) != Fold(text[from])) return -1;
                    break;
                }
                case Kind.Jump: rest = new Rest(node.Items!, 0, rest); break;
                case Kind.Split: { int end = End(text, p, new Rest(node.Items!, 0, rest)); if (end >= 0) return end; rest = new Rest(node.Other!, 0, rest); break; }
                case Kind.Look:
                {
                    bool found = false;
                    if (!node.Behind) found = End(text, p, new Rest(node.Items!, 0, null)) >= 0;
                    else for (int start = p; start >= 0 && !found; start--) found = End(text, start, new Rest(node.Items!, 0, new Rest(new List<Node> { new Node { Kind = Kind.Accept, Index = p } }, 0, null))) == p;
                    if (found == node.Negate) return -1; break;
                }
                case Kind.Accept: if (p != node.Index) return -1; break;
                case Kind.Loop: return Repeat(text, p, node, 0, rest);
            }
        }
        return p;
    }
    private int Repeat(string text, int p, Node loop, int count, Rest? rest)
    {
        // Repetir algo de un solo caracter no necesita anidar una llamada por vuelta.
        var only = loop.Items![0];
        if (count == 0 && (only.Kind == Kind.Char || only.Kind == Kind.Any || only.Kind == Kind.Set))
        {
            int most = 0; if (loop.Lazy) { for (; most < loop.Min; most++) if (!One(only, text, p + most)) return -1; for (; ; most++) { int end = End(text, p + most, rest); if (end >= 0) return end; if (most >= loop.Max || !One(only, text, p + most)) return -1; } }
            while (most < loop.Max && One(only, text, p + most)) most++;
            for (; most >= loop.Min; most--) { int end = End(text, p + most, rest); if (end >= 0) return end; }
            return -1;
        }
        if (count < loop.Min) return End(text, p, new Rest(loop.Items!, 0, new Rest(loop, count + 1, p, rest)));
        if (loop.Lazy) { int end = End(text, p, rest); if (end >= 0 || count >= loop.Max) return end; return End(text, p, new Rest(loop.Items!, 0, new Rest(loop, count + 1, p, rest))); }
        if (count < loop.Max) { int end = End(text, p, new Rest(loop.Items!, 0, new Rest(loop, count + 1, p, rest))); if (end >= 0) return end; }
        return End(text, p, rest);
    }
    private bool One(Node node, string text, int p)
    {
        if (p >= text.Length) return false;
        return node.Kind == Kind.Char ? Fold(text[p]) == node.C : node.Kind == Kind.Set ? InSet(node, text[p]) : text[p] != '\n' || (options & RegexOptions.Singleline) != 0;
    }
    public Match Match(string input) => Match(input, 0);
    public Match Match(string input, int startat)
    {
        if (input == null) throw new ArgumentNullException("input");
        for (int start = startat; start <= input.Length; start++)
        {
            marks = new int[names.Count * 3]; for (int i = 0; i < marks.Length; i++) marks[i] = -1;
            int end = End(input, start, new Rest(root.Items == null ? new List<Node>() : new List<Node> { root }, 0, null)); if (end < 0) continue;
            var groups = new Group[names.Count]; groups[0] = new Group(input, start, end - start, true);
            for (int i = 1; i < groups.Length; i++) { int from = marks[names.Count * 2 + i], to = marks[i * 2 + 1]; groups[i] = from >= 0 && to >= from ? new Group(input, from, to - from, true) : new Group("", 0, 0, false); }
            return new Match(this, input, start, end - start, true, new GroupCollection(groups, names));
        }
        return new Match(null, "", 0, 0, false, new GroupCollection(new Group[] { new Group("", 0, 0, false) }, names));
    }
    public bool IsMatch(string input) => Match(input, 0).Success;
    public MatchCollection Matches(string input) { var items = new List<Match>(); for (var m = Match(input); m.Success; m = m.NextMatch()) items.Add(m); return new MatchCollection(items); }
    public string Replace(string input, string replacement)
    {
        var text = new StringBuilder(); int last = 0;
        for (var m = Match(input); m.Success; m = m.NextMatch()) { text.Append(input.Substring(last, m.Index - last)); Expand(text, replacement, m); last = m.Index + m.Length; }
        text.Append(input.Substring(last)); return text.ToString();
    }
    private static void Expand(StringBuilder text, string replacement, Match m)
    {
        for (int i = 0; i < replacement.Length; i++)
        {
            char c = replacement[i];
            if (c != '$' || i + 1 >= replacement.Length) { text.Append(c); continue; }
            char next = replacement[i + 1];
            if (next == '$') { text.Append('$'); i++; }
            else if (next >= '0' && next <= '9') { text.Append(m.Groups[next - '0'].Value); i++; }
            else if (next == '&') { text.Append(m.Value); i++; }
            else if (next == '{') { int close = replacement.IndexOf('}', i); text.Append(m.Groups[replacement.Substring(i + 2, close - i - 2)].Value); i = close; }
            else text.Append(c);
        }
    }
    public string[] Split(string input) { var parts = new List<string>(); int last = 0; for (var m = Match(input); m.Success; m = m.NextMatch()) { parts.Add(input.Substring(last, m.Index - last)); last = m.Index + m.Length; } parts.Add(input.Substring(last)); return parts.ToArray(); }
    public static bool IsMatch(string input, string pattern) => new Regex(pattern).IsMatch(input);
    public static Match Match(string input, string pattern) => new Regex(pattern).Match(input);
    public static MatchCollection Matches(string input, string pattern) => new Regex(pattern).Matches(input);
    public static string Replace(string input, string pattern, string replacement) => new Regex(pattern).Replace(input, replacement);
    public static string[] Split(string input, string pattern) => new Regex(pattern).Split(input);
    public static string Escape(string text) { var made = new StringBuilder(); foreach (char c in text) { if ("\\*+?|{[()^$.# ".IndexOf(c) >= 0) made.Append('\\'); made.Append(c); } return made.ToString(); }
}
