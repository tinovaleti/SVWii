using System;
namespace Dolphin.Cryptography;
public abstract class HashAlgorithm : IDisposable
{
    public byte[] ComputeHash(byte[] buffer){if(buffer==null)throw new ArgumentNullException("buffer");return ComputeHash(buffer,0,buffer.Length);}
    public byte[] ComputeHash(byte[] buffer,int offset,int count)
    {
        if(buffer==null)throw new ArgumentNullException("buffer");
        if(offset<0||count<0||offset>buffer.Length-count)throw new ArgumentOutOfRangeException("count");
        return Hash(buffer,offset,count);
    }
    protected abstract byte[] Hash(byte[] buffer,int offset,int count);
    public void Dispose(){}
}
/// <summary>SHA-256 según FIPS 180-4.</summary>
public class SHA256 : HashAlgorithm
{
    private static uint[]? constants,initial;
    public static SHA256 Create()=>new SHA256();
    // Las constantes son los primeros 32 bits de la parte decimal de raíces de números primos.
    private static void Prepare()
    {
        var k=new uint[64];var h=new uint[8];int found=0;
        for(uint n=2;found<64;n++)
        {
            bool prime=true;for(uint d=2;d*d<=n;d++)if(n%d==0){prime=false;break;}
            if(!prime)continue;
            if(found<8)h[found]=Root(n,2);
            k[found++]=Root(n,3);
        }
        constants=k;initial=h;
    }
    // Parte decimal de la raíz de n, bit a bit con enteros: busca el mayor r con r^power <= n * 2^(32*power).
    private static uint Root(uint n,int power)
    {
        ulong r=0;
        for(int bit=36;bit>=0;bit--){ulong t=r|(1UL<<bit);if(Fits(t,n,power))r=t;}
        return (uint)r;
    }
    private static bool Fits(ulong value,uint n,int power)
    {
        // Producto en palabras de 32 bits, de menor a mayor.
        var product=new uint[8];product[0]=1;uint low=(uint)value,high=(uint)(value>>32);
        for(int p=0;p<power;p++)
        {
            var next=new uint[8];
            for(int side=0;side<2;side++)
            {
                ulong carry=0;uint factor=side==0?low:high;
                for(int i=0;i+side<8;i++){ulong sum=(ulong)product[i]*factor+next[i+side]+carry;next[i+side]=(uint)sum;carry=sum>>32;}
            }
            product=next;
        }
        for(int i=7;i>power;i--)if(product[i]!=0)return false;
        if(product[power]!=n)return product[power]<n;
        for(int i=0;i<power;i++)if(product[i]!=0)return false;
        return true;
    }
    private static uint Turn(uint x,int n)=>(x>>n)|(x<<(32-n));
    protected override byte[] Hash(byte[] buffer,int offset,int count)
    {
        if(constants==null)Prepare();
        uint[] k=constants!,state=new uint[8],w=new uint[64];Array.Copy(initial!,state,8);
        var message=new byte[((count+8)/64+1)*64];Array.Copy(buffer,offset,message,0,count);message[count]=128;
        ulong bits=(ulong)count*8;for(int i=0;i<8;i++)message[message.Length-1-i]=(byte)(bits>>(8*i));
        for(int block=0;block<message.Length;block+=64)
        {
            for(int i=0;i<16;i++){int p=block+i*4;w[i]=((uint)message[p]<<24)|((uint)message[p+1]<<16)|((uint)message[p+2]<<8)|message[p+3];}
            for(int i=16;i<64;i++){uint x=w[i-15],y=w[i-2];w[i]=unchecked(w[i-16]+(Turn(x,7)^Turn(x,18)^(x>>3))+w[i-7]+(Turn(y,17)^Turn(y,19)^(y>>10)));}
            uint a=state[0],b=state[1],c=state[2],d=state[3],e=state[4],f=state[5],g=state[6],h=state[7];
            for(int i=0;i<64;i++)
            {
                uint t1=unchecked(h+(Turn(e,6)^Turn(e,11)^Turn(e,25))+((e&f)^(~e&g))+k[i]+w[i]);
                uint t2=unchecked((Turn(a,2)^Turn(a,13)^Turn(a,22))+((a&b)^(a&c)^(b&c)));
                h=g;g=f;f=e;e=unchecked(d+t1);d=c;c=b;b=a;a=unchecked(t1+t2);
            }
            unchecked{state[0]+=a;state[1]+=b;state[2]+=c;state[3]+=d;state[4]+=e;state[5]+=f;state[6]+=g;state[7]+=h;}
        }
        var result=new byte[32];for(int i=0;i<32;i++)result[i]=(byte)(state[i/4]>>(24-8*(i%4)));return result;
    }
}
