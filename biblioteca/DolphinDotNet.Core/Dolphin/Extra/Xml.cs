#pragma warning disable CS0436
using System.Collections.Generic;
using Dolphin.Runtime;
using Stream = Dolphin.IO.Stream;
using Tipo = Dolphin.Runtime.Type;
// XML con lo justo para guardar y leer partidas en el mismo formato que .NET. Se escribe y se lee por partes,
// sin armar el documento en memoria, y los nombres salen de las tablas del conversor sin crear textos.
namespace System.Xml
{
    public sealed class XmlWriterSettings { public bool Indent { get; set; } public bool CloseOutput { get; set; } public bool OmitXmlDeclaration { get; set; } public bool Async { get; set; } }
    public class XmlException : Exception { public XmlException(string message) : base(message) { } }
    public class XmlWriter : IDisposable
    {
        private readonly Stream output; private readonly bool close;
        private byte[] buffer = new byte[4096]; private int used, depth, declared; private bool open, started;
        private readonly List<string> names = new List<string>();
        internal XmlWriter(Stream output, XmlWriterSettings? settings) { if (output == null) throw new ArgumentNullException("output"); this.output = output; close = settings != null && settings.CloseOutput; }
        public static XmlWriter Create(Stream output, XmlWriterSettings? settings) => new XmlWriter(Dolphin.IO.FileStream.Straight(output), settings);
        public static XmlWriter Create(Stream output) => new XmlWriter(Dolphin.IO.FileStream.Straight(output), null);
        private void Room(int count) { if (used + count > buffer.Length) { output.Write(buffer, 0, used); used = 0; } }
        internal void Plain(string text) { for (int i = 0; i < text.Length; i++) { if (used == buffer.Length) Room(1); buffer[used++] = (byte)text[i]; } }
        private void Name(string text) { foreach (char c in text) if (c >= 128) { Escaped(text, false); return; } Plain(text); }
        private void Escaped(string text, bool attribute)
        {
            for (int i = 0; i < text.Length; i++)
            {
                Room(8); int c = text[i];
                if (c >= 32 && c < 128 && c != '<' && c != '>' && c != '&' && (c != '"' || !attribute)) { buffer[used++] = (byte)c; continue; }
                if (c == '<') Plain("&lt;"); else if (c == '>') Plain("&gt;"); else if (c == '&') Plain("&amp;"); else if (c == '"') Plain("&quot;");
                else if (c < 32) { if (!attribute && (c == '\n' || c == '\t')) buffer[used++] = (byte)c; else { Plain("&#x"); if (c >= 16) buffer[used++] = (byte)'1'; int low = c & 15; buffer[used++] = (byte)(low < 10 ? '0' + low : 'A' + low - 10); buffer[used++] = (byte)';'; } }
                else if (c < 0x800) { buffer[used++] = (byte)(192 | c >> 6); buffer[used++] = (byte)(128 | c & 63); }
                else if (c >= 0xd800 && c < 0xdc00 && i + 1 < text.Length && text[i + 1] >= 0xdc00 && text[i + 1] < 0xe000)
                { c = 0x10000 + ((c & 0x3ff) << 10) + (text[++i] & 0x3ff); buffer[used++] = (byte)(240 | c >> 18); buffer[used++] = (byte)(128 | c >> 12 & 63); buffer[used++] = (byte)(128 | c >> 6 & 63); buffer[used++] = (byte)(128 | c & 63); }
                else { buffer[used++] = (byte)(224 | c >> 12); buffer[used++] = (byte)(128 | c >> 6 & 63); buffer[used++] = (byte)(128 | c & 63); }
            }
        }
        private void Finish() { if (open) { open = false; Room(1); buffer[used++] = (byte)'>'; } }
        public virtual void WriteStartDocument() { if (started) return; started = true; Room(3); buffer[used++] = 239; buffer[used++] = 187; buffer[used++] = 191; Plain("<?xml version=\"1.0\" encoding=\"utf-8\"?>"); }
        public virtual void WriteEndDocument() { while (names.Count > 0) WriteEndElement(); }
        public virtual void WriteStartElement(string name) { Finish(); started = true; Room(1); buffer[used++] = (byte)'<'; Name(name); open = true; depth++; names.Add(name); }
        public virtual void WriteEndElement()
        {
            string name = names[names.Count - 1]; names.RemoveAt(names.Count - 1);
            if (!Empty()) { Plain("</"); Name(name); Room(1); buffer[used++] = (byte)'>'; }
        }
        // Elementos con nombre de las tablas: el nombre va directo a la salida.
        internal void Begin(long plan, int index, int item)
        {
            Finish(); if (!started) WriteStartDocument(); Room(256); buffer[used++] = (byte)'<'; used = NativeRuntime.XmlPut(plan, index, item, buffer, used); open = true; depth++;
            if (declared == 0) { declared = depth; Plain(" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\""); }
        }
        internal void End(long plan, int index, int item) { if (Empty()) return; Room(256); buffer[used++] = (byte)'<'; buffer[used++] = (byte)'/'; used = NativeRuntime.XmlPut(plan, index, item, buffer, used); buffer[used++] = (byte)'>'; }
        private bool Empty() { if (declared == depth) declared = 0; depth--; if (!open) return false; open = false; Plain(" />"); return true; }
        internal void Nil() => Plain(" xsi:nil=\"true\"");
        internal void Typed(long plan, bool schema) { Plain(schema ? " xsi:type=\"xsd:" : " xsi:type=\""); Room(256); used = NativeRuntime.XmlPut(plan, -1, 0, buffer, used); buffer[used++] = (byte)'"'; }
        internal void Raw(string text) { Finish(); Plain(text); }
        internal void Number(long value)
        {
            Finish(); Room(24); if (value == long.MinValue) { Plain("-9223372036854775808"); return; }
            if (value < 0) { buffer[used++] = (byte)'-'; value = -value; }
            int from = used; do { buffer[used++] = (byte)('0' + (int)(value % 10)); value /= 10; } while (value != 0);
            for (int a = from, b = used - 1; a < b; a++, b--) { byte t = buffer[a]; buffer[a] = buffer[b]; buffer[b] = t; }
        }
        public virtual void WriteAttributeString(string name, string? value) { Room(1); buffer[used++] = (byte)' '; Name(name); Plain("=\""); if (value != null) Escaped(value, true); Room(1); buffer[used++] = (byte)'"'; }
        public virtual void WriteString(string? text) { if (text == null || text.Length == 0) return; Finish(); Escaped(text, false); }
        // Un texto vacio igual abre el elemento: .NET escribe <a></a> como <a />.
        public virtual void WriteCData(string? text) { Finish(); Plain("<![CDATA["); if (text != null) foreach (char c in text) if (c < 128) { Room(1); buffer[used++] = (byte)c; } else Escaped(c.ToString(), false); Plain("]]>"); }
        public virtual void WriteElementString(string name, string? value) { WriteStartElement(name); WriteString(value); WriteEndElement(); }
        public virtual void WriteValue(float value) => Raw(Serialization.XmlSerializer.Real(value));
        public virtual void WriteValue(int value) => Number(value);
        public virtual void WriteValue(string? value) => WriteString(value);
        public virtual void Flush() { if (used > 0) { output.Write(buffer, 0, used); used = 0; } output.Flush(); }
        public virtual void Close() { Flush(); if (close) output.Dispose(); }
        public void Dispose() => Close();
    }
    public enum Formatting { None, Indented }
    public class XmlTextWriter : XmlWriter
    {
        public Formatting Formatting { get; set; }
        public XmlTextWriter(Stream output, Dolphin.Text.Encoding? encoding) : base(output, null) { }
    }
    public enum WhitespaceHandling { All, Significant, None }
    public enum XmlNodeType { None, Element, Attribute, Text, CDATA, EntityReference, Entity, ProcessingInstruction, Comment, Document, DocumentType, DocumentFragment, Notation, Whitespace, SignificantWhitespace, EndElement, EndEntity, XmlDeclaration }
    public class XmlReader : IDisposable
    {
        private readonly Stream input; private readonly byte[] block = new byte[4096]; private int at, limit;
        private readonly List<string> attributes = new List<string>();
        private readonly string?[] known = new string?[1024]; private char[] text = new char[64]; private int length, nested;
        internal XmlReader(Stream input) { if (input == null) throw new ArgumentNullException("input"); this.input = input; if (Peek() == 239) { at += 3; } }
        public static XmlReader Create(Stream input) => new XmlReader(input);
        public XmlNodeType NodeType { get; private set; }
        public string Name { get; private set; } = "";
        public string Value { get; private set; } = "";
        public bool IsEmptyElement { get; private set; }
        public bool EOF { get; private set; }
        public bool HasAttributes => attributes.Count > 0;
        public int AttributeCount => attributes.Count / 2;
        public string? GetAttribute(string name) { for (int i = 0; i < attributes.Count; i += 2) if (attributes[i] == name) return attributes[i + 1]; return null; }
        internal string AttributeName(int index) => attributes[index * 2];
        internal string AttributeValue(int index) => attributes[index * 2 + 1];
        private int Peek() { if (at < limit) return block[at]; at = 0; limit = input.Read(block, 0, block.Length); if (limit <= 0) { limit = 0; return -1; } return block[0]; }
        private int Next() { int c = Peek(); if (c >= 0) at++; return c; }
        private static bool Blank(int c) => c == 32 || c == 10 || c == 13 || c == 9;
        private void Spaces() { while (Blank(Peek())) at++; }
        private void Put(int c) { if (length == text.Length) { var more = new char[length * 2]; Array.Copy(text, 0, more, 0, length); text = more; } text[length++] = (char)c; }
        private void Letter(int c)
        {
            if (c < 128) { Put(c); return; }
            int more = c >= 240 ? 3 : c >= 224 ? 2 : 1, whole = c & (63 >> more);
            for (; more > 0; more--) whole = whole << 6 | Next() & 63;
            if (whole < 0x10000) Put(whole); else { whole -= 0x10000; Put(0xd800 + (whole >> 10)); Put(0xdc00 + (whole & 0x3ff)); }
        }
        private void Entity()
        {
            int from = length; int c; while ((c = Next()) != ';') { if (c < 0 || length - from > 12) throw new XmlException("Entidad sin terminar."); Put(c); }
            string name = new string(text, from, length - from); length = from;
            if (name == "lt") Put('<'); else if (name == "gt") Put('>'); else if (name == "amp") Put('&'); else if (name == "quot") Put('"'); else if (name == "apos") Put('\'');
            else if (name.Length > 1 && name[0] == '#')
            {
                int whole = 0; bool hex = name[1] == 'x';
                for (int i = hex ? 2 : 1; i < name.Length; i++) { int d = name[i] <= '9' ? name[i] - '0' : (name[i] | 32) - 'a' + 10; whole = whole * (hex ? 16 : 10) + d; }
                if (whole < 0x10000) Put(whole); else { whole -= 0x10000; Put(0xd800 + (whole >> 10)); Put(0xdc00 + (whole & 0x3ff)); }
            }
            else throw new XmlException("Entidad desconocida: " + name);
        }
        // Los nombres se repiten miles de veces: cada uno se crea una sola vez.
        private string Word()
        {
            length = 0; int c; int hash = 17;
            while ((c = Peek()) >= 0 && !Blank(c) && c != '>' && c != '/' && c != '=') { at++; Letter(c); hash = unchecked(hash * 31 + c); }
            if (length == 0) throw new XmlException("Falta un nombre en el XML.");
            int slot = (hash ^ hash >> 10) & 1023; string? old = known[slot];
            if (old != null && old.Length == length) { int i = 0; while (i < length && old[i] == text[i]) i++; if (i == length) return old; }
            var made = new string(text, 0, length); known[slot] = made; return made;
        }
        private void Until(string mark) { int have = 0; while (have < mark.Length) { int c = Next(); if (c < 0) throw new XmlException("El XML termina antes de tiempo."); have = c == mark[have] ? have + 1 : c == mark[0] ? (have == 2 && mark[1] == c ? 2 : 1) : 0; } }
        public bool Read()
        {
            attributes.Clear(); IsEmptyElement = false; Value = "";
            while (true)
            {
                int c = Peek();
                if (c < 0 && nested > 0) throw new XmlException("El XML termina antes de tiempo: el archivo esta cortado."); // como .NET: si no, una partida cortada se cargaria a medias
                if (c < 0) { NodeType = XmlNodeType.None; Name = ""; EOF = true; return false; }
                if (c != '<')
                {
                    length = 0; bool blank = true;
                    while ((c = Peek()) >= 0 && c != '<') { at++; if (c == '&') { Entity(); blank = false; } else { if (c == 13) { if (Peek() == 10) continue; c = 10; } if (!Blank(c)) blank = false; Letter(c); } }
                    if (blank) continue;
                    NodeType = XmlNodeType.Text; Name = ""; Value = new string(text, 0, length); return true;
                }
                at++; c = Peek();
                if (c == '/') { at++; Name = Word(); Spaces(); if (Next() != '>') throw new XmlException("Cierre mal escrito: " + Name); nested--; NodeType = XmlNodeType.EndElement; return true; }
                if (c == '?') { Until("?>"); continue; }
                if (c == '!')
                {
                    at++; if (Peek() == '-') { Until("-->"); continue; }
                    if (Peek() != '[') { Until(">"); continue; }
                    Until("CDATA["); length = 0;
                    while (true) { c = Next(); if (c < 0) throw new XmlException("CDATA sin terminar."); if (c == '>' && length >= 2 && text[length - 1] == ']' && text[length - 2] == ']') break; Letter(c); }
                    NodeType = XmlNodeType.CDATA; Name = ""; Value = new string(text, 0, length - 2); return true;
                }
                string name = Word();
                while (true)
                {
                    Spaces(); c = Peek();
                    if (c == '>') { at++; nested++; break; }
                    if (c == '/') { at++; if (Next() != '>') throw new XmlException("Elemento mal escrito: " + name); IsEmptyElement = true; break; }
                    if (c < 0) throw new XmlException("Elemento sin terminar: " + name);
                    string key = Word(); Spaces(); if (Next() != '=') throw new XmlException("Atributo sin valor: " + key); Spaces(); int quote = Next(); length = 0;
                    while ((c = Next()) != quote) { if (c < 0) throw new XmlException("Atributo sin terminar: " + key); if (c == '&') Entity(); else Letter(c); }
                    attributes.Add(key); attributes.Add(new string(text, 0, length));
                }
                NodeType = XmlNodeType.Element; Name = name; return true;
            }
        }
        public XmlNodeType MoveToContent() { if (NodeType == XmlNodeType.None && !EOF) Read(); return NodeType; }
        public bool IsStartElement() => MoveToContent() == XmlNodeType.Element;
        public bool IsStartElement(string name) => MoveToContent() == XmlNodeType.Element && Name == name;
        public void ReadStartElement() { if (MoveToContent() != XmlNodeType.Element) throw new XmlException("Se esperaba un elemento y hay " + Name); Read(); }
        public void ReadStartElement(string name) { if (MoveToContent() != XmlNodeType.Element || Name != name) throw new XmlException("Se esperaba <" + name + "> y hay " + Name); Read(); }
        public void ReadEndElement() { if (MoveToContent() != XmlNodeType.EndElement) throw new XmlException("Se esperaba un cierre y hay " + Name); Read(); }
        public string ReadContentAsString() { MoveToContent(); string all = ""; while (NodeType == XmlNodeType.Text || NodeType == XmlNodeType.CDATA) { all = all.Length == 0 ? Value : all + Value; Read(); } return all; }
        public float ReadContentAsFloat() => (float)Serialization.XmlSerializer.Real(ReadContentAsString());
        /// <summary>Texto del elemento actual, y pasa a lo que sigue despues de su cierre.</summary>
        public string ReadElementContentAsString() { if (IsEmptyElement) { Read(); return ""; } Read(); string all = ReadContentAsString(); if (NodeType != XmlNodeType.EndElement) throw new XmlException("Se esperaba texto y hay <" + Name + ">."); Read(); return all; }
        public void Skip()
        {
            if (NodeType != XmlNodeType.Element || IsEmptyElement) { Read(); return; }
            int depth = 1; while (depth > 0 && Read()) if (NodeType == XmlNodeType.Element) { if (!IsEmptyElement) depth++; } else if (NodeType == XmlNodeType.EndElement) depth--;
            Read();
        }
        public virtual void Close() { }
        public void Dispose() => Close();
    }
    public class XmlTextReader : XmlReader
    {
        public WhitespaceHandling WhitespaceHandling { get; set; }
        public XmlTextReader(Stream input) : base(input) { }
        public XmlTextReader(Dolphin.IO.TextReader input) : base(Serialization.XmlSerializer.Bytes(input)) { }
    }
}
namespace System.Xml.Schema { public class XmlSchema { } }
namespace System.Xml.Serialization
{
    public interface IXmlSerializable { System.Xml.Schema.XmlSchema? GetSchema(); void ReadXml(XmlReader reader); void WriteXml(XmlWriter writer); }
    /// <summary>XmlSerializer sobre las tablas de XmlPlans: mismas reglas y nombres que el de .NET para lo que usa el programa.</summary>
    public class XmlSerializer
    {
        // Mismos numeros que XmlPlans.Kind y XmlPlans.Shape.
        private const int Any = 0, Bool = 1, Char = 6, UInt64 = 10, Single = 11, Double = 12, String = 13, Enum = 14, Date = 15, Span = 16, Unique = 17, Base64 = 18, Class = 19, Collection = 20, Rows = 21, Custom = 22;
        private const int Flat = 1, Attribute = 2, Nullable = 4, NoSet = 8, Content = 16;
        private readonly Tipo type; private readonly long plan;
        public XmlSerializer(Tipo type) { if ((object)type == null) throw new ArgumentNullException("type"); this.type = type; plan = NativeRuntime.XmlFind(type.Handle); }
        public XmlSerializer(Tipo type, Tipo[]? extra) : this(type) { }
        private long Plan() { if (plan == 0) throw new InvalidOperationException("Sin tabla XML para " + type.FullName); return plan; }

        public void Serialize(Stream output, object? value) { var writer = new XmlTextWriter(output, null); writer.WriteStartDocument(); Serialize(writer, value); writer.Flush(); }
        public void Serialize(XmlWriter output, object? value)
        {
            long root = Plan();
            // Un arreglo dentro de un generico compartido llega declarado como object: vale el tipo que tiene.
            if (value is Array && NativeRuntime.XmlInfo(root, 0) == Any) { long real = NativeRuntime.XmlObject(value); if (real != 0) root = real; }
            output.Begin(root, -2, 0);
            if (value == null) output.Nil(); else Write(output, root, value);
            output.End(root, -2, 0);
        }
        // Atributos y contenido de un elemento ya abierto.
        private static void Write(XmlWriter to, long plan, object value)
        {
            int kind = NativeRuntime.XmlInfo(plan, 0);
            if (kind == Any || kind == Class)
            {
                long real = NativeRuntime.XmlObject(value);
                if (real != plan)
                {
                    if (real == 0) throw new InvalidOperationException("XML: el tipo " + NativeRuntime.TypeName(NativeRuntime.TypeOfObject(value), 1) + " no se esperaba.");
                    kind = NativeRuntime.XmlInfo(real, 0); to.Typed(real, kind < Enum && kind != Char || kind == Date); plan = real;
                }
            }
            if (kind == Class) { Members(to, plan, value); return; }
            if (kind == Custom) { ((IXmlSerializable)value).WriteXml(to); return; }
            if (kind == Collection || kind == Rows) { Items(to, plan, value, plan, -3, 1); return; }
            if (kind == String) { to.WriteString((string)value); return; }
            if (kind == Bool) { to.Raw(NativeRuntime.BoxedInteger(value) != 0 ? "true" : "false"); return; }
            if (kind < Single && kind > Any && kind != UInt64) { to.Number(NativeRuntime.BoxedInteger(value)); return; }
            if (kind != Any) to.WriteString(Text(kind, value));
        }
        private static string Text(int kind, object value)
        {
            switch (kind)
            {
                case Bool: return NativeRuntime.BoxedInteger(value) != 0 ? "true" : "false";
                case UInt64: return ((ulong)NativeRuntime.BoxedInteger(value)).ToString();
                case Single: return Real((float)value);
                case Double: return Real((double)value);
                case String: return (string)value;
                case Enum: return value.ToString()!.Replace(", ", " ");
                case Date: return Moment((Dolphin.Timing.DateTime)value);
                case Span: return Duration((Dolphin.Timing.TimeSpan)value);
                case Unique: return value.ToString()!;
                case Base64: return Letters((byte[])value);
                default: return NativeRuntime.BoxedInteger(value).ToString();
            }
        }
        internal static string Real(float value) => float.IsNaN(value) ? "NaN" : float.IsPositiveInfinity(value) ? "INF" : float.IsNegativeInfinity(value) ? "-INF" : value.ToString();
        internal static string Real(double value) => double.IsNaN(value) ? "NaN" : double.IsPositiveInfinity(value) ? "INF" : double.IsNegativeInfinity(value) ? "-INF" : value.ToString();
        internal static double Real(string text) { text = text.Trim(); return text == "INF" ? double.PositiveInfinity : text == "-INF" ? double.NegativeInfinity : text == "NaN" ? double.NaN : double.Parse(text); }
        private static void Members(XmlWriter to, long plan, object value)
        {
            int count = NativeRuntime.XmlInfo(plan, 1);
            for (int i = 0; i < count; i++) if ((NativeRuntime.XmlShape(plan, i) & Attribute) != 0 && NativeRuntime.XmlGet(plan, i, value) is object mark) to.WriteAttributeString(NativeRuntime.XmlText(plan, i, 0), Text(NativeRuntime.XmlInfo(NativeRuntime.XmlPartPlan(plan, i), 0), mark));
            for (int i = 0; i < count; i++)
            {
                int shape = NativeRuntime.XmlShape(plan, i); if ((shape & Attribute) != 0 || NativeRuntime.XmlShould(plan, i, value) == 0) continue;
                object? part = NativeRuntime.XmlGet(plan, i, value); long inner = NativeRuntime.XmlPartPlan(plan, i);
                if (part == null) { if ((shape & Nullable) != 0) { to.Begin(plan, i, 0); to.Nil(); to.End(plan, i, 0); } continue; }
                if ((shape & Content) != 0) { to.WriteString(Text(NativeRuntime.XmlInfo(inner, 0), part)); continue; }
                if ((shape & Flat) != 0) { Items(to, inner, part, plan, i, 0); continue; }
                int kind = NativeRuntime.XmlInfo(inner, 0);
                to.Begin(plan, i, 0);
                if (kind == Collection || kind == Rows) Items(to, inner, part, plan, i, 1); else Write(to, inner, part);
                to.End(plan, i, 0);
            }
        }
        // Los elementos llevan el nombre de la parte (sin envoltorio), el que pide el atributo o el de su tipo.
        private static void Items(XmlWriter to, long plan, object value, long named, int index, int item)
        {
            long inner = NativeRuntime.XmlItem(plan); if (index == -3) { named = inner; index = -1; item = 0; }
            if (NativeRuntime.XmlInfo(plan, 0) == Rows) { int count = NativeRuntime.XmlLength(value); for (int i = 0; i < count; i++) Item(to, inner, NativeRuntime.XmlAt(plan, value, i), named, index, item); return; }
            foreach (object? one in (System.Collections.IEnumerable)value) Item(to, inner, one, named, index, item);
        }
        private static void Item(XmlWriter to, long inner, object? one, long named, int index, int item)
        {
            if (one == null && item == 0 && index >= 0) return;
            to.Begin(named, index, item); if (one == null) to.Nil(); else Write(to, inner, one); to.End(named, index, item);
        }

        internal static Stream Bytes(Dolphin.IO.TextReader input) => new Dolphin.IO.MemoryStream(Dolphin.Text.Encoding.UTF8.GetBytes(input.ReadToEnd()));
        public object? Deserialize(Stream input) => Deserialize(new XmlReader(input));
        public object? Deserialize(Dolphin.IO.TextReader input) => Deserialize(new XmlReader(Bytes(input)));
        public object? Deserialize(XmlReader input)
        {
            if (input.MoveToContent() != XmlNodeType.Element) throw new InvalidOperationException("El XML no tiene datos.");
            long root = Plan(); if (NativeRuntime.XmlInfo(root, 0) == Any && input.GetAttribute("xsi:type") == null) { long real = NativeRuntime.XmlNamed(root, input.Name); if (real != 0) root = real; }
            return Read(input, root);
        }
        // Lee el elemento actual y deja el lector en lo que sigue.
        private static object? Read(XmlReader from, long plan)
        {
            if (from.HasAttributes)
            {
                string? nil = from.GetAttribute("xsi:nil"); if (nil == "true" || nil == "1") { from.Skip(); return null; }
                string? name = from.GetAttribute("xsi:type");
                if (name != null)
                {
                    int colon = name.IndexOf(':'); long real = colon < 0 ? NativeRuntime.XmlNamed(plan, name) : 0;
                    if (real != 0) plan = real; else if (NativeRuntime.XmlInfo(plan, 0) == Any) return Schema(name.Substring(colon + 1), from.ReadElementContentAsString());
                    else if (name != NativeRuntime.XmlText(plan, -1, 0)) throw new InvalidOperationException("XML: tipo desconocido " + name);
                }
            }
            int kind = NativeRuntime.XmlInfo(plan, 0);
            if (kind == Class) { object made = NativeRuntime.XmlCreate(plan); Fill(from, plan, made); return made; }
            if (kind == Custom) { var made = (IXmlSerializable)NativeRuntime.XmlCreate(plan); made.ReadXml(from); return made; }
            if (kind == Collection) { object made = NativeRuntime.XmlCreate(plan); FillItems(from, plan, made, null); return made; }
            if (kind == Rows) { var list = new List<object?>(); FillItems(from, plan, null, list); return Row(plan, list); }
            if (kind == Any) { from.Skip(); return new object(); }
            return Parse(plan, kind, from.ReadElementContentAsString());
        }
        private static object Row(long plan, List<object?> list) => NativeRuntime.XmlArray(plan, list.ToArray(), list.Count);
        private static void FillItems(XmlReader from, long plan, object? into, List<object?>? list)
        {
            if (from.IsEmptyElement) { from.Read(); return; }
            long inner = NativeRuntime.XmlItem(plan); from.Read();
            while (from.NodeType != XmlNodeType.EndElement && !from.EOF)
            {
                if (from.NodeType != XmlNodeType.Element) { from.Read(); continue; }
                object? one = Read(from, inner); if (list != null) list.Add(one); else NativeRuntime.XmlAdd(plan, into!, one);
            }
            from.Read();
        }
        private static void Fill(XmlReader from, long plan, object into)
        {
            // Igual que .NET: las colecciones que el objeto trae en null quedan vacias, aunque el XML no las nombre.
            int count = NativeRuntime.XmlInfo(plan, 1);
            for (int i = 0; i < count; i++)
            {
                if ((NativeRuntime.XmlShape(plan, i) & (NoSet | Attribute)) != 0) continue; long rows = NativeRuntime.XmlPartPlan(plan, i);
                if (NativeRuntime.XmlInfo(rows, 0) == Rows && (NativeRuntime.XmlShape(plan, i) & Flat) != 0) NativeRuntime.XmlSet(plan, i, into, null);
                if (NativeRuntime.XmlInfo(rows, 0) == Collection && NativeRuntime.XmlGet(plan, i, into) == null) NativeRuntime.XmlSet(plan, i, into, NativeRuntime.XmlCreate(rows));
            }
            for (int i = 0; i < from.AttributeCount; i++)
            {
                int mark = NativeRuntime.XmlPartNamed(plan, from.AttributeName(i), -1); if (mark < 0 || (NativeRuntime.XmlShape(plan, mark) & Attribute) == 0) continue;
                long kind = NativeRuntime.XmlPartPlan(plan, mark); NativeRuntime.XmlSet(plan, mark, into, Parse(kind, NativeRuntime.XmlInfo(kind, 0), from.AttributeValue(i)));
            }
            if (from.IsEmptyElement) { from.Read(); return; }
            from.Read(); int last = -1; Dictionary<int, List<object?>>? gathered = null;
            while (from.NodeType != XmlNodeType.EndElement && !from.EOF)
            {
                if (from.NodeType != XmlNodeType.Element) { from.Read(); continue; }
                int index = last >= 0 && (NativeRuntime.XmlShape(plan, last) & Flat) != 0 ? NativeRuntime.XmlPartNamed(plan, from.Name, last - 1) : NativeRuntime.XmlPartNamed(plan, from.Name, last);
                if (index < 0) { from.Skip(); continue; }
                last = index; int shape = NativeRuntime.XmlShape(plan, index); long inner = NativeRuntime.XmlPartPlan(plan, index); int kind = NativeRuntime.XmlInfo(inner, 0);
                if ((shape & Attribute) != 0) { from.Skip(); continue; }
                if (kind == Rows && (shape & Flat) != 0)
                {
                    if (gathered == null) gathered = new Dictionary<int, List<object?>>(); if (!gathered.TryGetValue(index, out var row)) gathered[index] = row = new List<object?>();
                    row.Add(Read(from, NativeRuntime.XmlItem(inner))); continue;
                }
                if (kind == Rows && from.HasAttributes && from.GetAttribute("xsi:nil") == "true") { from.Skip(); continue; }
                if (kind != Collection) { object? value = Read(from, inner); if (value != null || (shape & Nullable) != 0 || kind >= String && kind != Enum && !(kind >= Date && kind <= Unique)) NativeRuntime.XmlSet(plan, index, into, value); continue; }
                if ((shape & Flat) == 0 && from.HasAttributes && from.GetAttribute("xsi:nil") == "true") { from.Skip(); continue; }
                object? holder = NativeRuntime.XmlGet(plan, index, into);
                if (holder == null) { if ((shape & NoSet) != 0) { from.Skip(); continue; } holder = NativeRuntime.XmlCreate(inner); NativeRuntime.XmlSet(plan, index, into, holder); }
                if ((shape & Flat) != 0) NativeRuntime.XmlAdd(inner, holder, Read(from, NativeRuntime.XmlItem(inner))); else FillItems(from, inner, holder, null);
            }
            if (gathered != null) foreach (var row in gathered) NativeRuntime.XmlSet(plan, row.Key, into, Row(NativeRuntime.XmlPartPlan(plan, row.Key), row.Value));
            from.Read();
        }
        private static object Schema(string name, string text)
        {
            switch (name)
            {
                case "string": return text; case "boolean": return Truth(text); case "float": return (float)Real(text); case "double": return Real(text); case "long": return Whole(text);
                case "unsignedByte": return (byte)Whole(text); case "byte": return (sbyte)Whole(text); case "short": return (short)Whole(text); case "unsignedShort": return (ushort)Whole(text); case "unsignedInt": return (uint)Whole(text); case "unsignedLong": return (ulong)Whole(text); case "int": return (int)Whole(text);
                default: throw new InvalidOperationException("XML: tipo desconocido xsd:" + name);
            }
        }
        private static bool Truth(string text) { text = text.Trim(); if (text == "true" || text == "1") return true; if (text == "false" || text == "0") return false; throw new FormatException("No es un si o no: " + text); }
        private static long Whole(string text)
        {
            text = text.Trim(); int i = 0; bool minus = text.Length > 0 && text[0] == '-'; if (minus || text.Length > 0 && text[0] == '+') i++;
            if (i == text.Length) throw new FormatException("No es un numero: \"" + text + "\""); long whole = 0;
            for (; i < text.Length; i++) { int d = text[i] - '0'; if (d < 0 || d > 9) throw new FormatException("No es un numero: " + text); whole = unchecked(whole * 10 + d); }
            return minus ? -whole : whole;
        }
        private static object Parse(long plan, int kind, string text)
        {
            switch (kind)
            {
                case Bool: return Truth(text);
                case 2: return (byte)Whole(text); case 3: return (sbyte)Whole(text); case 4: return (short)Whole(text); case 5: return (ushort)Whole(text); case Char: return (char)Whole(text);
                case 7: return (int)Whole(text); case 8: return (uint)Whole(text); case 9: return Whole(text); case UInt64: return (ulong)Whole(text);
                case Single: return (float)Real(text); case Double: return Real(text); case String: return text;
                case Enum: return EnumOps.Parse(Tipo.FromHandle(NativeRuntime.XmlType(plan)), text.Trim().Replace(' ', ','), false);
                case Date: return Moment(text.Trim()); case Span: return Duration(text.Trim()); case Unique: return Unmask(text.Trim());
                case Base64: return Data(text);
                default: throw new InvalidOperationException("XML: texto donde no va.");
            }
        }
        private const string Digits64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        private static string Letters(byte[] data)
        {
            var made = new char[(data.Length + 2) / 3 * 4]; int at = 0;
            for (int i = 0; i < data.Length; i += 3)
            {
                int left = data.Length - i, whole = data[i] << 16 | (left > 1 ? data[i + 1] << 8 : 0) | (left > 2 ? data[i + 2] : 0);
                made[at++] = Digits64[whole >> 18]; made[at++] = Digits64[whole >> 12 & 63]; made[at++] = left > 1 ? Digits64[whole >> 6 & 63] : '='; made[at++] = left > 2 ? Digits64[whole & 63] : '=';
            }
            return new string(made);
        }
        private static byte[] Data(string text)
        {
            var made = new List<byte>(); int whole = 0, bits = 0;
            foreach (char c in text) { int d = Digits64.IndexOf(c); if (d < 0) continue; whole = whole << 6 | d; bits += 6; if (bits >= 8) { bits -= 8; made.Add((byte)(whole >> bits)); whole &= (1 << bits) - 1; } }
            return made.ToArray();
        }
        private static object Unmask(string text)
        {
            var made = new byte[16]; int n = 0; var order = new[] { 3, 2, 1, 0, 5, 4, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15 };
            foreach (char c in text) { if (c == '-' || c == '{' || c == '}') continue; int d = c <= '9' ? c - '0' : (c | 32) - 'a' + 10; if (d < 0 || d > 15 || n > 31) throw new FormatException("No es un Guid: " + text); int at = order[n / 2]; made[at] = (byte)(made[at] << 4 | d); n++; }
            return new Dolphin.Runtime.Guid(made);
        }
        private static string Two(int value) => value < 10 ? "0" + value.ToString() : value.ToString();
        private static string Fraction(long ticks) { if (ticks == 0) return ""; string digits = (10000000 + ticks).ToString().Substring(1); int end = 7; while (digits[end - 1] == '0') end--; return "." + digits.Substring(0, end); }
        private static string Moment(Dolphin.Timing.DateTime v) => (10000 + v.Year).ToString().Substring(1) + "-" + Two(v.Month) + "-" + Two(v.Day) + "T" + Two(v.Hour) + ":" + Two(v.Minute) + ":" + Two(v.Second) + Fraction(v.Ticks % 10000000);
        private static int Digits(string text, ref int at) { int whole = 0; while (at < text.Length && text[at] >= '0' && text[at] <= '9') whole = whole * 10 + text[at++] - '0'; return whole; }
        private static long Tail(string text, ref int at) { if (at >= text.Length || text[at] != '.') return 0; at++; long whole = 0; int n = 0; while (at < text.Length && text[at] >= '0' && text[at] <= '9') { if (n++ < 7) whole = whole * 10 + text[at] - '0'; at++; } for (; n < 7; n++) whole *= 10; return whole; }
        private static object Moment(string text)
        {
            int at = 0, year = Digits(text, ref at); at++; int month = Digits(text, ref at); at++; int day = Digits(text, ref at); if (month < 1 || day < 1) throw new FormatException("No es una fecha: " + text);
            int hour = 0, minute = 0, second = 0; long rest = 0; if (at < text.Length && text[at] == 'T') { at++; hour = Digits(text, ref at); at++; minute = Digits(text, ref at); at++; second = Digits(text, ref at); rest = Tail(text, ref at); }
            return new Dolphin.Timing.DateTime(year, month, day, hour, minute, second).AddTicks(rest);
        }
        private static string Duration(Dolphin.Timing.TimeSpan value)
        {
            long ticks = value.Ticks; if (ticks == 0) return "PT0S"; string text = ticks < 0 ? "-P" : "P"; if (ticks < 0) ticks = -ticks;
            long days = ticks / 864000000000; ticks %= 864000000000; if (days > 0) text += days.ToString() + "D"; if (ticks == 0) return text; text += "T";
            long hours = ticks / 36000000000, minutes = ticks / 600000000 % 60, seconds = ticks / 10000000 % 60; ticks %= 10000000;
            if (hours > 0) text += hours.ToString() + "H"; if (minutes > 0) text += minutes.ToString() + "M"; if (seconds > 0 || ticks > 0) text += seconds.ToString() + Fraction(ticks) + "S"; return text;
        }
        private static object Duration(string text)
        {
            int at = 0; bool minus = text.Length > 0 && text[0] == '-'; if (minus) at++; if (at >= text.Length || text[at++] != 'P') throw new FormatException("No es una duracion: " + text);
            long ticks = 0; bool time = false;
            while (at < text.Length)
            {
                if (text[at] == 'T') { time = true; at++; continue; }
                int from = at; long whole = Digits(text, ref at), rest = Tail(text, ref at); if (at == from || at >= text.Length) throw new FormatException("No es una duracion: " + text); char unit = text[at++];
                ticks += unit == 'D' ? whole * 864000000000 : unit == 'H' ? whole * 36000000000 : unit == 'M' && time ? whole * 600000000 : unit == 'S' ? whole * 10000000 + rest : throw new FormatException("No es una duracion: " + text);
            }
            return new Dolphin.Timing.TimeSpan(minus ? -ticks : ticks);
        }
    }
}
