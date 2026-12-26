/* Archivo de DolphinDotNet, modificado para SVWii en diciembre de 2026. Ver CREDITOS.md. */
using System;
using System.Collections;
using System.Collections.Generic;
namespace Dolphin.Collections;

internal static class NoSlots { internal static readonly int[] Items=new int[0]; }
/// <summary>Separate-chaining hash table with reusable slots and GC-traced key/value arrays.</summary>
public class Dictionary<TKey,TValue> : IDictionary<TKey,TValue>, IReadOnlyDictionary<TKey,TValue>, global::System.Collections.IDictionary
{
    global::System.Collections.IDictionaryEnumerator global::System.Collections.IDictionary.GetEnumerator()=>new global::System.Collections.EntryEnumerator<TKey,TValue>(this);
    bool global::System.Collections.IDictionary.IsReadOnly=>false;
    private TKey[] keys;
    private TValue[] values;
    // Por lugar: hash, siguiente y cabeza de cadena. Un solo arreglo en vez de tres: hay miles de diccionarios chicos.
    // Hasta Few lugares no hay links: se busca comparando las claves de a una, que ocupa mucho menos.
    private const int Few=8;
    private int[] links;private int Slots=>keys==null?0:keys.Length;private bool Small=>links.Length==0;
    // En chico, free es una pila de lugares libres: un digito de 4 bits (lugar+1) por cada uno, el ultimo abajo.
    private bool Live(int i)
    {
        if(!Small)return links[i*3]>=0;if(count==used)return true;
        for(uint stack=(uint)free;stack!=0;stack>>=4)if((int)(stack&15)==i+1)return false;return true;
    }
    private int Seek(TKey key){if(key==null&&!allowNull)throw new ArgumentNullException("key");for(int i=0;i<used;i++)if(comparer.Equals(keys[i],key)&&Live(i))return i;return -1;}
    private int used,count,free,version;
    private readonly IEqualityComparer<TKey> comparer;
    // El bit bajo de version dice si admite una clave nula; los cambios suman de a 2.
    private bool allowNull=>(version&1)!=0;
    public Dictionary():this(0,null){}
    public Dictionary(int capacity):this(capacity,null){}
    public Dictionary(IEqualityComparer<TKey>? comparer):this(0,comparer){}
    public Dictionary(int capacity,IEqualityComparer<TKey>? comparer):this(capacity,comparer,false){}
    internal Dictionary(int capacity,IEqualityComparer<TKey>? comparer,bool allowNull)
    {
        if(capacity<0)throw new ArgumentOutOfRangeException("capacity");
        this.comparer=comparer??EqualityComparer<TKey>.Default;version=allowNull?1:0;
        // Vacio no reserva nada: un mapa tiene cientos de miles de listas de propiedades sin usar.
        // Un pedido chico es solo un consejo y casi siempre sobra (xTile pide 12 para guardar 0 a 3): se crece al agregar.
        if(capacity<=16){keys=null!;values=null!;links=NoSlots.Items;return;}
        keys=new TKey[capacity];values=new TValue[capacity];links=new int[capacity*3];free=-1;
    }
    public Dictionary(IDictionary<TKey,TValue> source):this(source,null){}
    public Dictionary(IDictionary<TKey,TValue> source,IEqualityComparer<TKey>? comparer):this(0,comparer)
    {if(source==null)throw new ArgumentNullException("source");foreach(var pair in source)Add(pair.Key,pair.Value);}
    public Dictionary(IEnumerable<global::System.Collections.Generic.KeyValuePair<TKey,TValue>> source):this(source,null){}
    public Dictionary(IEnumerable<global::System.Collections.Generic.KeyValuePair<TKey,TValue>> source,IEqualityComparer<TKey>? comparer):this(0,comparer)
    {if(source==null)throw new ArgumentNullException("source");foreach(var pair in source)Add(pair.Key,pair.Value);}
    public int Count=>count;
    public IEqualityComparer<TKey> Comparer=>comparer;
    bool ICollection<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>.IsReadOnly=>false;
    ICollection<TKey> IDictionary<TKey,TValue>.Keys=>Keys;
    ICollection<TValue> IDictionary<TKey,TValue>.Values=>Values;
    IEnumerable<TKey> IReadOnlyDictionary<TKey,TValue>.Keys=>Keys;
    IEnumerable<TValue> IReadOnlyDictionary<TKey,TValue>.Values=>Values;
    public TValue this[TKey key] {get{int i=Find(key);if(i<0)throw new KeyNotFoundException();return values[i];}set{Insert(key,value,1);}}
    public KeyCollection Keys=>new KeyCollection(this);
    public ValueCollection Values=>new ValueCollection(this);
    private int Hash(TKey key){if(key==null){if(!allowNull)throw new ArgumentNullException("key");return 0;}return comparer.GetHashCode(key)&int.MaxValue;}
    private int Find(TKey key){if(Small)return Seek(key);int hash=Hash(key);for(int i=links[(hash%Slots)*3+2]-1;i>=0;i=links[i*3+1])if(links[i*3]==hash&&comparer.Equals(keys[i],key))return i;return -1;}
    private bool Insert(TKey key,TValue value,int behavior)
    {
        if(Small)
        {
            int at=Seek(key);
            if(at>=0){if(behavior==0)throw new ArgumentException("An item with the same key already exists.");if(behavior==2)return false;values[at]=value;return true;}
            if(count==Slots)EnsureCapacity(count==0?2:count*2);
            if(Small){if(free!=0){at=(free&15)-1;free=(int)((uint)free>>4);}else at=used++;keys[at]=key;values[at]=value;count++;version+=2;return true;}
        }
        int hash=Hash(key);
        for(int i=links[(hash%Slots)*3+2]-1;i>=0;i=links[i*3+1])if(links[i*3]==hash&&comparer.Equals(keys[i],key)){
            if(behavior==0)throw new ArgumentException("An item with the same key already exists.");
            if(behavior==2)return false;values[i]=value;return true;
        }
        if(count==Slots)EnsureCapacity(count>int.MaxValue/2?int.MaxValue:count*2);
        int slot;if(free>=0){slot=free;free=links[slot*3+1];}else slot=used++;
        int bucket=hash%Slots;links[slot*3]=hash;links[slot*3+1]=links[bucket*3+2]-1;keys[slot]=key;values[slot]=value;links[bucket*3+2]=slot+1;count++;version+=2;return true;
    }
    public void Add(TKey key,TValue value)=>Insert(key,value,0);
    public bool TryAdd(TKey key,TValue value)=>Insert(key,value,2);
    public bool ContainsKey(TKey key)=>Find(key)>=0;
    internal bool TryGetKey(TKey key,out TKey actual){int i=Find(key);actual=i<0?default!:keys[i];return i>=0;}
    public bool ContainsValue(TValue value){var eq=EqualityComparer<TValue>.Default;for(int i=0;i<used;i++)if(Live(i)&&eq.Equals(values[i],value))return true;return false;}
    public bool TryGetValue(TKey key,out TValue value){int i=Find(key);value=i<0?default!:values[i];return i>=0;}
    public bool Remove(TKey key)=>Remove(key,out _);
    public bool Remove(TKey key,out TValue value)
    {
        value=default!;
        if(Small){int at=Seek(key);if(at<0)return false;value=values[at];keys[at]=default!;values[at]=default!;free=(free<<4)|(at+1);count--;return true;}
        int hash=Hash(key);int bucket=hash%Slots,previous=-1;
        for(int i=links[bucket*3+2]-1;i>=0;previous=i,i=links[i*3+1])if(links[i*3]==hash&&comparer.Equals(keys[i],key)){
            if(previous<0)links[bucket*3+2]=links[i*3+1]+1;else links[previous*3+1]=links[i*3+1];
            value=values[i];keys[i]=default!;values[i]=default!;links[i*3]=-1;links[i*3+1]=free;free=i;count--;return true;
        }
        return false;
    }
    public void Clear(){if(used==0)return;Array.Clear(keys,0,used);Array.Clear(values,0,used);Array.Clear(links,0,links.Length);used=count=0;free=Small?0:-1;}
    public int EnsureCapacity(int capacity)
    {
        if(capacity<0)throw new ArgumentOutOfRangeException("capacity");if(capacity<=Slots)return Slots;
        if(Small&&capacity>Few&&count!=used)Compact();
        var k=new TKey[capacity];var v=new TValue[capacity];
        if(capacity<=Few){if(used!=0){Array.Copy(keys,k,used);Array.Copy(values,v,used);}keys=k;values=v;version+=2;return capacity;}
        var l=new int[capacity*3];
        if(Small){for(int i=0;i<used;i++){int hash=Hash(keys[i]),bucket=hash%capacity;k[i]=keys[i];v[i]=values[i];l[i*3]=hash;l[i*3+1]=l[bucket*3+2]-1;l[bucket*3+2]=i+1;}keys=k;values=v;links=l;free=-1;version+=2;return capacity;}
        if(used!=0){Array.Copy(keys,k,used);Array.Copy(values,v,used);}
        for(int i=0;i<used;i++){int hash=links[i*3];l[i*3]=hash;if(hash<0){l[i*3+1]=links[i*3+1];continue;}int bucket=hash%capacity;l[i*3+1]=l[bucket*3+2]-1;l[bucket*3+2]=i+1;}
        keys=k;values=v;links=l;version+=2;return capacity;
    }
    // Junta los lugares usados. Solo antes de pasar a la forma con links, que igual cambia de arreglos.
    private void Compact(){int at=0;for(int i=0;i<used;i++)if(Live(i)){if(at!=i){keys[at]=keys[i];values[at]=values[i];}at++;}for(int i=at;i<used;i++){keys[i]=default!;values[i]=default!;}used=count;free=0;}
    public void TrimExcess()=>TrimExcess(count);
    public void TrimExcess(int capacity)
    {
        if(capacity<count)throw new ArgumentOutOfRangeException("capacity");if(capacity>=Slots)return;
        if(capacity==0){keys=null!;values=null!;links=NoSlots.Items;used=0;free=0;version+=2;return;}
        var k=new TKey[capacity];var v=new TValue[capacity];int at=0;
        if(capacity<=Few){for(int i=0;i<used;i++)if(Live(i)){k[at]=keys[i];v[at++]=values[i];}keys=k;values=v;links=NoSlots.Items;used=count;free=0;version+=2;return;}
        var l=new int[capacity*3];
        for(int i=0;i<used;i++)if(links[i*3]>=0){int bucket=links[i*3]%capacity;k[at]=keys[i];v[at]=values[i];l[at*3]=links[i*3];l[at*3+1]=l[bucket*3+2]-1;l[bucket*3+2]=++at;}
        keys=k;values=v;links=l;used=count;free=-1;version+=2;
    }
    public void CopyTo(global::System.Collections.Generic.KeyValuePair<TKey,TValue>[] array,int index){CheckCopy(array,index,count);for(int i=0;i<used;i++)if(Live(i))array[index++]=new global::System.Collections.Generic.KeyValuePair<TKey,TValue>(keys[i],values[i]);}
    internal static void CheckCopy<T>(T[] array,int index,int length){if(array==null)throw new ArgumentNullException("array");if(index<0)throw new ArgumentOutOfRangeException("index");if(index>array.Length-length)throw new ArgumentException("Destination is too small.");}
    void ICollection<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>.Add(global::System.Collections.Generic.KeyValuePair<TKey,TValue> pair)=>Add(pair.Key,pair.Value);
    bool ICollection<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>.Contains(global::System.Collections.Generic.KeyValuePair<TKey,TValue> pair){int i=Find(pair.Key);return i>=0&&EqualityComparer<TValue>.Default.Equals(values[i],pair.Value);}
    bool ICollection<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>.Remove(global::System.Collections.Generic.KeyValuePair<TKey,TValue> pair){int i=Find(pair.Key);return i>=0&&EqualityComparer<TValue>.Default.Equals(values[i],pair.Value)&&Remove(pair.Key);}
    public Enumerator GetEnumerator()=>new Enumerator(this);
    IEnumerator<global::System.Collections.Generic.KeyValuePair<TKey,TValue>> IEnumerable<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>.GetEnumerator()=>GetEnumerator();
    IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
    public struct Enumerator : IEnumerator<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>
    {
        private readonly Dictionary<TKey,TValue> owner;private readonly int version;private int index;private global::System.Collections.Generic.KeyValuePair<TKey,TValue> current;
        internal Enumerator(Dictionary<TKey,TValue> owner){this.owner=owner;version=owner.version;index=0;current=default;}
        public global::System.Collections.Generic.KeyValuePair<TKey,TValue> Current=>current;
        object IEnumerator.Current {get{if(index==0||index==owner.used+1)throw new InvalidOperationException();return current;}}
        public bool MoveNext(){if(version!=owner.version)throw new InvalidOperationException("Collection was modified.");while(index<owner.used){int i=index++;if(owner.Live(i)){current=new global::System.Collections.Generic.KeyValuePair<TKey,TValue>(owner.keys[i],owner.values[i]);return true;}}index=owner.used+1;current=default;return false;}
        public void Reset(){if(version!=owner.version)throw new InvalidOperationException();index=0;current=default;}
        public void Dispose(){}
    }
    public sealed class KeyCollection : ICollection<TKey>, IReadOnlyCollection<TKey>
    {
        private readonly Dictionary<TKey,TValue> owner;
        public KeyCollection(Dictionary<TKey,TValue> owner){this.owner=owner??throw new ArgumentNullException("dictionary");}
        public int Count=>owner.Count;
        bool ICollection<TKey>.IsReadOnly=>true;
        public bool Contains(TKey value)=>owner.ContainsKey(value);
        public void CopyTo(TKey[] array,int index){CheckCopy(array,index,Count);for(int i=0;i<owner.used;i++)if(owner.Live(i))array[index++]=owner.keys[i];}
        void ICollection<TKey>.Add(TKey value){throw new NotSupportedException();}
        void ICollection<TKey>.Clear(){throw new NotSupportedException();}
        bool ICollection<TKey>.Remove(TKey value){throw new NotSupportedException();}
        public Enumerator GetEnumerator()=>new Enumerator(owner);
        IEnumerator<TKey> IEnumerable<TKey>.GetEnumerator()=>GetEnumerator();
        IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
        public struct Enumerator : IEnumerator<TKey>
        {
            private Dictionary<TKey,TValue>.Enumerator inner;
            internal Enumerator(Dictionary<TKey,TValue> owner){inner=owner.GetEnumerator();}
            public TKey Current=>inner.Current.Key;
            object IEnumerator.Current=>((IEnumerator)inner).Current is global::System.Collections.Generic.KeyValuePair<TKey,TValue> pair?pair.Key:default!;
            public bool MoveNext()=>inner.MoveNext();
            public void Reset()=>inner.Reset();
            public void Dispose(){}
        }
    }
    public sealed class ValueCollection : ICollection<TValue>, IReadOnlyCollection<TValue>
    {
        private readonly Dictionary<TKey,TValue> owner;
        public ValueCollection(Dictionary<TKey,TValue> owner){this.owner=owner??throw new ArgumentNullException("dictionary");}
        public int Count=>owner.Count;
        bool ICollection<TValue>.IsReadOnly=>true;
        public bool Contains(TValue value)=>owner.ContainsValue(value);
        public void CopyTo(TValue[] array,int index){CheckCopy(array,index,Count);for(int i=0;i<owner.used;i++)if(owner.Live(i))array[index++]=owner.values[i];}
        void ICollection<TValue>.Add(TValue value){throw new NotSupportedException();}
        void ICollection<TValue>.Clear(){throw new NotSupportedException();}
        bool ICollection<TValue>.Remove(TValue value){throw new NotSupportedException();}
        public Enumerator GetEnumerator()=>new Enumerator(owner);
        IEnumerator<TValue> IEnumerable<TValue>.GetEnumerator()=>GetEnumerator();
        IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
        public struct Enumerator : IEnumerator<TValue>
        {
            private Dictionary<TKey,TValue>.Enumerator inner;
            internal Enumerator(Dictionary<TKey,TValue> owner){inner=owner.GetEnumerator();}
            public TValue Current=>inner.Current.Value;
            object IEnumerator.Current=>((IEnumerator)inner).Current is global::System.Collections.Generic.KeyValuePair<TKey,TValue> pair?pair.Value:default!;
            public bool MoveNext()=>inner.MoveNext();
            public void Reset()=>inner.Reset();
            public void Dispose(){}
        }
    }
}
