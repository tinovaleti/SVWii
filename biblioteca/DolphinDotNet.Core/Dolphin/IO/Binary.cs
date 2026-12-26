using System;
using System.IO;
namespace Dolphin.IO;
/// <summary>System.IO.BinaryReader: little endian values, UTF-8 text with a 7-bit length.</summary>
public class BinaryReader : IDisposable
{
    private readonly Stream stream;private readonly byte[] scratch=new byte[8];
    public BinaryReader(Stream input){if(input==null)throw new ArgumentNullException("input");stream=input;}
    public BinaryReader(Stream input,Dolphin.Text.Encoding encoding):this(input){}
    public Stream BaseStream=>stream;
    private void Fill(int count){int at=0;while(at<count){int n=stream.Read(scratch,at,count-at);if(n<=0)throw new EndOfStreamException("Unable to read beyond the end of the stream.");at+=n;}}
    public virtual byte ReadByte(){int value=stream.ReadByte();if(value<0)throw new EndOfStreamException("Unable to read beyond the end of the stream.");return (byte)value;}
    public virtual sbyte ReadSByte()=>(sbyte)ReadByte();
    public virtual bool ReadBoolean()=>ReadByte()!=0;
    public virtual short ReadInt16(){Fill(2);return (short)(scratch[0]|scratch[1]<<8);}
    public virtual ushort ReadUInt16(){Fill(2);return (ushort)(scratch[0]|scratch[1]<<8);}
    public virtual int ReadInt32(){Fill(4);return scratch[0]|scratch[1]<<8|scratch[2]<<16|scratch[3]<<24;}
    public virtual uint ReadUInt32()=>(uint)ReadInt32();
    public virtual long ReadInt64(){uint low=ReadUInt32();uint high=ReadUInt32();return (long)((ulong)high<<32|low);}
    public virtual ulong ReadUInt64()=>(ulong)ReadInt64();
    public virtual float ReadSingle()=>Dolphin.Numerics.BitConverter.Int32BitsToSingle(ReadInt32());
    public virtual double ReadDouble()=>DoubleBits.ToDouble(ReadInt64());
    public virtual byte[] ReadBytes(int count)
    {
        if(count<0)throw new ArgumentOutOfRangeException("count");
        var result=new byte[count];int at=0;
        while(at<count){int n=stream.Read(result,at,count-at);if(n<=0)break;at+=n;}
        if(at<count){var shorter=new byte[at];Array.Copy(result,0,shorter,0,at);return shorter;}
        return result;
    }
    public virtual int Read(byte[] buffer,int index,int count)=>stream.Read(buffer,index,count);
    public int Read7BitEncodedInt(){int value=0;for(int shift=0;shift<35;shift+=7){byte b=ReadByte();value|=(b&127)<<shift;if((b&128)==0)return value;}throw new FormatException("Invalid 7-bit integer.");}
    public virtual string ReadString()
    {
        int length=Read7BitEncodedInt();if(length<0)throw new IOException("Invalid string length.");
        if(length==0)return "";
        var bytes=ReadBytes(length);if(bytes.Length<length)throw new EndOfStreamException("Unable to read beyond the end of the stream.");
        return new Dolphin.Text.UTF8Encoding().GetString(bytes,0,length);
    }
    public virtual void Close()=>Dispose();
    public void Dispose()=>stream.Dispose();
}
/// <summary>System.IO.BinaryWriter: little endian values, UTF-8 text with a 7-bit length.</summary>
public class BinaryWriter : IDisposable
{
    private readonly Stream stream;private readonly byte[] scratch=new byte[8];
    protected BinaryWriter(){stream=new MemoryStream();}
    public BinaryWriter(Stream output){if(output==null)throw new ArgumentNullException("output");stream=output;}
    public BinaryWriter(Stream output,Dolphin.Text.Encoding encoding):this(output){}
    public virtual Stream BaseStream=>stream;
    public virtual void Write(byte value)=>stream.WriteByte(value);
    public virtual void Write(sbyte value)=>stream.WriteByte((byte)value);
    public virtual void Write(bool value)=>stream.WriteByte((byte)(value?1:0));
    public virtual void Write(short value)=>Write((ushort)value);
    public virtual void Write(ushort value){scratch[0]=(byte)value;scratch[1]=(byte)(value>>8);stream.Write(scratch,0,2);}
    public virtual void Write(int value){scratch[0]=(byte)value;scratch[1]=(byte)(value>>8);scratch[2]=(byte)(value>>16);scratch[3]=(byte)(value>>24);stream.Write(scratch,0,4);}
    public virtual void Write(uint value)=>Write((int)value);
    public virtual void Write(long value){Write((int)value);Write((int)(value>>32));}
    public virtual void Write(ulong value)=>Write((long)value);
    public virtual void Write(float value)=>Write(Dolphin.Numerics.BitConverter.SingleToInt32Bits(value));
    public virtual void Write(double value)=>Write(DoubleBits.ToInt64(value));
    public virtual void Write(byte[] buffer){if(buffer==null)throw new ArgumentNullException("buffer");stream.Write(buffer,0,buffer.Length);}
    public virtual void Write(byte[] buffer,int index,int count)=>stream.Write(buffer,index,count);
    public void Write7BitEncodedInt(int value){uint rest=(uint)value;while(rest>=128){stream.WriteByte((byte)(rest|128));rest>>=7;}stream.WriteByte((byte)rest);}
    public virtual void Write(string value){if(value==null)throw new ArgumentNullException("value");var bytes=new Dolphin.Text.UTF8Encoding().GetBytes(value);Write7BitEncodedInt(bytes.Length);stream.Write(bytes,0,bytes.Length);}
    public virtual long Seek(int offset,SeekOrigin origin)=>stream.Seek(offset,origin);
    public virtual void Flush()=>stream.Flush();
    public virtual void Close()=>Dispose();
    public void Dispose(){stream.Flush();stream.Dispose();}
}
/// <summary>IEEE 754 double bits built with arithmetic, so no byte-order dependent copy is needed.</summary>
internal static class DoubleBits
{
    internal static double ToDouble(long bits)
    {
        int exponent=(int)(bits>>52)&2047;long mantissa=bits&0xfffffffffffffL;bool negative=bits<0;double value;
        if(exponent==2047)value=mantissa!=0?double.NaN:double.PositiveInfinity;
        else{
            if(exponent==0)exponent=1;else mantissa|=0x10000000000000L;
            value=mantissa;int power=exponent-1075;
            while(power>=30){value*=1073741824d;power-=30;}
            while(power>0){value*=2;power--;}
            while(power<=-30){value/=1073741824d;power+=30;}
            while(power<0){value/=2;power++;}
        }
        return negative?-value:value;
    }
    internal static long ToInt64(double value)
    {
        if(value!=value)return unchecked((long)0xfff8000000000000UL);
        bool negative=value<0||value==0&&1/value<0;if(negative)value=-value;
        long sign=negative?long.MinValue:0;
        if(value==0)return sign;
        if(value>double.MaxValue)return sign|0x7ff0000000000000L;
        int exponent=1075;
        while(value>=9007199254740992d){value/=2;exponent++;}
        while(value<4503599627370496d&&exponent>1){value*=2;exponent--;}
        long mantissa=(long)value;
        if(mantissa<0x10000000000000L)return sign|mantissa;
        return sign|(long)exponent<<52|mantissa&0xfffffffffffffL;
    }
}
