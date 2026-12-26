#pragma warning disable CS0436
using System.Collections.Generic;
using Dolphin.Runtime;
using Tipo = Dolphin.Runtime.Type;
// Reflexion sobre las tablas que el conversor deja en el programa: solo existe lo que el juego puede llegar a pedir.
namespace System.Reflection
{
    [Flags] public enum BindingFlags { Default = 0, IgnoreCase = 1, DeclaredOnly = 2, Instance = 4, Static = 8, Public = 16, NonPublic = 32, FlattenHierarchy = 64, InvokeMethod = 256, CreateInstance = 512, GetField = 1024, SetField = 2048, GetProperty = 4096, SetProperty = 8192 }
    public abstract class MemberInfo
    {
        public abstract string Name { get; }
        public virtual Tipo? DeclaringType => null;
        public virtual Tipo? ReflectedType => DeclaringType;
        public virtual object[] GetCustomAttributes(bool inherit) => new object[0];
        public virtual object[] GetCustomAttributes(Tipo type, bool inherit) => new object[0];
        internal virtual object? Attribute(Tipo wanted) => null;
        internal virtual bool Annotated => false;
        public override string ToString() => Name;
        public static bool op_Equality(MemberInfo? a, MemberInfo? b) => (object?)a == (object?)b || (object?)a != null && (object?)b != null && a!.GetType() == b!.GetType() && a.Name == b.Name && Tipo.Equals(a.DeclaringType, b.DeclaringType);
        public static bool op_Inequality(MemberInfo? a, MemberInfo? b) => !op_Equality(a, b);
    }
    internal static class Members
    {
        internal const int Method = 1, Constructor = 2, Static = 4, Public = 8, Literal = 16, ReadOnly = 32;
        internal static bool Wanted(int flags, BindingFlags wanted) => ((wanted & ((flags & Static) != 0 ? BindingFlags.Static : BindingFlags.Instance)) != 0) && ((wanted & ((flags & Public) != 0 ? BindingFlags.Public : BindingFlags.NonPublic)) != 0);
    }
    public sealed class FieldInfo : MemberInfo
    {
        private readonly long type; private readonly int index, flags;
        internal FieldInfo(long type, int index) { this.type = type; this.index = index; flags = NativeRuntime.MemberFlags(type, index); }
        public override string Name => NativeRuntime.MemberName(type, index);
        public override Tipo? DeclaringType => Tipo.FromHandle(type);
        public Tipo FieldType => Tipo.FromHandle(NativeRuntime.MemberType(type, index));
        public bool IsStatic => (flags & Members.Static) != 0;
        public bool IsPublic => (flags & Members.Public) != 0;
        public bool IsLiteral => (flags & Members.Literal) != 0;
        public bool IsInitOnly => (flags & Members.ReadOnly) != 0;
        internal override bool Annotated => NativeRuntime.MemberAttribute(type, index, 0) >= 0;
        internal override object? Attribute(Tipo wanted) => MethodBase.AttributeOf(type, index, wanted);
        public object? GetValue(object? target) { if (!IsStatic && target == null) throw new ArgumentNullException("target"); return NativeRuntime.FieldGet(type, index, target); }
        public void SetValue(object? target, object? value) { if (!IsStatic && target == null) throw new ArgumentNullException("target"); NativeRuntime.FieldSet(type, index, target, value); }
        public static bool op_Equality(FieldInfo? a, FieldInfo? b) => (object?)a == (object?)b || (object?)a != null && (object?)b != null && a!.type == b!.type && a.index == b.index;
        public static bool op_Inequality(FieldInfo? a, FieldInfo? b) => !op_Equality(a, b);
    }
    public sealed class ParameterInfo
    {
        internal ParameterInfo(string name, Tipo type, int position) { Name = name; ParameterType = type; Position = position; }
        public string Name { get; }
        public Tipo ParameterType { get; }
        public int Position { get; }
    }
    public abstract class MethodBase : MemberInfo
    {
        internal readonly long type; internal readonly int index, flags;
        internal MethodBase(long type, int index) { this.type = type; this.index = index; flags = NativeRuntime.MemberFlags(type, index); }
        public override string Name => NativeRuntime.MemberName(type, index);
        public override Tipo? DeclaringType => Tipo.FromHandle(type);
        internal override bool Annotated => NativeRuntime.MemberAttribute(type, index, 0) >= 0;
        internal override object? Attribute(Tipo wanted) => AttributeOf(type, index, wanted);
        internal static object? AttributeOf(long type, int index, Tipo wanted)
        {
            int at = NativeRuntime.MemberAttribute(type, index, wanted.Handle); if (at < 0) return null;
            int count = NativeRuntime.MemberAttributeCount(type, index, at); if (count < 0) return NativeRuntime.TypeCreate(wanted.Handle);
            var texts = new string[count]; for (int i = 0; i < count; i++) texts[i] = NativeRuntime.MemberAttributeText(type, index, at, i);
            return NativeRuntime.TypeConstruct(wanted.Handle, new object?[] { texts });
        }
        public bool IsStatic => (flags & Members.Static) != 0;
        public bool IsPublic => (flags & Members.Public) != 0;
        public ParameterInfo[] GetParameters()
        {
            var made = new ParameterInfo[NativeRuntime.MemberParameterCount(type, index)];
            for (int i = 0; i < made.Length; i++) made[i] = new ParameterInfo("arg" + i, Tipo.FromHandle(NativeRuntime.MemberParameter(type, index, i)), i);
            return made;
        }
    }
    public sealed class MethodInfo : MethodBase
    {
        internal MethodInfo(long type, int index) : base(type, index) { }
        public Tipo ReturnType => Tipo.FromHandle(NativeRuntime.MemberType(type, index));
#if TRADUCTOR
        // El traductor de la consola necesita saber de que tipo es el delegado.
        public Delegate CreateDelegate(Tipo delegateType) => NativeRuntime.MethodDelegate(type, index, null, delegateType.Handle);
        public Delegate CreateDelegate(Tipo delegateType, object? target) => NativeRuntime.MethodDelegate(type, index, target, delegateType.Handle);
        public T CreateDelegate<T>() where T : Delegate => (T)NativeRuntime.MethodDelegate(type, index, null, ((Tipo)(object)typeof(T)).Handle);
#else
        public Delegate CreateDelegate(Tipo delegateType) => NativeRuntime.MethodDelegate(type, index, null);
        public Delegate CreateDelegate(Tipo delegateType, object? target) => NativeRuntime.MethodDelegate(type, index, target);
        public T CreateDelegate<T>() where T : Delegate => (T)NativeRuntime.MethodDelegate(type, index, null);
#endif
        public static bool op_Equality(MethodInfo? a, MethodInfo? b) => (object?)a == (object?)b || (object?)a != null && (object?)b != null && a!.type == b!.type && a.index == b.index;
        public static bool op_Inequality(MethodInfo? a, MethodInfo? b) => !op_Equality(a, b);
    }
    public sealed class AssemblyName { private readonly string name; public AssemblyName(string name) { this.name = name; } public string Name => name; public Dolphin.Runtime.Version Version => new Dolphin.Runtime.Version(1, 6, 15, 0); }
    public sealed class Assembly
    {
        internal static readonly Assembly Program = new Assembly();
        private static Tipo[]? types;
        public static Assembly GetExecutingAssembly() => Program;
        public static Assembly GetEntryAssembly() => Program;
        public static Assembly GetAssembly(Tipo type) => Program;
        public string FullName => "Stardew Valley";
        public string Location => "";
        public AssemblyName GetName() => new AssemblyName("Stardew Valley");
        public Tipo? GetType(string name) => Tipo.GetType(name);
        public Tipo[] GetTypes()
        {
            if (types != null) return types;
            var made = new Tipo[NativeRuntime.ProgramTypeCount()]; for (int i = 0; i < made.Length; i++) made[i] = Tipo.FromHandle(NativeRuntime.ProgramType(i));
            return types = made;
        }
    }
    public static class CustomAttributeExtensions
    {
        public static T? GetCustomAttribute<T>(MemberInfo element) where T : class => element.Annotated ? (T?)element.Attribute((Tipo)(object)typeof(T)) : null;
        public static T? GetCustomAttribute<T>(MemberInfo element, bool inherit) where T : class => element.Annotated ? (T?)element.Attribute((Tipo)(object)typeof(T)) : null;
        public static T? GetCustomAttribute<T>(Assembly element) where T : class
            => ((Tipo)(object)typeof(T)).Handle == ((Tipo)(object)typeof(Dolphin.Runtime.InformationalVersion)).Handle ? (T)(object)new Dolphin.Runtime.InformationalVersion(NativeRuntime.ProgramVersion()) : null;
    }
}
namespace Dolphin.Runtime
{
    /// <summary>AssemblyInformationalVersionAttribute, con el texto que declara el programa.</summary>
    public sealed class InformationalVersion : Attribute { public InformationalVersion(string version) { Text = version; } private string Text { get; } public string get_InformationalVersion() => Text; }
}
