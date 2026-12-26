using System;
namespace Dolphin.Timing;
/// <summary>System.DateTime for AOT, proleptic Gregorian. The console keeps one clock and has
/// no time zone, so Now and UtcNow return the same value.</summary>
public readonly struct DateTime : IEquatable<DateTime>, IComparable<DateTime>
{
    private const long UnixTicks=621355968000000000;
    private readonly long ticks;
    public DateTime(long ticks){if(ticks<0||ticks>3155378975999999999)throw new ArgumentOutOfRangeException("ticks");this.ticks=ticks;}
    public DateTime(int year,int month,int day):this(year,month,day,0,0,0){}
    public DateTime(int year,int month,int day,int hour,int minute,int second)
    {
        if(year<1||year>9999||month<1||month>12||day<1||day>DaysInMonth(year,month)||hour<0||hour>23||minute<0||minute>59||second<0||second>59)throw new ArgumentOutOfRangeException("date");
        ticks=((DaysBefore(year)+DayOfYearBefore(year,month)+day-1)*86400L+hour*3600+minute*60+second)*TimeSpan.TicksPerSecond;
    }
    private static int DaysBefore(int year){int y=year-1;return y*365+y/4-y/100+y/400;}
    private static int DayOfYearBefore(int year,int month){int days=0;for(int m=1;m<month;m++)days+=DaysInMonth(year,m);return days;}
    public static bool IsLeapYear(int year)=>year%4==0&&(year%100!=0||year%400==0);
    public static int DaysInMonth(int year,int month)
    {
        if(month<1||month>12)throw new ArgumentOutOfRangeException("month");
        return month==2?(IsLeapYear(year)?29:28):month==4||month==6||month==9||month==11?30:31;
    }
    public static DateTime Now
    {
        get
        {
            long seconds=SystemClock.Read().Seconds,sub=Clock.Timestamp%1000000;
            return new DateTime(UnixTicks+seconds*TimeSpan.TicksPerSecond+sub*10);
        }
    }
    public static DateTime UtcNow=>Now;
    public static DateTime Today=>Now.Date;
    public long Ticks=>ticks;
    private int Part(int part)
    {
        int days=(int)(ticks/TimeSpan.TicksPerDay),year=1+days/366;
        while(DaysBefore(year+1)<=days)year++;
        if(part==0)return year;
        int rest=days-DaysBefore(year),month=1;
        if(part==3)return rest+1;
        while(rest>=DaysInMonth(year,month)){rest-=DaysInMonth(year,month);month++;}
        return part==1?month:rest+1;
    }
    public int Year=>Part(0);
    public int Month=>Part(1);
    public int Day=>Part(2);
    public int DayOfYear=>Part(3);
    public int Hour=>(int)(ticks/TimeSpan.TicksPerHour%24);
    public int Minute=>(int)(ticks/TimeSpan.TicksPerMinute%60);
    public int Second=>(int)(ticks/TimeSpan.TicksPerSecond%60);
    public int Millisecond=>(int)(ticks/TimeSpan.TicksPerMillisecond%1000);
    public TimeSpan TimeOfDay=>new TimeSpan(ticks%TimeSpan.TicksPerDay);
    public DateTime Date=>new DateTime(ticks-ticks%TimeSpan.TicksPerDay);
    public DateTime Add(TimeSpan value)=>new DateTime(ticks+value.Ticks);
    public DateTime Subtract(TimeSpan value)=>new DateTime(ticks-value.Ticks);
    public TimeSpan Subtract(DateTime value)=>new TimeSpan(ticks-value.ticks);
    public DateTime AddTicks(long value)=>new DateTime(ticks+value);
    public DateTime AddMilliseconds(double value)=>Add(TimeSpan.FromMilliseconds(value));
    public DateTime AddSeconds(double value)=>Add(TimeSpan.FromSeconds(value));
    public DateTime AddMinutes(double value)=>Add(TimeSpan.FromMinutes(value));
    public DateTime AddHours(double value)=>Add(TimeSpan.FromHours(value));
    public DateTime AddDays(double value)=>Add(TimeSpan.FromDays(value));
    public static DateTime operator+(DateTime a,TimeSpan b)=>a.Add(b);
    public static DateTime operator-(DateTime a,TimeSpan b)=>a.Subtract(b);
    public static TimeSpan operator-(DateTime a,DateTime b)=>a.Subtract(b);
    public static bool operator==(DateTime a,DateTime b)=>a.ticks==b.ticks;
    public static bool operator!=(DateTime a,DateTime b)=>a.ticks!=b.ticks;
    public static bool operator<(DateTime a,DateTime b)=>a.ticks<b.ticks;
    public static bool operator>(DateTime a,DateTime b)=>a.ticks>b.ticks;
    public static bool operator<=(DateTime a,DateTime b)=>a.ticks<=b.ticks;
    public static bool operator>=(DateTime a,DateTime b)=>a.ticks>=b.ticks;
    public bool Equals(DateTime other)=>ticks==other.ticks;
    public override bool Equals(object? value)=>value is DateTime other&&ticks==other.ticks;
    public override int GetHashCode()=>(int)ticks^(int)(ticks>>32);
    public int CompareTo(DateTime other)=>ticks<other.ticks?-1:ticks>other.ticks?1:0;
    private static string Two(int value)=>value<10?"0"+value.ToString():value.ToString();
    public string ToLongTimeString()=>Two(Hour)+":"+Two(Minute)+":"+Two(Second);
    public override string ToString()=>Two(Month)+"/"+Two(Day)+"/"+Year.ToString()+" "+ToLongTimeString();
}
