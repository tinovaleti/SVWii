using System;
using System.Collections;
using System.Collections.Generic;
namespace Dolphin.Collections;
/// <summary>System.Collections.ObjectModel.Collection: una lista que avisa cada cambio por metodos virtuales.</summary>
public class Collection<T> : IList<T>
{
    private readonly List<T> items = new();
    protected IList<T> Items => items;
    public int Count => items.Count;
    public bool IsReadOnly => false;
    public T this[int index] { get => items[index]; set => SetItem(index, value); }
    public void Add(T item) => InsertItem(items.Count, item);
    public void Insert(int index, T item) => InsertItem(index, item);
    public void RemoveAt(int index) => RemoveItem(index);
    public bool Remove(T item) { int i = items.IndexOf(item); if (i < 0) return false; RemoveItem(i); return true; }
    public void Clear() => ClearItems();
    public int IndexOf(T item) => items.IndexOf(item);
    public bool Contains(T item) => items.IndexOf(item) >= 0;
    public void CopyTo(T[] array, int index) => items.CopyTo(array, index);
    public IEnumerator<T> GetEnumerator() { IEnumerable<T> all = items; return all.GetEnumerator(); }
    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
    protected virtual void InsertItem(int index, T item) => items.Insert(index, item);
    protected virtual void SetItem(int index, T item) => items[index] = item;
    protected virtual void RemoveItem(int index) => items.RemoveAt(index);
    protected virtual void ClearItems() => items.Clear();
}
