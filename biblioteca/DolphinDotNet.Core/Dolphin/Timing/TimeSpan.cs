using System;
namespace Dolphin.Timing;
/// <summary>System.TimeSpan for AOT: a signed count of 100 ns ticks.</summary>
public readonly struct TimeSpan : IEquatable<TimeSpan>, IComparable<TimeSpan>
{
    public const long TicksPerMillisecond=10000,TicksPerSecond=10000000,TicksPerMinute=600000000,TicksPerHour=36000000000,TicksPerDay=864000000000;
    public static readonly TimeSpan Zero=new TimeSpan(0L);
    public static readonly TimeSpan MaxValue=new TimeSpan(long.MaxValue);
    public static readonly TimeSpan MinValue=new TimeSpan(long.MinValue);
    private readonly long ticks;
    public TimeSpan(long ticks){this.ticks=ticks;}
    public TimeSpan(int hours,int minutes,int seconds){ticks=(hours*3600L+minutes*60L+seconds)*TicksPerSecond;}
    public TimeSpan(int days,int hours,int minutes,int seconds){ticks=(days*86400L+hours*3600L+minutes*60L+seconds)*TicksPerSecond;}
    public TimeSpan(int days,int hours,int minutes,int seconds,int milliseconds){ticks=(days*86400L+hours*3600L+minutes*60L+seconds)*TicksPerSecond+milliseconds*TicksPerMillisecond;}
    public long Ticks=>ticks;
    public int Days=>(int)(ticks/TicksPerDay);
    public int Hours=>(int)(ticks/TicksPerHour%24);
    public int Minutes=>(int)(ticks/TicksPerMinute%60);
    public int Seconds=>(int)(ticks/TicksPerSecond%60);
    public int Milliseconds=>(int)(ticks/TicksPerMillisecond%1000);
    public double TotalDays=>ticks/(double)TicksPerDay;
    public double TotalHours=>ticks/(double)TicksPerHour;
    public double TotalMinutes=>ticks/(double)TicksPerMinute;
    public double TotalSeconds=>ticks/(double)TicksPerSecond;
    public double TotalMilliseconds=>ticks/(double)TicksPerMillisecond;
    private static TimeSpan From(double value,long scale)
    {
        if(value!=value)throw new ArgumentException("TimeSpan does not accept NaN.");
        double result=value*scale;
        if(result>=9223372036854775807d||result<=-9223372036854775808d)throw new OverflowException("TimeSpan overflowed.");
        return new TimeSpan((long)result);
    }
    public static TimeSpan FromDays(double value)=>From(value,TicksPerDay);
    public static TimeSpan FromHours(double value)=>From(value,TicksPerHour);
    public static TimeSpan FromMinutes(double value)=>From(value,TicksPerMinute);
    public static TimeSpan FromSeconds(double value)=>From(value,TicksPerSecond);
    public static TimeSpan FromMilliseconds(double value)=>From(value,TicksPerMillisecond);
    public static TimeSpan FromTicks(long value)=>new TimeSpan(value);
    public TimeSpan Add(TimeSpan other)=>new TimeSpan(checked(ticks+other.ticks));
    public TimeSpan Subtract(TimeSpan other)=>new TimeSpan(checked(ticks-other.ticks));
    public TimeSpan Negate()=>new TimeSpan(checked(-ticks));
    public TimeSpan Duration()=>ticks<0?Negate():this;
    public static TimeSpan operator+(TimeSpan a,TimeSpan b)=>a.Add(b);
    public static TimeSpan operator-(TimeSpan a,TimeSpan b)=>a.Subtract(b);
    public static TimeSpan operator-(TimeSpan a)=>a.Negate();
    public static bool operator==(TimeSpan a,TimeSpan b)=>a.ticks==b.ticks;
    public static bool operator!=(TimeSpan a,TimeSpan b)=>a.ticks!=b.ticks;
    public static bool operator<(TimeSpan a,TimeSpan b)=>a.ticks<b.ticks;
    public static bool operator>(TimeSpan a,TimeSpan b)=>a.ticks>b.ticks;
    public static bool operator<=(TimeSpan a,TimeSpan b)=>a.ticks<=b.ticks;
    public static bool operator>=(TimeSpan a,TimeSpan b)=>a.ticks>=b.ticks;
    public bool Equals(TimeSpan other)=>ticks==other.ticks;
    public override bool Equals(object? value)=>value is TimeSpan other&&ticks==other.ticks;
    public override int GetHashCode()=>(int)ticks^(int)(ticks>>32);
    public int CompareTo(TimeSpan other)=>ticks<other.ticks?-1:ticks>other.ticks?1:0;
    public static int Compare(TimeSpan a,TimeSpan b)=>a.CompareTo(b);
    private static string Two(int value)=>value<10?"0"+value.ToString():value.ToString();
    public override string ToString()
    {
        int days=Days,fraction=(int)(ticks%TicksPerSecond);string text=ticks<0?"-":"";
        if(days!=0)text=text+(days<0?-days:days).ToString()+".";
        text=text+Two(Abs(Hours))+":"+Two(Abs(Minutes))+":"+Two(Abs(Seconds));
        if(fraction!=0){string tail=Abs(fraction).ToString();while(tail.Length<7)tail="0"+tail;text=text+"."+tail;}
        return text;
    }
    private static int Abs(int value)=>value<0?-value:value;
}
