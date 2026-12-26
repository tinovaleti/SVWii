/* Archivo de DolphinDotNet, modificado para SVWii en diciembre de 2026. Ver CREDITOS.md. */
using System;
using System.IO;
namespace Dolphin.IO;
public abstract class Stream : IDisposable
{
    public abstract bool CanRead {get;}
    public abstract bool CanWrite {get;}
    public abstract bool CanSeek {get;}
    public abstract long Length {get;}
    public abstract long Position {get;set;}
    public abstract int Read(byte[] buffer,int offset,int count);
    public abstract void Write(byte[] buffer,int offset,int count);
    public abstract long Seek(long offset,SeekOrigin origin);
    public abstract void SetLength(long length);
    public abstract void Flush();
    public virtual int ReadByte(){var buffer=new byte[1];return Read(buffer,0,1)==0?-1:buffer[0];}
    public virtual void WriteByte(byte value){var buffer=new byte[1];buffer[0]=value;Write(buffer,0,1);}
    public void CopyTo(Stream destination)=>CopyTo(destination,4096);
    public virtual void CopyTo(Stream destination,int bufferSize){if(destination==null)throw new ArgumentNullException("destination");if(bufferSize<=0)throw new ArgumentOutOfRangeException("bufferSize");if(!CanRead||!destination.CanWrite)throw new NotSupportedException();var buffer=new byte[bufferSize];int n;while((n=Read(buffer,0,buffer.Length))>0)destination.Write(buffer,0,n);}
    protected static void Validate(byte[] buffer,int offset,int count){if(buffer==null)throw new ArgumentNullException("buffer");if(offset<0||count<0)throw new ArgumentOutOfRangeException();if(offset>buffer.Length-count)throw new ArgumentException("Invalid buffer range.");}
    public virtual global::System.Threading.Tasks.Task<int> ReadAsync(byte[] buffer,int offset,int count)=>ReadAsync(buffer,offset,count,default);
    public virtual global::System.Threading.Tasks.Task<int> ReadAsync(byte[] buffer,int offset,int count,global::System.Threading.CancellationToken token){Validate(buffer,offset,count);return global::System.Threading.Tasks.Task.Run(()=>Read(buffer,offset,count>4096?4096:count),token);}
    public virtual global::System.Threading.Tasks.Task WriteAsync(byte[] buffer,int offset,int count)=>WriteAsync(buffer,offset,count,default);
    public virtual global::System.Threading.Tasks.Task WriteAsync(byte[] buffer,int offset,int count,global::System.Threading.CancellationToken token){Validate(buffer,offset,count);var work=new WriteWork(this,buffer,offset,count,token);Dolphin.Threading.Tasks.Scheduler.Post(work.Step);return work.Completion.Task;}
    public virtual global::System.Threading.Tasks.Task FlushAsync()=>FlushAsync(default);
    public virtual global::System.Threading.Tasks.Task FlushAsync(global::System.Threading.CancellationToken token)=>global::System.Threading.Tasks.Task.Run(Flush,token);
    public global::System.Threading.Tasks.Task CopyToAsync(Stream destination)=>CopyToAsync(destination,4096,default);
    public global::System.Threading.Tasks.Task CopyToAsync(Stream destination,int bufferSize)=>CopyToAsync(destination,bufferSize,default);
    public global::System.Threading.Tasks.Task CopyToAsync(Stream destination,int bufferSize,global::System.Threading.CancellationToken token){if(destination==null)throw new ArgumentNullException("destination");if(bufferSize<=0)throw new ArgumentOutOfRangeException("bufferSize");var work=new CopyWork(this,destination,bufferSize,token);Dolphin.Threading.Tasks.Scheduler.Post(work.Step);return work.Completion.Task;}
    private sealed class WriteWork
    {
        private readonly Stream stream;private readonly byte[] buffer;private int offset,count;private readonly global::System.Threading.CancellationToken token;
        internal readonly global::System.Threading.Tasks.TaskCompletionSource<int> Completion=new global::System.Threading.Tasks.TaskCompletionSource<int>();
        internal WriteWork(Stream stream,byte[] buffer,int offset,int count,global::System.Threading.CancellationToken token){this.stream=stream;this.buffer=buffer;this.offset=offset;this.count=count;this.token=token;}
        internal void Step(){try{token.ThrowIfCancellationRequested();var n=count>4096?4096:count;stream.Write(buffer,offset,n);offset+=n;count-=n;if(count==0)Completion.SetResult(0);else Dolphin.Threading.Tasks.Scheduler.Post(Step);}catch(Exception error){Completion.SetException(error);}}
    }
    private sealed class CopyWork
    {
        private readonly Stream source,destination;private readonly byte[] buffer;private readonly global::System.Threading.CancellationToken token;
        private global::System.Threading.Tasks.Task<int>? read;private global::System.Threading.Tasks.Task? write;
        internal readonly global::System.Threading.Tasks.TaskCompletionSource<int> Completion=new global::System.Threading.Tasks.TaskCompletionSource<int>();
        internal CopyWork(Stream source,Stream destination,int bufferSize,global::System.Threading.CancellationToken token){this.source=source;this.destination=destination;buffer=new byte[bufferSize>4096?4096:bufferSize];this.token=token;}
        internal void Step(){try{token.ThrowIfCancellationRequested();if(write!=null){write.GetAwaiter().GetResult();write=null;read=null;}if(read!=null){var n=read.GetAwaiter().GetResult();if(n==0){Completion.SetResult(0);return;}write=destination.WriteAsync(buffer,0,n,token);write.GetAwaiter().OnCompleted(Step);return;}read=source.ReadAsync(buffer,0,buffer.Length,token);read.GetAwaiter().OnCompleted(Step);}catch(Exception error){Completion.SetException(error);}}
    }
    public virtual void Close()=>Dispose();
    public virtual void Dispose(){}
}
public sealed class MemoryStream : Stream
{
    private byte[] buffer;
    private int origin,length,position;
    private readonly bool expandable,writable,visible;
    private bool disposed,lent,exposed;
    public MemoryStream():this(0){}
    public MemoryStream(int capacity){if(capacity<0)throw new ArgumentOutOfRangeException("capacity");buffer=new byte[capacity];expandable=true;writable=true;visible=true;}
    public MemoryStream(byte[] buffer):this(buffer,true){}
    public MemoryStream(byte[] buffer,bool writable):this(buffer,0,buffer==null?0:buffer.Length,writable,false){}
    public MemoryStream(byte[] buffer,int index,int count):this(buffer,index,count,true,false){}
    public MemoryStream(byte[] buffer,int index,int count,bool writable):this(buffer,index,count,writable,false){}
    public MemoryStream(byte[] buffer,int index,int count,bool writable,bool publiclyVisible){Validate(buffer,index,count);this.buffer=buffer;origin=index;length=count;this.writable=writable;visible=publiclyVisible;}
    // Un flujo que crece mucho pasa a hojas sueltas: no pide un bloque enorme, que con la memoria partida puede no entrar.
    private const int PageBits=16,PageSize=1<<PageBits,PageFrom=262144;
    private byte[]?[]? pages;private bool whole;
    // Si un flujo grande no entra en un solo arreglo, ToArray entrega uno vacio que representa las hojas: FileStream.Write lo reconoce y las escribe.
    private static byte[]? handed;private static byte[]?[]? handedPages;private static int handedLength;
    internal static bool WriteHanded(FileStream file,byte[] source)
    {
        if(handed==null||!ReferenceEquals(handed,source))return false;
        var all=handedPages!;int left=handedLength;handed=null;handedPages=null;
        for(int i=0;left>0;i++){int n=left<PageSize?left:PageSize;file.Write(all[i]!,0,n);left-=n;}
        return true;
    }
    private void Spread(int capacity)
    {
        if(pages==null)
        {
            if(whole||!expandable||origin!=0||exposed||lent||capacity<=PageFrom||capacity<=buffer.Length)return;
            pages=new byte[]?[64];
            for(int at=0,i=0;at<length;at+=PageSize,i++){var page=new byte[PageSize];Array.Copy(buffer,at,page,0,length-at<PageSize?length-at:PageSize);pages[i]=page;}
            buffer=new byte[0];
        }
        int need=(capacity+PageSize-1)>>PageBits;
        if(need>pages.Length){var more=new byte[]?[need*2];Array.Copy(pages,more,pages.Length);pages=more;}
        for(int i=need-1;i>=0&&pages[i]==null;i--)pages[i]=new byte[PageSize];
    }
    private void Join(){if(pages==null)return;var all=pages;pages=null;whole=true;var next=new byte[length];for(int at=0,i=0;at<length;at+=PageSize,i++)Array.Copy(all[i]!,0,next,at,length-at<PageSize?length-at:PageSize);buffer=next;}
    private void Move(int at,byte[] other,int offset,int count,bool store)
    {
        while(count>0)
        {
            int inside=at&(PageSize-1),n=PageSize-inside<count?PageSize-inside:count;var page=pages![at>>PageBits]!;
            if(store)Array.Copy(other,offset,page,inside,n);else Array.Copy(page,inside,other,offset,n);
            at+=n;offset+=n;count-=n;
        }
    }
    private void Check(){if(disposed)throw new ObjectDisposedException("MemoryStream");}
    // De una sola vez: el destino pide la memoria justa y no crece de a pedacitos.
    public override void CopyTo(Stream destination,int bufferSize){if(destination==null)throw new ArgumentNullException("destination");if(bufferSize<=0)throw new ArgumentOutOfRangeException("bufferSize");Check();if(!destination.CanWrite)throw new NotSupportedException();int from=position,n=length-from;if(n<=0)return;if(pages!=null){position=length;Pour(destination,from);return;}position=length;destination.Write(buffer,origin+from,n);}
    private void Pour(Stream destination,int from){while(from<length){int inside=from&(PageSize-1),n=PageSize-inside<length-from?PageSize-inside:length-from;destination.Write(pages![from>>PageBits]!,inside,n);from+=n;}}
    // ToArray de un flujo grande entrega este mismo bloque, recortado; quien escriba despues trabaja sobre una copia.
    private void Own(){Join();if(!lent)return;var mine=new byte[buffer.Length];Array.Copy(buffer,0,mine,0,length);buffer=mine;lent=false;}
    private void Ensure(int capacity){if(capacity<=buffer.Length-origin)return;if(!expandable)throw new NotSupportedException("Stream is not expandable.");var size=buffer.Length==0?256:buffer.Length>1073741823?int.MaxValue:buffer.Length>=2097152?buffer.Length+1048576:buffer.Length*2;if(size<capacity)size=capacity;var next=new byte[size];Array.Copy(buffer,origin,next,0,length);buffer=next;origin=0;lent=false;}
    public override bool CanRead=>!disposed;
    public override bool CanWrite=>!disposed&&writable;
    public override bool CanSeek=>!disposed;
    public override long Length {get {Check();return length;}}
    public override long Position {get {Check();return position;}set {Check();if(value<0||value>int.MaxValue)throw new ArgumentOutOfRangeException("value");position=(int)value;}}
    public int Capacity {get {Check();return pages!=null?length:buffer.Length-origin;}set {Check();Join();if(value<length)throw new ArgumentOutOfRangeException("value");if(!expandable&&value!=Capacity)throw new NotSupportedException();if(value==Capacity)return;var next=new byte[value];Array.Copy(buffer,origin,next,0,length);buffer=next;origin=0;lent=false;}}
    public override int Read(byte[] destination,int offset,int count){Check();Validate(destination,offset,count);var available=position>=length?0:length-position;if(count>available)count=available;if(count==0)return 0;if(pages!=null){Move(position,destination,offset,count,false);position+=count;return count;}Array.Copy(buffer,origin+position,destination,offset,count);position+=count;return count;}
    public override int ReadByte(){Check();if(position>=length)return -1;if(pages!=null){int at=position++;return pages[at>>PageBits]![at&(PageSize-1)];}return buffer[origin+position++];}
    public override void Write(byte[] source,int offset,int count){Check();Validate(source,offset,count);if(!writable)throw new NotSupportedException();if(count>int.MaxValue-position)throw new IOException("Stream is too large.");var end=position+count;Spread(end);if(pages!=null){Move(position,source,offset,count,true);position=end;if(end>length)length=end;return;}Own();Ensure(end);if(position>length)Array.Clear(buffer,origin+length,position-length);Array.Copy(source,offset,buffer,origin+position,count);position=end;if(end>length)length=end;}
    public override void WriteByte(byte value)
    {
        Check();if(!writable)throw new NotSupportedException();
        if(position==int.MaxValue)throw new IOException("Stream is too large.");
        int end=position+1;Spread(end);
        if(pages!=null){pages[position>>PageBits]![position&(PageSize-1)]=value;position=end;if(end>length)length=end;return;}
        Own();Ensure(end);
        if(position>length)Array.Clear(buffer,origin+length,position-length);
        buffer[origin+position]=value;position=end;if(end>length)length=end;
    }
    public override long Seek(long offset,SeekOrigin seekOrigin){Check();long basis=seekOrigin==SeekOrigin.Begin?0:seekOrigin==SeekOrigin.Current?position:seekOrigin==SeekOrigin.End?length:throw new ArgumentException("Invalid origin.");if(offset< -basis||offset>int.MaxValue-basis)throw new IOException("Invalid seek.");position=(int)(basis+offset);return origin+position;}
    public override void SetLength(long value){Check();if(!writable)throw new NotSupportedException();if(value<0||value>int.MaxValue)throw new ArgumentOutOfRangeException("value");Own();Ensure((int)value);if(value>length)Array.Clear(buffer,origin+length,(int)value-length);length=(int)value;if(position>length)position=length;}
    public override void Flush(){}
    public byte[] ToArray()
    {
        if(pages!=null)
        {
            byte[]? flat=null;
            try{flat=new byte[length];}catch(OutOfMemoryException){if(length<1048576)throw;}
            if(flat==null){handed=new byte[0];handedPages=pages;handedLength=length;return handed;}
            Move(0,flat,0,length,false);return flat;
        }
        if(expandable&&origin==0&&!exposed&&!lent&&length>=1048576){Dolphin.Runtime.NativeRuntime.ArrayShorten(buffer,length);lent=true;return buffer;}
        var result=new byte[length];Array.Copy(buffer,origin,result,0,length);return result;
    }
    public byte[] GetBuffer(){if(!visible)throw new UnauthorizedAccessException();Own();exposed=true;return buffer;}
    public void WriteTo(Stream destination){Check();if(destination==null)throw new ArgumentNullException("destination");if(pages!=null){Pour(destination,0);return;}destination.Write(buffer,origin,length);}
    public override void Dispose(){disposed=true;pages=null;}
}
