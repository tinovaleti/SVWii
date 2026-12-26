
#pragma warning disable CS0436
using System;
namespace Dolphin.Runtime;
internal static class NativeRuntime
{
    internal static Delegate? DelegateCombine(Delegate? a,Delegate? b)=>throw new NotSupportedException("AOT intrinsic");
    internal static Delegate? DelegateRemove(Delegate? source,Delegate? value)=>throw new NotSupportedException("AOT intrinsic");
    internal static bool EnumHasFlag(object value,object flag)=>throw new NotSupportedException("AOT intrinsic");
    internal static long TypeOfObject(object value)=>throw new NotSupportedException("AOT intrinsic");
    internal static string TypeName(long handle,int full)=>throw new NotSupportedException("AOT intrinsic");
    internal static long TypeBase(long handle)=>throw new NotSupportedException("AOT intrinsic");
    internal static int TypeFlags(long handle)=>throw new NotSupportedException("AOT intrinsic");
    internal static bool TypeAssignable(long target,long actual)=>throw new NotSupportedException("AOT intrinsic");
    internal static int MemberCount(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static int TypeKind(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static string MemberName(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static int MemberFlags(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static long MemberType(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static int MemberParameterCount(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static long MemberParameter(long type,int index,int at)=>throw new NotSupportedException("AOT intrinsic");
    internal static int MemberAttribute(long type,int index,long attribute)=>throw new NotSupportedException("AOT intrinsic");
    internal static int MemberAttributeCount(long type,int index,int at)=>throw new NotSupportedException("AOT intrinsic");
    internal static string MemberAttributeText(long type,int index,int at,int text)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? FieldGet(long type,int index,object? target)=>throw new NotSupportedException("AOT intrinsic");
    internal static void FieldSet(long type,int index,object? target,object? value)=>throw new NotSupportedException("AOT intrinsic");
#if TRADUCTOR
    internal static Delegate MethodDelegate(long type,int index,object? target,long kind)=>throw new NotSupportedException("AOT intrinsic");
#else
    internal static Delegate MethodDelegate(long type,int index,object? target)=>throw new NotSupportedException("AOT intrinsic");
#endif
    internal static long XmlFind(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static long XmlObject(object? value)=>throw new NotSupportedException("AOT intrinsic");
    internal static long XmlNamed(long declared,string name)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlInfo(long plan,int what)=>throw new NotSupportedException("AOT intrinsic");
    internal static long XmlItem(long plan)=>throw new NotSupportedException("AOT intrinsic");
    internal static long XmlType(long plan)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlShape(long plan,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static long XmlPartPlan(long plan,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static string XmlText(long plan,int index,int item)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlPut(long plan,int index,int item,byte[] into,int at)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlPartNamed(long plan,string name,int after)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlShould(long plan,int index,object target)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? XmlGet(long plan,int index,object target)=>throw new NotSupportedException("AOT intrinsic");
    internal static void XmlSet(long plan,int index,object target,object? value)=>throw new NotSupportedException("AOT intrinsic");
    internal static object XmlCreate(long plan)=>throw new NotSupportedException("AOT intrinsic");
    internal static void XmlAdd(long plan,object target,object? value)=>throw new NotSupportedException("AOT intrinsic");
    internal static void ArrayShorten(object array,int length)=>throw new NotSupportedException("AOT intrinsic");
    internal static int XmlLength(object array)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? XmlAt(long plan,object array,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static object XmlArray(long plan,object?[] values,int count)=>throw new NotSupportedException("AOT intrinsic");
    internal static object TypeCreate(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? PropertyGet(long type,int index,object? target)=>throw new NotSupportedException("AOT intrinsic");
    internal static void PropertySet(long type,int index,object? target,object? value)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? TypeConstruct(long type,object?[] arguments)=>throw new NotSupportedException("AOT intrinsic");
    internal static Array DelegateList(Delegate value)=>throw new NotSupportedException("AOT intrinsic");
    internal static string ProgramVersion()=>throw new NotSupportedException("AOT intrinsic");
    internal static long GenericDefinition(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static long GenericMake(long type,long[] arguments)=>throw new NotSupportedException("AOT intrinsic");
    internal static int GenericCount(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static long GenericArgument(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static int ContentCustom(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static int ContentExists(string path)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? ContentRun(long type,object input)=>throw new NotSupportedException("AOT intrinsic");
    internal static byte[]? ContentBytes(string path)=>throw new NotSupportedException("AOT intrinsic");
    internal static object? ContentRead(long type,string path)=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerStarts()=>throw new NotSupportedException("AOT intrinsic");
    internal static long HeapCount(int types)=>throw new NotSupportedException("AOT intrinsic");
    internal static long HeapLive()=>throw new NotSupportedException("AOT intrinsic");
    internal static void HostExit(int code)=>throw new NotSupportedException("AOT intrinsic");
    internal static void HostState(int pointer,int player,int rumble,int alone)=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerStart(int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerRefs()=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerBytes()=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerSave(object?[] refs,byte[] raw)=>throw new NotSupportedException("AOT intrinsic");
    internal static int PlayerLoad(object?[] refs,byte[] raw)=>throw new NotSupportedException("AOT intrinsic");
    internal static object?[] PlayerClone(object?[] refs)=>throw new NotSupportedException("AOT intrinsic");
    internal static int ProgramTypeCount()=>throw new NotSupportedException("AOT intrinsic");
    internal static long ProgramType(int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static long ProgramTypeFind(string name)=>throw new NotSupportedException("AOT intrinsic");
    internal static int EnumCount(long type)=>throw new NotSupportedException("AOT intrinsic");
    internal static string EnumName(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static long EnumValue(long type,int index)=>throw new NotSupportedException("AOT intrinsic");
    internal static object EnumBox(long type,long value)=>throw new NotSupportedException("AOT intrinsic");
    internal static int IdentityHash(object value)=>throw new NotSupportedException("AOT intrinsic");
    internal static long BoxedInteger(object value)=>throw new NotSupportedException("AOT intrinsic");
    internal static void ArrayBlockCopy(Array from,int fromOffset,Array to,int toOffset,int count)=>throw new NotSupportedException("AOT intrinsic");
    internal static bool DelegateEqual(Delegate? a,Delegate? b)=>throw new NotSupportedException("AOT intrinsic");
}
/// <summary>System.Environment members that make sense on a single-threaded console.</summary>
public static class Environment
{
    public static void Exit(int exitCode)=>NativeRuntime.HostExit(exitCode);
    public static string NewLine=>"\n";
    public static int CurrentManagedThreadId=>1;
    public static int ProcessorCount=>1;
    public static int TickCount=>(int)(Dolphin.Timing.Clock.Timestamp/1000);
    public static long TickCount64=>Dolphin.Timing.Clock.Timestamp/1000;
    public static string[] GetCommandLineArgs()=>new string[0];
    public static global::System.OperatingSystem OSVersion=>global::System.OperatingSystem.Current;
    public enum SpecialFolder { ApplicationData=26, LocalApplicationData=28, Personal=5, MyDocuments=5, UserProfile=40, Desktop=0 }
    public static string GetFolderPath(SpecialFolder folder)=>"sd:/svwii";
    public static string? GetEnvironmentVariable(string name)=>null;
    public static string StackTrace=>"";
    public static string MachineName=>"Wii";
    public static string UserName=>"Wii";
    public static long WorkingSet=>0;
}
/// <summary>Multicast delegate operations (events).</summary>
public static class DelegateOps
{
    public static Delegate? Combine(Delegate? a,Delegate? b)=>NativeRuntime.DelegateCombine(a,b);
    public static Delegate[] GetInvocationList(Delegate value)=>(Delegate[])NativeRuntime.DelegateList(value);
    public static Delegate? Remove(Delegate? source,Delegate? value)=>NativeRuntime.DelegateRemove(source,value);
    public static Delegate CreateDelegate(Type type,global::System.Reflection.MethodInfo method)=>method.CreateDelegate(type);
    public static Delegate CreateDelegate(Type type,object? target,global::System.Reflection.MethodInfo method)=>method.CreateDelegate(type,target);
    public static bool op_Equality(Delegate? a,Delegate? b)=>NativeRuntime.DelegateEqual(a,b);
    public static bool op_Inequality(Delegate? a,Delegate? b)=>!NativeRuntime.DelegateEqual(a,b);
}
/// <summary>Instance comparisons of primitive values; the receiver arrives by address.</summary>
public static class PrimitiveOps
{
    public static int CompareTo(ref int a,int b)=>a<b?-1:a>b?1:0;
    public static int CompareTo(ref uint a,uint b)=>a<b?-1:a>b?1:0;
    public static int CompareTo(ref long a,long b)=>a<b?-1:a>b?1:0;
    public static int CompareTo(ref ulong a,ulong b)=>a<b?-1:a>b?1:0;
    public static int CompareTo(ref byte a,byte b)=>a-b;
    public static int CompareTo(ref char a,char b)=>a-b;
    public static int CompareTo(ref bool a,bool b)=>a==b?0:a?1:-1;
    public static int CompareTo(ref float a,float b)=>a<b?-1:a>b?1:a==b?0:a!=a?(b!=b?0:-1):1;
    public static int HashInt32(ref int a)=>a;
    public static int HashUInt32(ref uint a)=>(int)a;
    public static int HashInt64(ref long a)=>(int)a^(int)(a>>32);
    public static int HashUInt64(ref ulong a)=>(int)a^(int)(a>>32);
    public static int HashByte(ref byte a)=>a;
    public static int HashSByte(ref sbyte a)=>a;
    public static int HashInt16(ref short a)=>a;
    public static int HashUInt16(ref ushort a)=>a;
    public static int HashChar(ref char a)=>a|a<<16;
    public static int HashBoolean(ref bool a)=>a?1:0;
    public static int HashSingle(ref float a)=>a==0f?0:Dolphin.Numerics.BitConverter.SingleToInt32Bits(a);
    public static int HashDouble(ref double a)=>a==0d?0:HashInt64Bits(global::System.BitConverter.DoubleToInt64Bits(a));
    private static int HashInt64Bits(long bits)=>(int)bits^(int)(bits>>32);
    public static int CompareTo(ref double a,double b)=>a<b?-1:a>b?1:a==b?0:a!=a?(b!=b?0:-1):1;
}
/// <summary>System.Lazy without thread coordination.</summary>
public sealed class Lazy<T>
{
    private Func<T>? factory;private T value=default!;private bool created;
    public Lazy(Func<T> valueFactory){if(valueFactory==null)throw new ArgumentNullException("valueFactory");factory=valueFactory;}
    public Lazy(Func<T> valueFactory,bool isThreadSafe):this(valueFactory){}
    public bool IsValueCreated=>created;
    public T Value{get{if(!created){value=factory!();created=true;factory=null;}return value;}}
}
/// <summary>Managed code runs on one cooperative thread, so plain reads and writes are enough.</summary>
public static class Interlocked
{
    public static T CompareExchange<T>(ref T location,T value,T comparand) where T:class?{T old=location;if((object?)old==(object?)comparand)location=value;return old;}
    public static int CompareExchange(ref int location,int value,int comparand){int old=location;if(old==comparand)location=value;return old;}
    public static long CompareExchange(ref long location,long value,long comparand){long old=location;if(old==comparand)location=value;return old;}
    public static T Exchange<T>(ref T location,T value) where T:class?{T old=location;location=value;return old;}
    public static int Exchange(ref int location,int value){int old=location;location=value;return old;}
    public static int Increment(ref int location)=>++location;
    public static long Increment(ref long location)=>++location;
    public static int Decrement(ref int location)=>--location;
    public static long Decrement(ref long location)=>--location;
    public static int Add(ref int location,int value)=>location+=value;
}
public static class Monitor
{
    public static void Enter(object value){if(value==null)throw new ArgumentNullException("obj");}
    public static void Enter(object value,ref bool taken){if(value==null)throw new ArgumentNullException("obj");taken=true;}
    public static void Exit(object value){if(value==null)throw new ArgumentNullException("obj");}
}
public static class EnumOps
{
    public static bool HasFlag(object value,object flag)=>NativeRuntime.EnumHasFlag(value,flag);
    internal static long Integer(object value)=>NativeRuntime.BoxedInteger(value);
    public static object ToObject(Type type,int value)=>NativeRuntime.EnumBox(type.Handle,value);
    public static object ToObject(Type type,short value)=>NativeRuntime.EnumBox(type.Handle,value);
    public static object ToObject(Type type,byte value)=>NativeRuntime.EnumBox(type.Handle,value);
    public static object ToObject(Type type,long value)=>NativeRuntime.EnumBox(type.Handle,value);
    public static object ToObject(Type type,object value)=>NativeRuntime.EnumBox(type.Handle,NativeRuntime.BoxedInteger(value));
    public static string[] GetNames(Type type){var made=new string[NativeRuntime.EnumCount(type.Handle)];for(int i=0;i<made.Length;i++)made[i]=NativeRuntime.EnumName(type.Handle,i);return made;}
    public static Array GetValues(Type type){var made=new object[NativeRuntime.EnumCount(type.Handle)];for(int i=0;i<made.Length;i++)made[i]=NativeRuntime.EnumBox(type.Handle,NativeRuntime.EnumValue(type.Handle,i));return made;}
    public static T[] GetValues<T>() where T:struct{long type=typeof(T).Handle();var made=new T[NativeRuntime.EnumCount(type)];for(int i=0;i<made.Length;i++)made[i]=(T)NativeRuntime.EnumBox(type,NativeRuntime.EnumValue(type,i));return made;}
    public static string[] GetNames<T>() where T:struct=>GetNames(Of(typeof(T)));
    private static Type Of(global::System.Type type)=>(Type)(object)type;
    private static long Handle(this global::System.Type type)=>((Type)(object)type).Handle;
    public static string? GetName(Type type,object value){long wanted=NativeRuntime.BoxedInteger(value);int count=NativeRuntime.EnumCount(type.Handle);for(int i=0;i<count;i++)if(NativeRuntime.EnumValue(type.Handle,i)==wanted)return NativeRuntime.EnumName(type.Handle,i);return null;}
    public static bool IsDefined(Type type,object value)
    {
        int count=NativeRuntime.EnumCount(type.Handle);
        if(value is string name){for(int i=0;i<count;i++)if(NativeRuntime.EnumName(type.Handle,i)==name)return true;return false;}
        return GetName(type,value)!=null;
    }
    private static bool Read(long type,string? text,bool ignoreCase,out long value)
    {
        value=0;if(text==null)return false;int count=NativeRuntime.EnumCount(type);bool any=false;
        foreach(var piece in text.Split(','))
        {
            var part=piece.Trim();if(part.Length==0)return false;bool found=false;
            for(int i=0;i<count&&!found;i++){var name=NativeRuntime.EnumName(type,i);if(name==part||ignoreCase&&string.Equals(name,part,StringComparison.OrdinalIgnoreCase)){value|=NativeRuntime.EnumValue(type,i);found=true;}}
            if(!found){if(!long.TryParse(part,out long number))return false;value|=number;}
            any=true;
        }
        return any;
    }
    public static object Parse(Type type,string value)=>Parse(type,value,false);
    public static object Parse(Type type,string value,bool ignoreCase){if(value==null)throw new ArgumentNullException("value");if(!Read(type.Handle,value,ignoreCase,out long found))throw new ArgumentException("Requested value '"+value+"' was not found.");return NativeRuntime.EnumBox(type.Handle,found);}
    public static T Parse<T>(string value) where T:struct=>(T)Parse(Of(typeof(T)),value,false);
    public static T Parse<T>(string value,bool ignoreCase) where T:struct=>(T)Parse(Of(typeof(T)),value,ignoreCase);
    public static bool TryParse<T>(string? value,out T result) where T:struct=>TryParse(value,false,out result);
    public static bool TryParse<T>(string? value,bool ignoreCase,out T result) where T:struct{long type=typeof(T).Handle();if(!Read(type,value,ignoreCase,out long found)){result=default;return false;}result=(T)NativeRuntime.EnumBox(type,found);return true;}
    public static int CompareTo(object value,object? other){if(other==null)return 1;long a=NativeRuntime.BoxedInteger(value),b=NativeRuntime.BoxedInteger(other);return a<b?-1:a>b?1:0;}
}
