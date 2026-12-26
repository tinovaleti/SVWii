#pragma warning disable CS0436
using System.Collections;
using System.Collections.Generic;
using Dolphin.Runtime;
using Tipo = Dolphin.Runtime.Type;
namespace System.Collections
{
    public interface IDictionaryEnumerator : IEnumerator { object Key { get; } object? Value { get; } DictionaryEntry Entry { get; } }
    public interface IDictionary : IEnumerable { new IDictionaryEnumerator GetEnumerator(); bool IsReadOnly { get; } }
    public struct DictionaryEntry
    {
        private object key; private object? value;
        public DictionaryEntry(object key, object? value) { this.key = key; this.value = value; }
        public object Key { get => key; set => key = value; }
        public object? Value { get => value; set => this.value = value; }
    }
    internal sealed class EntryEnumerator<TKey, TValue> : IDictionaryEnumerator
    {
        private Dolphin.Collections.Dictionary<TKey, TValue>.Enumerator inner;
        internal EntryEnumerator(Dolphin.Collections.Dictionary<TKey, TValue> owner) { inner = owner.GetEnumerator(); }
        public bool MoveNext() => inner.MoveNext();
        public void Reset() => throw new NotSupportedException();
        public object Key => inner.Current.Key!;
        public object? Value => inner.Current.Value;
        public DictionaryEntry Entry => new DictionaryEntry(inner.Current.Key!, inner.Current.Value);
        public object Current => Entry;
    }
}
namespace System.Buffers
{
    /// <summary>Sin reserva propia: el recolector junta lo que se devuelve.</summary>
    public class ArrayPool<T>
    {
        private static ArrayPool<T>? shared;
        public static ArrayPool<T> Shared => shared ??= new ArrayPool<T>();
        public virtual T[] Rent(int length) => new T[length];
        public virtual void Return(T[] array, bool clear = false) { }
    }
}
namespace System.Threading
{
    public class SynchronizationContext
    {
        public static SynchronizationContext? Current => null;
        public virtual void Post(SendOrPostCallback work, object? state) => work(state);
    }
    public delegate void SendOrPostCallback(object? state);
    public enum ApartmentState { STA, MTA, Unknown }
}
namespace System.Reflection
{
    public sealed class PropertyInfo : MemberInfo
    {
        private readonly long type; private readonly int index, flags;
        internal PropertyInfo(long type, int index) { this.type = type; this.index = index; flags = NativeRuntime.MemberFlags(type, index); }
        public override string Name => NativeRuntime.MemberName(type, index);
        public override Tipo? DeclaringType => Tipo.FromHandle(type);
        public Tipo PropertyType => Tipo.FromHandle(NativeRuntime.MemberType(type, index));
        public bool CanRead => (flags & 1024) != 0;
        public bool CanWrite => (flags & 2048) != 0;
        // Solo se usan para saber si existe el accesor publico.
        public MethodInfo? GetSetMethod() => CanWrite && (flags & 32) == 0 ? new MethodInfo(type, index) : null;
        public MethodInfo? GetGetMethod() => CanRead && (flags & 8) != 0 ? new MethodInfo(type, index) : null;
        internal override bool Annotated => NativeRuntime.MemberAttribute(type, index, 0) >= 0;
        internal override object? Attribute(Tipo wanted) => MethodBase.AttributeOf(type, index, wanted);
        public object? GetValue(object? target) { if (!CanRead) throw new ArgumentException("Property get method was not found."); return NativeRuntime.PropertyGet(type, index, target); }
        public object? GetValue(object? target, object[]? position) => GetValue(target);
        public void SetValue(object? target, object? value) { if (!CanWrite) throw new ArgumentException("Property set method was not found."); NativeRuntime.PropertySet(type, index, target, value); }
        public void SetValue(object? target, object? value, object[]? position) => SetValue(target, value);
        public static bool op_Equality(PropertyInfo? a, PropertyInfo? b) => (object?)a == (object?)b || (object?)a != null && (object?)b != null && a!.type == b!.type && a.index == b.index;
        public static bool op_Inequality(PropertyInfo? a, PropertyInfo? b) => !op_Equality(a, b);
    }
}
namespace System.IO
{
    public class StringReader : Dolphin.IO.TextReader
    {
        private readonly string text; private int at;
        public StringReader(string text) { if (text == null) throw new ArgumentNullException("s"); this.text = text; }
        public override int Peek() => at < text.Length ? text[at] : -1;
        public override int Read() => at < text.Length ? text[at++] : -1;
    }
}
namespace Dolphin.Runtime
{
    /// <summary>Lo que las excepciones del conversor no guardan: causa y rastro.</summary>
    public static class ExceptionOps
    {
        public static global::System.Exception GetBaseException(global::System.Exception value) => value;
        public static global::System.Exception? get_InnerException(global::System.Exception value) => null;
        public static string get_StackTrace(global::System.Exception value) => "";
    }
    public static class MiscOps
    {
        public static bool CharEquals(ref char a, char b) => a == b;
        public static void ArrayCopyTo(global::System.Array a, global::System.Array b, int index) => global::System.Array.Copy(a, 0, b, index, a.Length);
        public static bool ByteTryParse(string? text, global::System.Globalization.NumberStyles style, global::System.IFormatProvider? provider, out byte value) 
        {
            value = 0; if (((int)style & 512) == 0) return byte.TryParse(text, out value);
            string digits = text == null ? "" : text.Trim(); int whole = 0; if (digits.Length == 0) return false;
            foreach (char c in digits) { int d = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; if (d < 0) return false; whole = whole * 16 + d; if (whole > 255) return false; }
            value = (byte)whole; return true;
        }
    }
    public static class IntPtrOps
    {
        public static readonly nint Zero = 0;
        public static bool op_Equality(nint a, nint b) => a == b;
        public static bool op_Inequality(nint a, nint b) => a != b;
        public static nint op_Addition(nint a, int b) => a + b;
        public static nint Add(nint a, int b) => a + b;
        public static int ToInt32(ref nint value) => (int)value;
    }
}
namespace System.Data.HashFunction
{
    public interface IHashFunction { byte[] ComputeHash(byte[] data); }
    /// <summary>xxHash de 32 bits, escrito desde la especificacion publica.</summary>
    public class xxHash : IHashFunction
    {
        private const uint P1 = 2654435761, P2 = 2246822519, P3 = 3266489917, P4 = 668265263, P5 = 374761393;
        public xxHash() { }
        public xxHash(int bits) { if (bits != 32) throw new ArgumentOutOfRangeException("hashSize"); }
        private static uint Turn(uint v, int by) => v << by | v >> 32 - by;
        private static uint Word(byte[] d, int at) => (uint)(d[at] | d[at + 1] << 8 | d[at + 2] << 16 | d[at + 3] << 24);
        private static uint Round(uint lane, uint word) => Turn(lane + word * P2, 13) * P1;
        public byte[] ComputeHash(byte[] data)
        {
            int at = 0, left = data.Length; uint h;
            if (left >= 16)
            {
                uint a = unchecked(P1 + P2), b = P2, c = 0, d = unchecked(0 - P1);
                for (; left >= 16; left -= 16, at += 16) { a = Round(a, Word(data, at)); b = Round(b, Word(data, at + 4)); c = Round(c, Word(data, at + 8)); d = Round(d, Word(data, at + 12)); }
                h = Turn(a, 1) + Turn(b, 7) + Turn(c, 12) + Turn(d, 18);
            }
            else h = P5;
            h += (uint)data.Length;
            for (; left >= 4; left -= 4, at += 4) h = Turn(h + Word(data, at) * P3, 17) * P4;
            for (; left > 0; left--, at++) h = Turn(h + data[at] * P5, 11) * P1;
            h ^= h >> 15; h *= P2; h ^= h >> 13; h *= P3; h ^= h >> 16;
            return new[] { (byte)h, (byte)(h >> 8), (byte)(h >> 16), (byte)(h >> 24) };
        }
    }
}
namespace Dolphin.Runtime
{
    /// <summary>Reemplazo de los metodos que el juego arma en ejecucion para pantalla dividida: guardar, cargar y reponer los campos estaticos de cada jugador.</summary>
    public static class StaticSwitch
    {
        public sealed class Holder { internal object?[]? Refs; internal byte[]? Raw; }
        private static readonly Holder defaults = new Holder();
        public static void Generate()
        {
            const global::System.Reflection.BindingFlags All = global::System.Reflection.BindingFlags.Static | global::System.Reflection.BindingFlags.Public | global::System.Reflection.BindingFlags.NonPublic;
            var owner = Tipo.GetType("StardewValley.LocalMultiplayer")!;
            owner.GetField("StaticVarHolderType", All)!.SetValue(null, typeof(Holder));
            owner.GetField("StaticSetDefault", All)!.SetValue(null, new global::System.Action<object>(Reset));
            owner.GetField("StaticSave", All)!.SetValue(null, new global::System.Action<object>(Save));
            owner.GetField("StaticLoad", All)!.SetValue(null, new global::System.Action<object>(Load));
            // Los valores iniciales son los que deja el arranque de cada clase, antes de que el juego los cambie.
            int count = NativeRuntime.PlayerStarts();
            for (int i = 0; i < count; i++) try { NativeRuntime.PlayerStart(i); } catch (global::System.Exception) { }
            Save(defaults); defaults.Refs = NativeRuntime.PlayerClone(defaults.Refs!);
        }
        /// <summary>Deja los campos de quien esta puesto como al arrancar. Cada jugador recibe su copia de los objetos.</summary>
        public static void Reset(object holder) { if (defaults.Refs != null) NativeRuntime.PlayerLoad(NativeRuntime.PlayerClone(defaults.Refs), defaults.Raw!); }
        private static void Save(object holder) { var to = (Holder)holder; if (to.Refs == null) { to.Refs = new object?[NativeRuntime.PlayerRefs()]; to.Raw = new byte[NativeRuntime.PlayerBytes()]; } NativeRuntime.PlayerSave(to.Refs, to.Raw!); }
        private static void Load(object holder) { var from = (Holder)holder; if (from.Refs != null) NativeRuntime.PlayerLoad(from.Refs, from.Raw!); }
    }
}
namespace Dolphin.Runtime
{
    /// <summary>Datos XNB leidos con los planes que arma el conversor para cada T que aparece aca.</summary>
    public static class ContentPlans
    {
        /// <summary>Si el programa trae su propio lector para T.</summary>
        public static bool IsCustom<T>() => NativeRuntime.ContentCustom(((Tipo)(object)typeof(T)).Handle) != 0;
        /// <summary>Lee un archivo entero; null si no existe.</summary>
        public static object? Read<T>(string path) => NativeRuntime.ContentRead(((Tipo)(object)typeof(T)).Handle, path);
        public static object? Run<T>(object input) => NativeRuntime.ContentRun(((Tipo)(object)typeof(T)).Handle, input);
    }
    public static class ContentFiles { public static bool Exists(string path) => NativeRuntime.ContentExists(path) != 0; public static byte[]? Data(string path) => NativeRuntime.ContentBytes(path); }
}
