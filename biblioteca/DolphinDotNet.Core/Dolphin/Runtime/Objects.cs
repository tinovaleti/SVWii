using System;
using System.Collections.Generic;
namespace Dolphin.Runtime;
public class EventArgs { public static readonly EventArgs Empty=new EventArgs(); public EventArgs(){} }
/// <summary>Attributes are metadata only; the class exists so that derived types convert.</summary>
public abstract class Attribute { protected Attribute(){} }
/// <summary>The collector never runs finalizers, so suppression has nothing to do.</summary>
public static class GC
{
    public static void SuppressFinalize(object value){}
    public static long GetTotalMemory(bool collect)=>NativeRuntime.HeapLive();
    public static void Collect(){}
    public static void Collect(int generation){}
    public static void Collect(int generation,GCCollectionMode mode){}
    public static void KeepAlive(object? value){}
    internal static void Finalized(object value){}
}
public static class ByteOps
{
    private static void Check(byte[] value,int start,int count){if(value==null)throw new ArgumentNullException("value");if(start<0||start>value.Length-count)throw new ArgumentOutOfRangeException("startIndex");}
    public static byte[] GetBytes(int value)=>new[]{(byte)value,(byte)(value>>8),(byte)(value>>16),(byte)(value>>24)};
    public static byte[] GetBytes(uint value)=>GetBytes((int)value);
    public static byte[] GetBytes(long value){var result=new byte[8];for(int i=0;i<8;i++)result[i]=(byte)(value>>(i*8));return result;}
    public static byte[] GetBytes(float value)=>GetBytes(Dolphin.Numerics.BitConverter.SingleToInt32Bits(value));
    public static int ToInt32(byte[] value,int startIndex){Check(value,startIndex,4);return value[startIndex]|value[startIndex+1]<<8|value[startIndex+2]<<16|value[startIndex+3]<<24;}
    public static uint ToUInt32(byte[] value,int startIndex)=>(uint)ToInt32(value,startIndex);
    public static long ToInt64(byte[] value,int startIndex){Check(value,startIndex,8);uint low=(uint)ToInt32(value,startIndex);uint high=(uint)ToInt32(value,startIndex+4);return (long)((ulong)high<<32|low);}
    public static float ToSingle(byte[] value,int startIndex)=>Dolphin.Numerics.BitConverter.Int32BitsToSingle(ToInt32(value,startIndex));
}
/// <summary>128-bit identifier kept as two halves in .NET byte order.</summary>
public readonly struct Guid : IEquatable<Guid>, IComparable<Guid>
{
    public static readonly Guid Empty=default;
    private static Dolphin.Numerics.Random? random;
    private readonly long low,high;
    private Guid(long low,long high){this.low=low;this.high=high;}
    public Guid(byte[] bytes){if(bytes==null)throw new ArgumentNullException("b");if(bytes.Length!=16)throw new ArgumentException("Guid needs 16 bytes.");low=ByteOps.ToInt64(bytes,0);high=ByteOps.ToInt64(bytes,8);}
    public static Guid NewGuid()
    {
        if(random==null)random=new Dolphin.Numerics.Random((int)Dolphin.Timing.Clock.Timestamp);
        var bytes=new byte[16];for(int i=0;i<16;i++)bytes[i]=(byte)random.Next(256);
        bytes[7]=(byte)(bytes[7]&15|64);bytes[8]=(byte)(bytes[8]&63|128);return new Guid(bytes);
    }
    public byte[] ToByteArray(){var result=new byte[16];for(int i=0;i<8;i++){result[i]=(byte)(low>>(i*8));result[i+8]=(byte)(high>>(i*8));}return result;}
    public static bool operator==(Guid a,Guid b)=>a.low==b.low&&a.high==b.high;
    public static bool operator!=(Guid a,Guid b)=>!(a==b);
    public bool Equals(Guid other)=>this==other;
    public override bool Equals(object? value)=>value is Guid other&&this==other;
    // Mismo orden que .NET: los tres primeros campos como numeros y los ocho ultimos bytes de izquierda a derecha.
    public int CompareTo(Guid other)
    {
        uint a=(uint)low,b=(uint)other.low;if(a!=b)return a<b?-1:1;
        for(int shift=32;shift<64;shift+=16){int c=(int)(low>>shift)&0xffff,d=(int)(other.low>>shift)&0xffff;if(c!=d)return c<d?-1:1;}
        for(int shift=0;shift<64;shift+=8){int c=(int)(high>>shift)&255,d=(int)(other.high>>shift)&255;if(c!=d)return c<d?-1:1;}
        return 0;
    }
    public override int GetHashCode()=>(int)low^(int)(low>>32)^(int)high^(int)(high>>32);
    public override string ToString()
    {
        const string digits="0123456789abcdef";var b=ToByteArray();var order=new[]{3,2,1,0,5,4,7,6,8,9,10,11,12,13,14,15};string text="";
        for(int i=0;i<16;i++){if(i==4||i==6||i==8||i==10)text=text+"-";text=text+digits[b[order[i]]>>4].ToString()+digits[b[order[i]]&15].ToString();}
        return text;
    }
}
public sealed class Version : IComparable<Version>
{
    public Version(int major,int minor):this(major,minor,-1,-1){}
    public Version(int major,int minor,int build):this(major,minor,build,-1){}
    public Version(int major,int minor,int build,int revision){Major=major;Minor=minor;Build=build;Revision=revision;}
    public int Major {get;} public int Minor {get;} public int Build {get;} public int Revision {get;}
    private static int Order(int a,int b)=>a<b?-1:a>b?1:0;
    public int CompareTo(Version? other)
    {
        if((object?)other==null)return 1;
        int result=Order(Major,other.Major);if(result==0)result=Order(Minor,other.Minor);if(result==0)result=Order(Build,other.Build);if(result==0)result=Order(Revision,other.Revision);return result;
    }
    public static bool op_LessThan(Version a,Version b)=>a.CompareTo(b)<0;
    public static bool op_LessThanOrEqual(Version a,Version b)=>a.CompareTo(b)<=0;
    public static bool op_GreaterThan(Version a,Version b)=>a.CompareTo(b)>0;
    public static bool op_GreaterThanOrEqual(Version a,Version b)=>a.CompareTo(b)>=0;
    public string ToString(int parts){string text=Major.ToString();if(parts>1)text+="."+Minor.ToString();if(parts>2)text+="."+Build.ToString();if(parts>3)text+="."+Revision.ToString();return text;}
    public override string ToString(){string text=Major.ToString()+"."+Minor.ToString();if(Build>=0)text=text+"."+Build.ToString();if(Revision>=0)text=text+"."+Revision.ToString();return text;}
}
/// <summary>Managed code has one thread; starting another is not supported.</summary>
public sealed class Thread
{
    private static Thread? current;
    private readonly Action? work;private Thread(){}
    // Un hilo nuevo corre completo al iniciarse: hay un solo procesador y el juego solo espera el resultado.
    public Thread(global::System.Threading.ThreadStart start){if(start==null)throw new ArgumentNullException("start");work=()=>start();}
    public void Start(){if(work!=null){var before=current;current=this;try{work();}finally{current=before;IsAlive=false;}}}
    public void SetApartmentState(global::System.Threading.ApartmentState state){}
    public bool IsAlive{get;private set;}
    public void Join(){}
    public bool Join(int milliseconds)=>true;
    public global::System.Threading.ThreadPriority Priority{get;set;}
    public Dolphin.Globalization.CultureInfo CurrentCulture{get=>Dolphin.Globalization.CultureInfo.InvariantCulture;set{}}
    public Dolphin.Globalization.CultureInfo CurrentUICulture{get=>Dolphin.Globalization.CultureInfo.InvariantCulture;set{}}
    public static Thread CurrentThread{get{if(current==null)current=new Thread();return current;}}
    public int ManagedThreadId=>1;
    public bool IsBackground{get;set;}
    public string? Name{get;set;}
    public static void Sleep(int milliseconds){long end=Dolphin.Timing.Clock.Timestamp+milliseconds*1000L;while(Dolphin.Timing.Clock.Timestamp<end){}}
}
public sealed class Tuple<A,B>
{
    public Tuple(A item1,B item2){Item1=item1;Item2=item2;}
    public A Item1 {get;} public B Item2 {get;}
    public override bool Equals(object? value)=>value is Tuple<A,B> other&&EqualityComparer<A>.Default.Equals(Item1,other.Item1)&&EqualityComparer<B>.Default.Equals(Item2,other.Item2);
    public override int GetHashCode()=>EqualityComparer<A>.Default.GetHashCode(Item1!)*33^EqualityComparer<B>.Default.GetHashCode(Item2!);
}
public static class Tuple { public static Tuple<A,B> Create<A,B>(A item1,B item2)=>new Tuple<A,B>(item1,item2); }
/// <summary>Crear un objeto a partir de su tipo.</summary>
public static class ActivatorOps
{
    public static object CreateInstance(Type type){if((object)type==null)throw new ArgumentNullException("type");return NativeRuntime.TypeCreate(type.Handle);}
    public static object? CreateInstance(Type type,object?[]? arguments)=>arguments==null||arguments.Length==0?CreateInstance(type):NativeRuntime.TypeConstruct(type.Handle,arguments);
}
public interface IServiceProvider { object? GetService(Type serviceType); }
