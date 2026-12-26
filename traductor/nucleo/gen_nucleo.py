"""Arma Nucleo.cs: tipos basicos de System que usa el traductor. Codigo propio."""
import sys
o=[]
w=o.append
w(open('base.cs').read())
nums=[('SByte','sbyte','TextoL','int',1),('Byte','byte','TextoU','uint',1),('Int16','short','TextoL','int',2),('UInt16','ushort','TextoU','uint',2),('Int32','int','TextoL','int',4),('UInt32','uint','TextoU','uint',4),('Int64','long','TextoL','long',8),('UInt64','ulong','TextoU','ulong',8)]
lim={'SByte':('-128','127'),'Byte':('0','255'),'Int16':('-32768','32767'),'UInt16':('0','65535'),'Int32':('-2147483648','2147483647'),'UInt32':('0','4294967295'),'Int64':('-9223372036854775808','9223372036854775807'),'UInt64':('0','18446744073709551615')}
w('namespace System {')
for n,k,f,c,s in nums:
    h='(int)m' if s<4 else ('m' if k=='int' else '(int)m' if s==4 else '(int)m ^ (int)(m >> 32)')
    w(f'''public struct {n} : IComparable, IComparable<{k}>, IEquatable<{k}>, IFormattable {{ internal {k} m; public const {k} MinValue = {lim[n][0]}, MaxValue = {lim[n][1]};
    public override string ToString() => Interno.{f}(m); public string ToString(IFormatProvider p) => ToString(); public string ToString(string f) => Interno.ConFormato(this, f, null); public string ToString(string f, IFormatProvider p) => Interno.ConFormato(this, f, p); public override int GetHashCode() => {h}; public bool Equals({k} o) => m == o; public override bool Equals(object o) => o is {k} && ({k})o == m;
    public int CompareTo({k} o) => m < o ? -1 : m > o ? 1 : 0; public int CompareTo(object o) {{ if (o == null) return 1; if (!(o is {k})) throw new ArgumentException("Object must be of type {n}."); return CompareTo(({k})o); }} }}''')
for n,k in (('Single','float'),('Double','double')):
    a='-3.40282346638528859e+38f','3.40282346638528859e+38f','1.4e-45f'
    if k=='double': a='-1.7976931348623157E+308','1.7976931348623157E+308','4.9406564584124654E-324'
    w(f'''public struct {n} : IComparable, IComparable<{k}>, IEquatable<{k}>, IFormattable {{ internal {k} m; public const {k} MinValue = {a[0]}, MaxValue = {a[1]}, Epsilon = {a[2]}, NaN = ({k})0.0 / ({k})0.0, PositiveInfinity = ({k})1.0 / ({k})0.0, NegativeInfinity = ({k})(-1.0) / ({k})0.0;
    public override string ToString() => Interno.Texto{'F' if k=='float' else 'D'}(m); public string ToString(IFormatProvider p) => ToString(); public string ToString(string f) => Interno.ConFormato(this, f, null); public string ToString(string f, IFormatProvider p) => Interno.ConFormato(this, f, p); public override int GetHashCode() {{ if (m == 0) return 0; if (m != m) return 0x7ff80000; long b = Interno.BitsD((double)m); return (int)b ^ (int)(b >> 32); }}
    public bool Equals({k} o) => m == o || (m != m && o != o); public override bool Equals(object o) => o is {k} && Equals(({k})o); public int CompareTo({k} o) => m < o ? -1 : m > o ? 1 : m == o ? 0 : m != m ? (o != o ? 0 : -1) : 1;
    public int CompareTo(object o) {{ if (o == null) return 1; if (!(o is {k})) throw new ArgumentException("Object must be of type {n}."); return CompareTo(({k})o); }}
    public static {k} Parse(string s, IFormatProvider p) {{ {k} v = 0; Interno.Leer{'F' if k=='float' else 'D'}(s, ref v, true); return v; }} public static {k} Parse(string s, Globalization.NumberStyles e, IFormatProvider p) => Parse(s, p); public static bool TryParse(string s, Globalization.NumberStyles e, IFormatProvider p, out {k} v) {{ v = 0; return Interno.Leer{'F' if k=='float' else 'D'}(s, ref v, false); }}
    public static bool IsNaN({k} x) => x != x; public static bool IsInfinity({k} x) => x - x != 0 && x == x; public static bool IsPositiveInfinity({k} x) => x > MaxValue; public static bool IsNegativeInfinity({k} x) => x < MinValue; public static bool IsFinite({k} x) => x - x == 0; public static bool IsNegative({k} x) => Interno.BitsD((double)x) < 0; }}''')
for n in range(0,17):
    t=','.join(f'T{i}' for i in range(1,n+1)) if n!=1 else 'T'; p=', '.join(f'T{i} a{i}' for i in range(1,n+1)) if n!=1 else 'T a'; vi=','.join(f'in {x}' for x in t.split(',')) if n else ''
    w(f'public delegate void Action{"<"+vi+">" if n else ""}({p});'); w(f'public delegate R Func<{vi+"," if n else ""}out R>({p});')
for n in range(1,9):
    t=[f'T{i}' for i in range(1,n+1)]; f=[f'Item{i}' for i in range(1,n+1)]
    if n==8: t[7]='TRest'; f[7]='Rest'
    y=','.join(t); N=f'ValueTuple<{y}>'; E=lambda a: f'Collections.Generic.EqualityComparer<{a}>'
    w(f'''public struct {N} : IEquatable<{N}>, IComparable, IComparable<{N}> {{ {' '.join(f'public {a} {b};' for a,b in zip(t,f))} public ValueTuple({', '.join(f'{a} a{i}' for i,a in enumerate(t))}) {{ {' '.join(f'{b} = a{i};' for i,b in enumerate(f))} }}
    public bool Equals({N} o) => {' && '.join(f'Interno.Equal<{a}>({b}, o.{b})' for a,b in zip(t,f))}; public override bool Equals(object o) => o is {N} && Equals(({N})o); public override int GetHashCode() {{ int h = 17; {' '.join(f'h = h * 31 + Interno.Hash<{a}>({b});' for a,b in zip(t,f))} return h; }}
    public int CompareTo({N} o) {{ int c; {' '.join(f'c = Interno.Compare<{a}>({b}, o.{b}); if (c != 0) return c;' for a,b in zip(t,f))} return 0; }} int IComparable.CompareTo(object o) => o == null ? 1 : CompareTo(({N})o); public override string ToString() => String.Concat(new string[] {{ "(", {', ", ", '.join(f'Interno.DeObjeto({b})' for b in f)}, ")" }}); }}''')
w('public struct ValueTuple { public static ValueTuple Create() => default(ValueTuple); public static ValueTuple<A> Create<A>(A a) => new ValueTuple<A>(a); public static ValueTuple<A, B> Create<A, B>(A a, B b) => new ValueTuple<A, B>(a, b); public static ValueTuple<A, B, C> Create<A, B, C>(A a, B b, C c) => new ValueTuple<A, B, C>(a, b, c); }')
ex=[l.split('|') for l in '''SystemException|Exception|System error.
ApplicationException|Exception|Error in the application.
InvalidOperationException|SystemException|Operation is not valid due to the current state of the object.
NotSupportedException|SystemException|Specified method is not supported.
PlatformNotSupportedException|NotSupportedException|Operation is not supported on this platform.
NotImplementedException|SystemException|The method or operation is not implemented.
NullReferenceException|SystemException|Object reference not set to an instance of an object.
IndexOutOfRangeException|SystemException|Index was outside the bounds of the array.
InvalidCastException|SystemException|Specified cast is not valid.
ArrayTypeMismatchException|SystemException|Attempted to access an element as a type incompatible with the array.
FormatException|SystemException|One of the identified items was in an invalid format.
ArithmeticException|SystemException|Overflow or underflow in the arithmetic operation.
OverflowException|ArithmeticException|Arithmetic operation resulted in an overflow.
DivideByZeroException|ArithmeticException|Attempted to divide by zero.
OutOfMemoryException|SystemException|Insufficient memory to continue the execution of the program.
StackOverflowException|SystemException|Operation caused a stack overflow.
TimeoutException|SystemException|The operation has timed out.
UnauthorizedAccessException|SystemException|Attempted to perform an unauthorized operation.
OperationCanceledException|SystemException|The operation was canceled.
MemberAccessException|SystemException|Cannot access member.
MissingMemberException|MemberAccessException|Attempted to access a missing member.
MissingMethodException|MissingMemberException|Attempted to access a missing method.
TypeLoadException|SystemException|Failure has occurred while loading a type.
RankException|SystemException|Attempted to operate on an array with the incorrect number of dimensions.
Collections.Generic.KeyNotFoundException|SystemException|The given key was not present in the dictionary.
IO.IOException|SystemException|I/O error occurred.
IO.InvalidDataException|SystemException|Found invalid data while decoding.
IO.EndOfStreamException|IOException|Attempted to read past the end of the stream.
IO.DirectoryNotFoundException|IOException|Attempted to access a path that is not on the disk.
IO.DriveNotFoundException|IOException|Could not find the drive.
IO.PathTooLongException|IOException|The specified file name or path is too long.
Threading.SynchronizationLockException|SystemException|Object synchronization method was called from an unsynchronized block of code.
Threading.ThreadInterruptedException|SystemException|Thread was interrupted from a waiting state.
Reflection.TargetInvocationException|ApplicationException|Exception has been thrown by the target of an invocation.
Reflection.AmbiguousMatchException|SystemException|Ambiguous match found.
Runtime.Serialization.SerializationException|SystemException|Serialization error.
Security.SecurityException|SystemException|Security error.'''.split('\n')]
for n,b,m in ex:
    ns,_,s=n.rpartition('.')
    if ns: w('} namespace System.'+ns+' {')
    w(f'public class {s} : {b} {{ public {s}() : base("{m}") {{ }} public {s}(string m) : base(m) {{ }} public {s}(string m, Exception e) : base(m, e) {{ }} }}')
    if ns: w('} namespace System {')
w('}')
open('Nucleo.cs','w').write('\n'.join(o))
