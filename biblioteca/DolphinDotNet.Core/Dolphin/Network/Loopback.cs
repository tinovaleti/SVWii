using System;
using System.Collections.Generic;
namespace Dolphin.Network
{
    public enum SelectMode { SelectRead=0,SelectWrite=1,SelectError=2 }
    public enum SocketShutdown { Receive=0,Send=1,Both=2 }
    public enum SocketOptionLevel { Socket=65535,IP=0,IPv6=41,Tcp=6,Udp=17 }
    public enum SocketOptionName { ReuseAddress=4,Broadcast=32,IPv6Only=27 }
    public enum SocketError { Success=0,MessageSize=10040,AddressAlreadyInUse=10048,ConnectionReset=10054,WouldBlock=10035 }
    /// <summary>Puerto UDP que solo existe dentro del programa.</summary>
    internal sealed class LoopbackPort
    {
        internal sealed class Packet { internal byte[] Data; internal int From; internal int Address; internal Packet(byte[] data,int from,int address=0x7f000001){Data=data;From=from;Address=address;} }
        private const int MostPackets=256;
        private static readonly List<LoopbackPort> open=new List<LoopbackPort>();
        private static int next=49152;
        private readonly Queue<Packet> packets=new Queue<Packet>();
        internal int Number {get;private set;}
        internal int Waiting=>packets.Count==0?0:packets.Peek().Data.Length;
        internal static LoopbackPort? Find(int number){for(int i=0;i<open.Count;i++)if(open[i].Number==number)return open[i];return null;}
        internal void Open(int number)
        {
            if(number==0){while(Find(next)!=null)next++;number=next++;if(next>65535)next=49152;}
            else if(Find(number)!=null)throw new SocketException((int)SocketError.AddressAlreadyInUse,-2);
            Number=number;open.Add(this);
        }
        // Como en UDP, si el que recibe no da abasto los paquetes se pierden.
        internal void Put(byte[] buffer,int offset,int count,int from){if(packets.Count>=MostPackets)return;var data=new byte[count];Array.Copy(buffer,offset,data,0,count);packets.Enqueue(new Packet(data,from));}
        internal void PutOutside(byte[] buffer,int count,int address,int from){var data=new byte[count];Array.Copy(buffer,0,data,0,count);packets.Enqueue(new Packet(data,from,address));}
        internal bool Full=>packets.Count>=MostPackets;
        internal Packet? Take()=>packets.Count==0?null:packets.Dequeue();
        internal void Close(){open.Remove(this);packets.Clear();Number=0;}
    }
}
namespace Dolphin.Network.Information
{
    // La consola no describe sus placas de red: las listas vienen vacías y no hay nombres de máquina.
    public sealed class IPGlobalProperties { public static IPGlobalProperties GetIPGlobalProperties()=>new IPGlobalProperties(); public string HostName=>"wii"; public string DomainName=>""; }
    public enum NetworkInterfaceType { Unknown=1,Ethernet=6,Loopback=24 }
    public enum NetworkInterfaceComponent { IPv4=0,IPv6=1 }
    public enum OperationalStatus { Up=1,Down=2 }
    public class NetworkInterface
    {
        public static NetworkInterface[] GetAllNetworkInterfaces()=>new NetworkInterface[0];
        public static bool GetIsNetworkAvailable()=>NetworkRuntime.IsReady;
        public virtual NetworkInterfaceType NetworkInterfaceType=>NetworkInterfaceType.Unknown;
        public virtual OperationalStatus OperationalStatus=>OperationalStatus.Down;
        public virtual bool Supports(NetworkInterfaceComponent component)=>false;
        public virtual PhysicalAddress GetPhysicalAddress()=>new PhysicalAddress(new byte[0]);
        public virtual IPInterfaceProperties GetIPProperties()=>new IPInterfaceProperties();
    }
    public class PhysicalAddress { private readonly byte[] bytes; public PhysicalAddress(byte[] address){bytes=address;} public byte[] GetAddressBytes()=>bytes; }
    public class IPInterfaceProperties { public virtual UnicastIPAddressInformationCollection UnicastAddresses=>new UnicastIPAddressInformationCollection(); }
    public class IPAddressInformation { public virtual IPAddress Address=>IPAddress.Any; }
    public class UnicastIPAddressInformation : IPAddressInformation { public virtual IPAddress IPv4Mask=>IPAddress.Any; }
    public class UnicastIPAddressInformationCollection { private readonly List<UnicastIPAddressInformation> items=new List<UnicastIPAddressInformation>(); public virtual IEnumerator<UnicastIPAddressInformation> GetEnumerator()=>items.GetEnumerator(); }
}
