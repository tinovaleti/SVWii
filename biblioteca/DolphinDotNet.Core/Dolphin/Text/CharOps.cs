using System;
namespace Dolphin.Text;
/// <summary>System.Char classification. ASCII and Latin-1 are exact; above that, letters are the
/// characters that have a case pair plus the common alphabetic and CJK blocks.</summary>
public static class CharOps
{
    public static bool IsDigit(char c)=>c>='0'&&c<='9';
    public static bool IsPunctuation(char c)=>c<128?c>32&&c<127&&!IsLetterOrDigit(c)&&"$+<=>^`|~".IndexOf(c.ToString())<0:c==161||c==167||c==171||c==182||c==183||c==187||c==191||c>=0x2010&&c<=0x2027||c>=0x2030&&c<=0x205e||c>=0x3001&&c<=0x3003||c>=0x3008&&c<=0x3011;
    public static string ConvertFromUtf32(int code)=>code<0x10000?((char)code).ToString():((char)(0xd800+(code-0x10000>>10))).ToString()+((char)(0xdc00+(code-0x10000&1023))).ToString();
    public static bool IsNumber(char c)=>IsDigit(c)||c==178||c==179||c==185||c>=188&&c<=190;
    public static bool IsLetter(char c)
    {
        if(c<128)return c>='a'&&c<='z'||c>='A'&&c<='Z';
        if(c<256)return c==170||c==181||c==186||c>=192&&c!=215&&c!=247;
        return c<0x2c0||c>=0x370&&c<0x2000&&c!=0x37e||c>=0x3041&&c<=0x30ff&&c!=0x30fb||c>=0x3400&&c<=0x9fff||c>=0xac00&&c<=0xd7a3;
    }
    public static bool IsLetterOrDigit(char c)=>IsLetter(c)||IsDigit(c);
    public static bool IsWhiteSpace(char c)=>c==' '||c>=9&&c<=13||c==133||c==160||c==0x1680||c>=0x2000&&c<=0x200a||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000;
    public static bool IsControl(char c)=>c<32||c>=127&&c<160;
    public static bool IsUpper(char c)=>c<128?c>='A'&&c<='Z':IsLetter(c)&&ToLower(c)!=c;
    public static bool IsLower(char c)=>c<128?c>='a'&&c<='z':IsLetter(c)&&ToUpper(c)!=c;
    public static char ToUpper(char c)=>c<128?(c>='a'&&c<='z'?(char)(c-32):c):NativeText.TextCase(c.ToString(),false)[0];
    public static char ToLower(char c)=>c<128?(c>='A'&&c<='Z'?(char)(c+32):c):NativeText.TextCase(c.ToString(),true)[0];
    public static char ToUpperInvariant(char c)=>ToUpper(c);
    public static char ToLowerInvariant(char c)=>ToLower(c);
}
