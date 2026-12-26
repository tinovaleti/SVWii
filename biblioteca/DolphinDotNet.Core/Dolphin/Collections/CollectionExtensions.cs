using System;
using System.Collections.Generic;
namespace Dolphin.Collections;
public static class CollectionExtensions
{
    public static TValue GetValueOrDefault<TKey,TValue>(IReadOnlyDictionary<TKey,TValue> source,TKey key){if(source==null)throw new ArgumentNullException("dictionary");TValue value;return source.TryGetValue(key,out value)?value:default!;}
    public static TValue GetValueOrDefault<TKey,TValue>(IReadOnlyDictionary<TKey,TValue> source,TKey key,TValue fallback){if(source==null)throw new ArgumentNullException("dictionary");TValue value;return source.TryGetValue(key,out value)?value:fallback;}
    public static bool TryAdd<TKey,TValue>(IDictionary<TKey,TValue> source,TKey key,TValue value){if(source==null)throw new ArgumentNullException("dictionary");if(source.ContainsKey(key))return false;source.Add(key,value);return true;}
}
