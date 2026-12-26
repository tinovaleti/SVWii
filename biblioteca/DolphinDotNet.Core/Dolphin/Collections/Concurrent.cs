using System;
using System.Collections;
using System.Collections.Generic;
namespace Dolphin.Collections;
/// <summary>Concurrent collections on a cooperative runtime: the plain ones with the same calls.</summary>
public class ConcurrentDictionary<TKey,TValue> : IEnumerable<global::System.Collections.Generic.KeyValuePair<TKey,TValue>>
{
    private readonly global::System.Collections.Generic.Dictionary<TKey,TValue> items=new global::System.Collections.Generic.Dictionary<TKey,TValue>();
    public ConcurrentDictionary(){}
    public int Count=>items.Count;
    public bool IsEmpty=>items.Count==0;
    public TValue this[TKey key]{get=>items[key];set=>items[key]=value;}
    public bool ContainsKey(TKey key)=>items.ContainsKey(key);
    public bool TryGetValue(TKey key,out TValue value)=>items.TryGetValue(key,out value);
    public bool TryAdd(TKey key,TValue value){if(items.ContainsKey(key))return false;items.Add(key,value);return true;}
    public bool TryRemove(TKey key,out TValue value){if(!items.TryGetValue(key,out value))return false;items.Remove(key);return true;}
    public TValue GetOrAdd(TKey key,TValue value){TValue found;if(items.TryGetValue(key,out found))return found;items.Add(key,value);return value;}
    public TValue GetOrAdd(TKey key,Func<TKey,TValue> factory){TValue found;if(items.TryGetValue(key,out found))return found;found=factory(key);items[key]=found;return found;}
    public void Clear()=>items.Clear();
    public IEnumerator<global::System.Collections.Generic.KeyValuePair<TKey,TValue>> GetEnumerator(){IEnumerable<global::System.Collections.Generic.KeyValuePair<TKey,TValue>> all=items;return all.GetEnumerator();}
    IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
}
public class ConcurrentQueue<T>
{
    private readonly global::System.Collections.Generic.Queue<T> items=new global::System.Collections.Generic.Queue<T>();
    public ConcurrentQueue(){}
    public int Count=>items.Count;
    public void Clear()=>items.Clear();
    public bool IsEmpty=>items.Count==0;
    public void Enqueue(T item)=>items.Enqueue(item);
    public bool TryDequeue(out T value){if(items.Count==0){value=default!;return false;}value=items.Dequeue();return true;}
    public bool TryPeek(out T value){if(items.Count==0){value=default!;return false;}value=items.Peek();return true;}
}
