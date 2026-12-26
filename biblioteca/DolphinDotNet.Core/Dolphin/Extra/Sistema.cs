#pragma warning disable CS0436
using System.Collections;
using System.Collections.Generic;
using Dolphin.Runtime;
using Tipo = Dolphin.Runtime.Type;
// Piezas de .NET que no estaban: van con su nombre real, el conversor las encuentra por ese nombre.
namespace System
{
    public enum PlatformID { Win32S, Win32Windows, Win32NT, WinCE, Unix, Xbox, MacOSX, Other }
    public sealed class OperatingSystem
    {
        internal static readonly OperatingSystem Current = new OperatingSystem();
        public PlatformID Platform => PlatformID.Unix;
        public Dolphin.Runtime.Version Version => new Dolphin.Runtime.Version(1, 0);
        public string VersionString => "Wii";
        public override string ToString() => "Wii";
    }
    public class UnhandledExceptionEventArgs : Dolphin.Runtime.EventArgs
    {
        public UnhandledExceptionEventArgs(object exception, bool terminating) { ExceptionObject = exception; IsTerminating = terminating; }
        public object ExceptionObject { get; }
        public bool IsTerminating { get; }
    }
    public delegate void UnhandledExceptionEventHandler(object sender, UnhandledExceptionEventArgs e);
    public sealed class AppDomain
    {
        private static readonly AppDomain current = new AppDomain();
        public static AppDomain CurrentDomain => current;
        public event UnhandledExceptionEventHandler? UnhandledException { add { } remove { } }
        public Reflection.Assembly[] GetAssemblies() => new Reflection.Assembly[] { Reflection.Assembly.Program };
        public string BaseDirectory => "sd:/svwii/";
    }
    public class WeakReference
    {
        public WeakReference(object? target) { Target = target; }
        public virtual object? Target { get; set; }
        public virtual bool IsAlive => Target != null;
    }
    public readonly struct Index
    {
        private readonly int value; // los que cuentan desde el final van invertidos, como en el original
        public Index(int value, bool fromEnd = false) { if (value < 0) throw new ArgumentOutOfRangeException("value"); this.value = fromEnd ? ~value : value; }
        public static Index Start => new Index(0);
        public static Index End => new Index(0, true);
        public static Index FromStart(int value) => new Index(value);
        public static Index FromEnd(int value) => new Index(value, true);
        public int Value => value < 0 ? ~value : value;
        public bool IsFromEnd => value < 0;
        public int GetOffset(int length) => value < 0 ? length - ~value : value;
        public static implicit operator Index(int value) => new Index(value);
    }
    public readonly struct Range
    {
        public Range(Index start, Index end) { Start = start; End = end; }
        public Index Start { get; }
        public Index End { get; }
        public static Range StartAt(Index start) => new Range(start, Index.End);
        public static Range EndAt(Index end) => new Range(Index.Start, end);
        public static Range All => new Range(Index.Start, Index.End);
    }
    public static class Buffer
    {
        // Solo copia entre arreglos numericos, que es lo que permite el original.
        public static void BlockCopy(Array src, int srcOffset, Array dst, int dstOffset, int count) => NativeRuntime.ArrayBlockCopy(src, srcOffset, dst, dstOffset, count);
    }
}
namespace System.Collections
{
    public sealed class BitArray : IEnumerable
    {
        private int[] words; private int length;
        public BitArray(int length) : this(length, false) { }
        public BitArray(int length, bool value) { words = new int[(length + 31) / 32]; this.length = length; if (value) for (int i = 0; i < words.Length; i++) words[i] = -1; }
        public BitArray(bool[] values) : this(values.Length) { for (int i = 0; i < values.Length; i++) this[i] = values[i]; }
        public BitArray(byte[] bytes) : this(bytes.Length * 8) { for (int i = 0; i < length; i++) this[i] = (bytes[i >> 3] >> (i & 7) & 1) != 0; }
        public int Count => length;
        public int Length
        {
            get => length;
            set { if ((value + 31) / 32 > words.Length) { var grown = new int[(value + 31) / 32]; for (int i = 0; i < words.Length; i++) grown[i] = words[i]; words = grown; } for (int i = value; i < length; i++) this[i] = false; length = value; }
        }
        public bool this[int index] { get => Get(index); set => Set(index, value); }
        public bool Get(int index) { if ((uint)index >= (uint)length) throw new ArgumentOutOfRangeException("index"); return (words[index >> 5] >> (index & 31) & 1) != 0; }
        public void Set(int index, bool value) { if ((uint)index >= (uint)length) throw new ArgumentOutOfRangeException("index"); if (value) words[index >> 5] |= 1 << (index & 31); else words[index >> 5] &= ~(1 << (index & 31)); }
        public void SetAll(bool value) { for (int i = 0; i < length; i++) Set(i, value); }
        public void CopyTo(Array array, int index)
        {
            if (array is byte[] bytes) { for (int i = 0; i < (length + 7) / 8; i++) bytes[index + i] = 0; for (int i = 0; i < length; i++) if (Get(i)) bytes[index + (i >> 3)] |= (byte)(1 << (i & 7)); }
            else if (array is int[] numbers) for (int i = 0; i < (length + 31) / 32; i++) numbers[index + i] = words[i];
            else if (array is bool[] flags) for (int i = 0; i < length; i++) flags[index + i] = Get(i);
        }
        public IEnumerator GetEnumerator() { for (int i = 0; i < length; i++) yield return Get(i); }
    }
}
namespace System.Collections.Generic
{
    public sealed class ReferenceEqualityComparer : IEqualityComparer<object?>
    {
        public static ReferenceEqualityComparer Instance { get; } = new ReferenceEqualityComparer();
        public new bool Equals(object? a, object? b) => ReferenceEquals(a, b);
        public int GetHashCode(object? value) => Dolphin.Runtime.HelperOps.GetHashCode(value);
    }
}
namespace System.Runtime.InteropServices
{
    public struct OSPlatform
    {
        private string name;
        public static OSPlatform Create(string name) => new OSPlatform { name = name };
        public static OSPlatform Linux => Create("LINUX");
        public static OSPlatform OSX => Create("OSX");
        public static OSPlatform Windows => Create("WINDOWS");
        internal string Name => name;
    }
    public static class RuntimeInformation
    {
        // La Wii no es ninguna de las tres: el juego se queda con el camino sin funciones del sistema.
        public static bool IsOSPlatform(OSPlatform platform) => false;
        public static string FrameworkDescription => "AOT";
        public static string OSDescription => "Wii";
    }
}
namespace System.Threading
{
    // Un solo hilo ejecuta el juego: los cerrojos nunca esperan.
    public class ReaderWriterLockSlim
    {
        public void EnterReadLock() { } public void ExitReadLock() { } public void EnterWriteLock() { } public void ExitWriteLock() { }
        public void EnterUpgradeableReadLock() { } public void ExitUpgradeableReadLock() { } public void Dispose() { }
    }
    public class EventWaitHandle
    {
        private bool signaled; protected EventWaitHandle(bool initial) { signaled = initial; }
        public bool Set() { signaled = true; return true; } public bool Reset() { signaled = false; return true; }
        public virtual bool WaitOne() => signaled; public virtual bool WaitOne(int milliseconds) => signaled;
    }
    public sealed class ManualResetEvent : EventWaitHandle { public ManualResetEvent(bool initial) : base(initial) { } }
    public sealed class AutoResetEvent : EventWaitHandle { public AutoResetEvent(bool initial) : base(initial) { } }
}
namespace System.Diagnostics
{
    // No hay otros programas: pedir uno no hace nada; al cerrar, el programa termina solo.
    public class ProcessStartInfo
    {
        public ProcessStartInfo() { } public ProcessStartInfo(string fileName) { FileName = fileName; } public ProcessStartInfo(string fileName, string arguments) { FileName = fileName; Arguments = arguments; }
        public string FileName { get; set; } = ""; public string Arguments { get; set; } = ""; public string Verb { get; set; } = "";
        public bool UseShellExecute { get; set; } public bool CreateNoWindow { get; set; } public bool RedirectStandardOutput { get; set; } public bool RedirectStandardError { get; set; } public bool RedirectStandardInput { get; set; }
    }
    public class Process
    {
        public static Process GetCurrentProcess() => new Process();
        public static Process? Start(ProcessStartInfo info) => null;
        public static Process? Start(string fileName) => null;
        public void Kill() { }
        public void Dispose() { }
    }
    public class StackFrame { public int GetFileLineNumber() => 0; public string GetFileName() => ""; }
    public class StackTrace
    {
        public StackTrace() { } public StackTrace(bool files) { } public StackTrace(Exception error) { } public StackTrace(int skip) { }
        public virtual int FrameCount => 0; public virtual StackFrame? GetFrame(int index) => null; public virtual StackFrame[] GetFrames() => new StackFrame[0];
        public override string ToString() => "";
    }
}

namespace Dolphin.Runtime
{
    using global::System;
    /// <summary>Lo que el conversor busca en RuntimeHelpers, aparte de InitializeArray.</summary>
    public static class HelperOps
    {
        public static T[] GetSubArray<T>(T[] array, Range range)
        {
            if (array == null) throw new ArgumentNullException("array");
            int start = range.Start.GetOffset(array.Length), end = range.End.GetOffset(array.Length);
            if ((uint)end > (uint)array.Length || (uint)start > (uint)end) throw new ArgumentOutOfRangeException("length");
            var made = new T[end - start]; for (int i = 0; i < made.Length; i++) made[i] = array[start + i]; return made;
        }
        // Por identidad: no llama a lo que cada tipo haya definido.
        public static int GetHashCode(object? value) => value == null ? 0 : NativeRuntime.IdentityHash(value);
    }
}
