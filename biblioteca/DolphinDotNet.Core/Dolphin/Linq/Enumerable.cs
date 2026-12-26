using System;
using System.Collections;
using System.Collections.Generic;
namespace Dolphin.Linq;
public interface IGrouping<TKey,TElement> : IEnumerable<TElement> { TKey Key {get;} }
public interface ILookup<TKey,TElement> : IEnumerable<IGrouping<TKey,TElement>> { int Count {get;} IEnumerable<TElement> this[TKey key] {get;} bool Contains(TKey key); }
public interface IOrderedEnumerable<TElement> : IEnumerable<TElement> { }

/// <summary>LINQ to objects for AOT. Queries are lazy and ordering is stable, as in .NET.</summary>
public static class Enumerable
{
    private static void Source(object? source){if(source==null)throw new ArgumentNullException("source");}
    private static void Function(object? function){if(function==null)throw new ArgumentNullException("selector");}
    private static InvalidOperationException Empty()=>new InvalidOperationException("Sequence contains no elements");

    public static IEnumerable<T> Empty<T>()=>new List<T>(0);
    public static IEnumerable<T> AsEnumerable<T>(IEnumerable<T> source)=>source;
    public static List<T> ToList<T>(IEnumerable<T> source){Source(source);return new List<T>(source);}
    public static T[] ToArray<T>(IEnumerable<T> source){Source(source);return new List<T>(source).ToArray();}
    public static HashSet<T> ToHashSet<T>(IEnumerable<T> source){Source(source);var set=new HashSet<T>();foreach(var item in source)set.Add(item);return set;}

    public static IEnumerable<T> Where<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);return WhereIterator(source,predicate);}
    private static IEnumerable<T> WhereIterator<T>(IEnumerable<T> source,Func<T,bool> predicate){foreach(var item in source)if(predicate(item))yield return item;}
    public static IEnumerable<T> Where<T>(IEnumerable<T> source,Func<T,int,bool> predicate){Source(source);Function(predicate);return WhereIndexIterator(source,predicate);}
    private static IEnumerable<T> WhereIndexIterator<T>(IEnumerable<T> source,Func<T,int,bool> predicate){int index=0;foreach(var item in source)if(predicate(item,index++))yield return item;}
    public static IEnumerable<R> Select<T,R>(IEnumerable<T> source,Func<T,R> selector){Source(source);Function(selector);return SelectIterator(source,selector);}
    private static IEnumerable<R> SelectIterator<T,R>(IEnumerable<T> source,Func<T,R> selector){foreach(var item in source)yield return selector(item);}
    public static IEnumerable<R> Select<T,R>(IEnumerable<T> source,Func<T,int,R> selector){Source(source);Function(selector);return SelectIndexIterator(source,selector);}
    private static IEnumerable<R> SelectIndexIterator<T,R>(IEnumerable<T> source,Func<T,int,R> selector){int index=0;foreach(var item in source)yield return selector(item,index++);}
    public static IEnumerable<R> SelectMany<T,R>(IEnumerable<T> source,Func<T,IEnumerable<R>> selector){Source(source);Function(selector);return SelectManyIterator(source,selector);}
    private static IEnumerable<R> SelectManyIterator<T,R>(IEnumerable<T> source,Func<T,IEnumerable<R>> selector){foreach(var item in source)foreach(var inner in selector(item))yield return inner;}
    public static IEnumerable<R> SelectMany<T,C,R>(IEnumerable<T> source,Func<T,IEnumerable<C>> collection,Func<T,C,R> result){Source(source);Function(collection);Function(result);return SelectManyResultIterator(source,collection,result);}
    private static IEnumerable<R> SelectManyResultIterator<T,C,R>(IEnumerable<T> source,Func<T,IEnumerable<C>> collection,Func<T,C,R> result){foreach(var item in source)foreach(var inner in collection(item))yield return result(item,inner);}
    public static IEnumerable<T> Concat<T>(IEnumerable<T> first,IEnumerable<T> second){Source(first);Source(second);return ConcatIterator(first,second);}
    private static IEnumerable<T> ConcatIterator<T>(IEnumerable<T> first,IEnumerable<T> second){foreach(var item in first)yield return item;foreach(var item in second)yield return item;}
    public static IEnumerable<T> Append<T>(IEnumerable<T> source,T element){Source(source);return AppendIterator(source,element);}
    private static IEnumerable<T> AppendIterator<T>(IEnumerable<T> source,T element){foreach(var item in source)yield return item;yield return element;}
    public static IEnumerable<T> Skip<T>(IEnumerable<T> source,int count){Source(source);return SkipIterator(source,count);}
    private static IEnumerable<T> SkipIterator<T>(IEnumerable<T> source,int count){foreach(var item in source){if(count>0){count--;continue;}yield return item;}}
    public static IEnumerable<T> Take<T>(IEnumerable<T> source,int count){Source(source);return TakeIterator(source,count);}
    private static IEnumerable<T> TakeIterator<T>(IEnumerable<T> source,int count){if(count>0)foreach(var item in source){yield return item;if(--count==0)break;}}
    public static IEnumerable<T> Reverse<T>(IEnumerable<T> source){Source(source);return ReverseIterator(source);}
    private static IEnumerable<T> ReverseIterator<T>(IEnumerable<T> source){var items=new List<T>(source);for(int i=items.Count-1;i>=0;i--)yield return items[i];}
    public static IEnumerable<T> Distinct<T>(IEnumerable<T> source){Source(source);return DistinctIterator(source);}
    private static IEnumerable<T> DistinctIterator<T>(IEnumerable<T> source){var seen=new HashSet<T>();foreach(var item in source)if(seen.Add(item))yield return item;}
    public static IEnumerable<T> Except<T>(IEnumerable<T> first,IEnumerable<T> second){Source(first);Source(second);return ExceptIterator(first,second);}
    private static IEnumerable<T> ExceptIterator<T>(IEnumerable<T> first,IEnumerable<T> second){var seen=ToHashSet(second);foreach(var item in first)if(seen.Add(item))yield return item;}
    public static IEnumerable<T> Union<T>(IEnumerable<T> first,IEnumerable<T> second)=>Distinct(Concat(first,second));
    public static IEnumerable<T> Intersect<T>(IEnumerable<T> first,IEnumerable<T> second){Source(first);Source(second);return IntersectIterator(first,second);}
    private static IEnumerable<T> IntersectIterator<T>(IEnumerable<T> first,IEnumerable<T> second){var wanted=ToHashSet(second);foreach(var item in first)if(wanted.Remove(item))yield return item;}
    public static IEnumerable<int> Range(int start,int count){if(count<0||(long)start+count-1>int.MaxValue)throw new ArgumentOutOfRangeException("count");return RangeIterator(start,count);}
    private static IEnumerable<int> RangeIterator(int start,int count){for(int i=0;i<count;i++)yield return start+i;}
    public static IEnumerable<T> Repeat<T>(T element,int count){if(count<0)throw new ArgumentOutOfRangeException("count");return RepeatIterator(element,count);}
    private static IEnumerable<T> RepeatIterator<T>(T element,int count){for(int i=0;i<count;i++)yield return element;}
    public static IEnumerable<T> Cast<T>(IEnumerable source){Source(source);return CastIterator<T>(source);}
    private static IEnumerable<T> CastIterator<T>(IEnumerable source){foreach(object? item in source)yield return (T)item!;}
    public static IEnumerable<T> OfType<T>(IEnumerable source){Source(source);return OfTypeIterator<T>(source);}
    private static IEnumerable<T> OfTypeIterator<T>(IEnumerable source){foreach(object? item in source)if(item is T)yield return (T)item;}

    public static bool Any<T>(IEnumerable<T> source){Source(source);foreach(var item in source)return true;return false;}
    public static bool Any<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);foreach(var item in source)if(predicate(item))return true;return false;}
    public static bool All<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);foreach(var item in source)if(!predicate(item))return false;return true;}
    public static int Count<T>(IEnumerable<T> source){Source(source);int count=0;foreach(var item in source)count++;return count;}
    public static int Count<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);int count=0;foreach(var item in source)if(predicate(item))count++;return count;}
    public static bool Contains<T>(IEnumerable<T> source,T value){Source(source);var equal=EqualityComparer<T>.Default;foreach(var item in source)if(equal.Equals(item,value))return true;return false;}
    public static bool Contains<T>(IEnumerable<T> source,T value,IEqualityComparer<T>? comparer){if(comparer==null)return Contains(source,value);Source(source);foreach(var item in source)if(comparer.Equals(item,value))return true;return false;}
    public static bool SequenceEqual<T>(IEnumerable<T> first,IEnumerable<T> second)
    {
        Source(first);Source(second);var a=new List<T>(first);var b=new List<T>(second);if(a.Count!=b.Count)return false;
        var equal=EqualityComparer<T>.Default;for(int i=0;i<a.Count;i++)if(!equal.Equals(a[i],b[i]))return false;return true;
    }
    public static T First<T>(IEnumerable<T> source){Source(source);foreach(var item in source)return item;throw Empty();}
    public static T First<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);foreach(var item in source)if(predicate(item))return item;throw new InvalidOperationException("Sequence contains no matching element");}
    public static T FirstOrDefault<T>(IEnumerable<T> source){Source(source);foreach(var item in source)return item;return default!;}
    public static T FirstOrDefault<T>(IEnumerable<T> source,Func<T,bool> predicate){Source(source);Function(predicate);foreach(var item in source)if(predicate(item))return item;return default!;}
    public static T Last<T>(IEnumerable<T> source){Source(source);bool any=false;T last=default!;foreach(var item in source){last=item;any=true;}if(!any)throw Empty();return last;}
    public static T Last<T>(IEnumerable<T> source,Func<T,bool> predicate)=>Last(Where(source,predicate));
    public static T LastOrDefault<T>(IEnumerable<T> source){Source(source);T last=default!;foreach(var item in source)last=item;return last;}
    public static T LastOrDefault<T>(IEnumerable<T> source,Func<T,bool> predicate)=>LastOrDefault(Where(source,predicate));
    public static T Single<T>(IEnumerable<T> source){Source(source);bool any=false;T found=default!;foreach(var item in source){if(any)throw new InvalidOperationException("Sequence contains more than one element");found=item;any=true;}if(!any)throw Empty();return found;}
    public static T Single<T>(IEnumerable<T> source,Func<T,bool> predicate)=>Single(Where(source,predicate));
    public static T SingleOrDefault<T>(IEnumerable<T> source){Source(source);bool any=false;T found=default!;foreach(var item in source){if(any)throw new InvalidOperationException("Sequence contains more than one element");found=item;any=true;}return found;}
    public static T ElementAt<T>(IEnumerable<T> source,int index){Source(source);if(index>=0)foreach(var item in source)if(index--==0)return item;throw new ArgumentOutOfRangeException("index");}
    public static T ElementAtOrDefault<T>(IEnumerable<T> source,int index){Source(source);if(index>=0)foreach(var item in source)if(index--==0)return item;return default!;}
    public static T Aggregate<T>(IEnumerable<T> source,Func<T,T,T> function){Source(source);Function(function);bool any=false;T total=default!;foreach(var item in source){total=any?function(total,item):item;any=true;}if(!any)throw Empty();return total;}
    public static A Aggregate<T,A>(IEnumerable<T> source,A seed,Func<A,T,A> function){Source(source);Function(function);var total=seed;foreach(var item in source)total=function(total,item);return total;}

    public static int Sum(IEnumerable<int> source){Source(source);int total=0;foreach(var item in source)total=checked(total+item);return total;}
    public static float Sum(IEnumerable<float> source){Source(source);double total=0;foreach(var item in source)total+=item;return (float)total;}
    public static double Sum(IEnumerable<double> source){Source(source);double total=0;foreach(var item in source)total+=item;return total;}
    public static int Sum<T>(IEnumerable<T> source,Func<T,int> selector){Source(source);Function(selector);int total=0;foreach(var item in source)total=checked(total+selector(item));return total;}
    public static float Sum<T>(IEnumerable<T> source,Func<T,float> selector){Source(source);Function(selector);double total=0;foreach(var item in source)total+=selector(item);return (float)total;}
    public static double Sum<T>(IEnumerable<T> source,Func<T,double> selector){Source(source);Function(selector);double total=0;foreach(var item in source)total+=selector(item);return total;}

    private static T Extreme<T>(IEnumerable<T> source,int sign)
    {
        Source(source);var comparer=Comparer<T>.Default;bool any=false;T best=default!;
        foreach(var item in source){if(item==null)continue;if(!any||comparer.Compare(item,best)*sign>0){best=item;any=true;}}
        if(!any&&default(T)!=null)throw Empty();return best;
    }
    public static int Max(IEnumerable<int> source)=>Extreme(source,1);
    public static float Max(IEnumerable<float> source)=>Extreme(source,1);
    public static double Max(IEnumerable<double> source)=>Extreme(source,1);
    public static T Max<T>(IEnumerable<T> source)=>Extreme(source,1);
    public static int Max<T>(IEnumerable<T> source,Func<T,int> selector)=>Extreme(Select(source,selector),1);
    public static float Max<T>(IEnumerable<T> source,Func<T,float> selector)=>Extreme(Select(source,selector),1);
    public static double Max<T>(IEnumerable<T> source,Func<T,double> selector)=>Extreme(Select(source,selector),1);
    public static int Min(IEnumerable<int> source)=>Extreme(source,-1);
    public static float Min(IEnumerable<float> source)=>Extreme(source,-1);
    public static double Min(IEnumerable<double> source)=>Extreme(source,-1);
    public static T Min<T>(IEnumerable<T> source)=>Extreme(source,-1);
    public static int Min<T>(IEnumerable<T> source,Func<T,int> selector)=>Extreme(Select(source,selector),-1);
    public static float Min<T>(IEnumerable<T> source,Func<T,float> selector)=>Extreme(Select(source,selector),-1);
    public static double Min<T>(IEnumerable<T> source,Func<T,double> selector)=>Extreme(Select(source,selector),-1);

    public static Dictionary<K,T> ToDictionary<T,K>(IEnumerable<T> source,Func<T,K> key){Source(source);Function(key);var result=new Dictionary<K,T>();foreach(var item in source)result.Add(key(item),item);return result;}
    public static Dictionary<K,V> ToDictionary<T,K,V>(IEnumerable<T> source,Func<T,K> key,Func<T,V> value){Source(source);Function(key);Function(value);var result=new Dictionary<K,V>();foreach(var item in source)result.Add(key(item),value(item));return result;}
    public static IEnumerable<IGrouping<K,T>> GroupBy<T,K>(IEnumerable<T> source,Func<T,K> key){Source(source);Function(key);return new Lookup<K,T>(source,key);}
    public static ILookup<K,T> ToLookup<T,K>(IEnumerable<T> source,Func<T,K> key){Source(source);Function(key);return new Lookup<K,T>(source,key);}

    public static IOrderedEnumerable<T> OrderBy<T,K>(IEnumerable<T> source,Func<T,K> key){Source(source);Function(key);return new Ordered<T>(source,null,new KeyOrder<T,K>(key,null,1));}
    public static IOrderedEnumerable<T> OrderBy<T,K>(IEnumerable<T> source,Func<T,K> key,IComparer<K>? comparer){Source(source);Function(key);return new Ordered<T>(source,null,new KeyOrder<T,K>(key,comparer,1));}
    public static IOrderedEnumerable<T> OrderByDescending<T,K>(IEnumerable<T> source,Func<T,K> key){Source(source);Function(key);return new Ordered<T>(source,null,new KeyOrder<T,K>(key,null,-1));}
    public static IOrderedEnumerable<T> ThenBy<T,K>(IOrderedEnumerable<T> source,Func<T,K> key){Source(source);Function(key);var previous=(Ordered<T>)source;return new Ordered<T>(previous.Items,previous,new KeyOrder<T,K>(key,null,1));}
    public static IOrderedEnumerable<T> ThenByDescending<T,K>(IOrderedEnumerable<T> source,Func<T,K> key){Source(source);Function(key);var previous=(Ordered<T>)source;return new Ordered<T>(previous.Items,previous,new KeyOrder<T,K>(key,null,-1));}
}
internal abstract class Order<T>
{
    /// <summary>Evaluates the key once per element, as .NET does.</summary>
    internal abstract void Prepare(T[] items);
    internal abstract int Compare(int a,int b);
}
internal sealed class KeyOrder<T,K> : Order<T>
{
    private readonly Func<T,K> key;private readonly IComparer<K>? comparer;private readonly int sign;private K[]? keys;
    internal KeyOrder(Func<T,K> key,IComparer<K>? comparer,int sign){this.key=key;this.comparer=comparer;this.sign=sign;}
    internal override void Prepare(T[] items){var next=new K[items.Length];for(int i=0;i<items.Length;i++)next[i]=key(items[i]);keys=next;}
    internal override int Compare(int a,int b){int result=comparer!=null?comparer.Compare(keys![a],keys[b]):Comparer<K>.Default.Compare(keys![a],keys[b]);return result==0?0:result>0?sign:-sign;}
}
internal sealed class Ordered<T> : IOrderedEnumerable<T>
{
    internal readonly IEnumerable<T> Items;private readonly Ordered<T>? previous;private readonly Order<T> order;
    internal Ordered(IEnumerable<T> items,Ordered<T>? previous,Order<T> order){Items=items;this.previous=previous;this.order=order;}
    private void Prepare(T[] items){if(previous!=null)previous.Prepare(items);order.Prepare(items);}
    private int Compare(int a,int b){if(previous!=null){int first=previous.Compare(a,b);if(first!=0)return first;}return order.Compare(a,b);}
    private T[] Sorted()
    {
        var items=new List<T>(Items).ToArray();int count=items.Length;Prepare(items);
        var from=new int[count];var to=new int[count];for(int i=0;i<count;i++)from[i]=i;
        for(int width=1;width<count&&width>0;width*=2)
        {
            for(int start=0;start<count;start+=2*width)
            {
                int left=start,middle=start+width<count?start+width:count,right=middle,end=start+2*width<count?start+2*width:count;
                for(int at=start;at<end;at++)to[at]=left<middle&&(right>=end||Compare(from[left],from[right])<=0)?from[left++]:from[right++];
            }
            var swap=from;from=to;to=swap;
        }
        var result=new T[count];for(int i=0;i<count;i++)result[i]=items[from[i]];return result;
    }
    public IEnumerator<T> GetEnumerator(){var sorted=Sorted();return Dolphin.Collections.ArrayEnumerable<T>.Enumerate(sorted);}
    IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
}
internal sealed class Grouping<K,T> : IGrouping<K,T>
{
    internal readonly List<T> Items=new List<T>();
    internal Grouping(K key){Key=key;}
    public K Key {get;}
    public IEnumerator<T> GetEnumerator(){IEnumerable<T> items=Items;return items.GetEnumerator();}
    IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
}
internal sealed class Lookup<K,T> : ILookup<K,T>
{
    private readonly List<IGrouping<K,T>> groups=new List<IGrouping<K,T>>();
    internal Lookup(IEnumerable<T> source,Func<T,K> key)
    {
        var index=new Dictionary<K,Grouping<K,T>>();
        foreach(var item in source){var k=key(item);Grouping<K,T> group;if(!index.TryGetValue(k,out group)){group=new Grouping<K,T>(k);index.Add(k,group);groups.Add(group);}group.Items.Add(item);}
    }
    private IGrouping<K,T>? Find(K key){var equal=EqualityComparer<K>.Default;for(int i=0;i<groups.Count;i++)if(equal.Equals(groups[i].Key,key))return groups[i];return null;}
    public int Count=>groups.Count;
    public bool Contains(K key)=>Find(key)!=null;
    public IEnumerable<T> this[K key]{get{var found=Find(key);if(found!=null)return found;return new List<T>(0);}}
    public IEnumerator<IGrouping<K,T>> GetEnumerator(){IEnumerable<IGrouping<K,T>> all=groups;return all.GetEnumerator();}
    IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator();
}
