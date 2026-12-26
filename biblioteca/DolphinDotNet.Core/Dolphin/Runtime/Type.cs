#pragma warning disable CS0436
using System;
using Dolphin.Collections;
namespace Dolphin.Runtime;
/// <summary>global::System.Type for AOT: identity, names, hierarchy. Members cannot be enumerated, and
/// all arrays share System.Array while all delegates share System.Delegate.</summary>
public sealed class Type : global::System.Reflection.MemberInfo
{
    private static readonly Type?[] buckets=new Type?[64];
    private readonly long handle;private Type? next;
    private Type(long handle){this.handle=handle;}
    /// <summary>One object per type, so that reference comparison works.</summary>
    public static Type FromHandle(long handle)
    {
        if(handle==0)throw new NotSupportedException("This type has no runtime description.");
        int slot=(int)(handle>>4)&63;
        for(var at=buckets[slot];at!=null;at=at.next)if(at.handle==handle)return at;
        var made=new Type(handle);made.next=buckets[slot];buckets[slot]=made;return made;
    }
    public static Type Of(object value)=>FromHandle(NativeRuntime.TypeOfObject(value));
    public static Type Same(Type value)=>value;
    public static bool op_Equality(Type? a,Type? b)=>(object?)a==(object?)b;
    public static bool op_Inequality(Type? a,Type? b)=>(object?)a!=(object?)b;
    public override string Name=>NativeRuntime.TypeName(handle,0);
    public string FullName=>NativeRuntime.TypeName(handle,1);
    public string Namespace{get{string full=FullName;int at=full.LastIndexOf('.');return at<0?"":full.Substring(0,at);}}
    public Type? BaseType{get{long parent=NativeRuntime.TypeBase(handle);return parent==0?null:FromHandle(parent);}}
    public bool IsArray=>(NativeRuntime.TypeFlags(handle)&1)!=0;
    public bool IsValueType=>(NativeRuntime.TypeFlags(handle)&2)!=0;
    public bool IsClass=>!IsValueType;
    public bool IsAssignableFrom(Type? other)=>other!=null&&NativeRuntime.TypeAssignable(handle,other.handle);
    public bool IsInstanceOfType(object? value)=>value!=null&&NativeRuntime.TypeAssignable(handle,NativeRuntime.TypeOfObject(value));
    public bool IsSubclassOf(Type other)=>(object)other!=(object)this&&NativeRuntime.TypeAssignable(other.handle,handle);
    public bool Equals(Type? other)=>(object?)other==(object)this;
    public override string ToString()=>FullName;
    // Reflexion: sobre las tablas del conversor.
    private int Kind=>NativeRuntime.TypeKind(handle);
    public bool IsEnum=>(Kind&1)!=0;
    public bool IsAbstract=>(Kind&2)!=0;
    public bool IsInterface=>(Kind&4)!=0;
    public bool IsPrimitive=>IsValueType&&Namespace=="System"&&!IsEnum;
    public bool IsGenericType=>NativeRuntime.TypeName(handle,1).IndexOf("`")>=0;
    public bool IsGenericTypeDefinition{get{string name=NativeRuntime.TypeName(handle,1);return name.IndexOf("`")>=0&&name.IndexOf("|g:")<0&&name.IndexOf("[")<0;}}
    public Type GetGenericTypeDefinition()=>IsGenericType?FromHandle(NativeRuntime.GenericDefinition(handle)):throw new InvalidOperationException("El tipo no es generico.");
    public Type[] GetGenericArguments(){var made=new Type[NativeRuntime.GenericCount(handle)];for(int i=0;i<made.Length;i++)made[i]=FromHandle(NativeRuntime.GenericArgument(handle,i));return made;}
    /// <summary>Solo encuentra tipos que el programa ya usa armados.</summary>
    public Type MakeGenericType(params Type[] arguments)
    {
        var handles=new long[arguments.Length];for(int i=0;i<handles.Length;i++)handles[i]=arguments[i].handle;
        long made=NativeRuntime.GenericMake(handle,handles);if(made!=0)return FromHandle(made);
        string text=FullName;for(int i=0;i<arguments.Length;i++)text+=(i==0?"<":",")+arguments[i].FullName;throw new NotSupportedException("Tipo sin armar: "+text+">");
    }
    public Type[] GenericTypeArguments=>GetGenericArguments();
    public bool IsPointer=>false;
    public string AssemblyQualifiedName=>FullName;
    public global::System.Reflection.Assembly Assembly=>global::System.Reflection.Assembly.Program;
    public override Type? DeclaringType{get{string full=FullName;int at=full.LastIndexOf('+');return at<0?null:GetType(full.Substring(0,at));}}
    public static Type? GetType(string name){if(name==null)throw new ArgumentNullException("name");long found=NativeRuntime.ProgramTypeFind(name);return found==0?null:FromHandle(found);}
    public static Type? GetType(string name,bool throws){var found=GetType(name);if((object?)found==null&&throws)throw new InvalidOperationException("Tipo inexistente: "+name);return found;}
    internal long Handle=>handle;
    private const global::System.Reflection.BindingFlags Usual=(global::System.Reflection.BindingFlags)28;
    public global::System.Reflection.FieldInfo[] GetFields()=>GetFields(Usual);
    public global::System.Reflection.FieldInfo[] GetFields(global::System.Reflection.BindingFlags wanted)
    {
        var made=new List<global::System.Reflection.FieldInfo>();bool first=true;
        for(long at=handle;at!=0;at=NativeRuntime.TypeBase(at),first=false)
        {
            if(!first&&((int)wanted&2)!=0)break;int count=NativeRuntime.MemberCount(at);
            for(int i=0;i<count;i++){int flags=NativeRuntime.MemberFlags(at,i);if((flags&(3|512))!=0||!global::System.Reflection.Members.Wanted(flags,wanted)||!first&&(flags&4)!=0&&((int)wanted&64)==0)continue;made.Add(new global::System.Reflection.FieldInfo(at,i));}
        }
        return made.ToArray();
    }
    public global::System.Reflection.FieldInfo? GetField(string name)=>GetField(name,Usual);
    public global::System.Reflection.FieldInfo? GetField(string name,global::System.Reflection.BindingFlags wanted){foreach(var field in GetFields(wanted))if(field.Name==name)return field;return null;}
    public global::System.Reflection.MethodInfo[] GetMethods()=>GetMethods(Usual);
    public global::System.Reflection.MethodInfo[] GetMethods(global::System.Reflection.BindingFlags wanted)
    {
        var made=new List<global::System.Reflection.MethodInfo>();int count=NativeRuntime.MemberCount(handle);
        for(int i=0;i<count;i++){int flags=NativeRuntime.MemberFlags(handle,i);if((flags&3)==1&&global::System.Reflection.Members.Wanted(flags,wanted))made.Add(new global::System.Reflection.MethodInfo(handle,i));}
        return made.ToArray();
    }
    public global::System.Reflection.MethodInfo? GetMethod(string name)=>GetMethod(name,Usual);
    public global::System.Reflection.MethodInfo? GetMethod(string name,global::System.Reflection.BindingFlags wanted){foreach(var method in GetMethods(wanted))if(method.Name==name)return method;return null;}
    public global::System.Reflection.PropertyInfo[] GetProperties()=>GetProperties(Usual);
    public global::System.Reflection.PropertyInfo[] GetProperties(global::System.Reflection.BindingFlags wanted)
    {
        var made=new List<global::System.Reflection.PropertyInfo>();
        for(long at=handle;at!=0;at=NativeRuntime.TypeBase(at))
        {
            int count=NativeRuntime.MemberCount(at);
            for(int i=0;i<count;i++){int flags=NativeRuntime.MemberFlags(at,i);if((flags&512)!=0&&global::System.Reflection.Members.Wanted(flags,wanted)&&(at==handle||(flags&4)==0))made.Add(new global::System.Reflection.PropertyInfo(at,i));}
        }
        return made.ToArray();
    }
    public global::System.Reflection.PropertyInfo? GetProperty(string name)=>GetProperty(name,Usual);
    public global::System.Reflection.PropertyInfo? GetProperty(string name,global::System.Reflection.BindingFlags wanted){foreach(var property in GetProperties(wanted))if(property.Name==name||((int)wanted&1)!=0&&string.Equals(property.Name,name,StringComparison.OrdinalIgnoreCase))return property;return null;}
    public bool IsEnumDefined(object value)=>EnumOps.IsDefined(this,value);
}
