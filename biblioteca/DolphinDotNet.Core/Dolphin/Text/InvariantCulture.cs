/* Archivo de DolphinDotNet, modificado para SVWii en diciembre de 2026. Ver CREDITOS.md. */
using System;
namespace Dolphin.Globalization;
// Only the invariant provider is materialized; culture databases are unavailable.
public sealed class CultureInfo : IFormatProvider
{
    private CultureInfo(){}
    private static readonly CultureInfo invariant=new CultureInfo();
    public static CultureInfo InvariantCulture=>invariant;
    public static CultureInfo CurrentUICulture {get=>invariant;set{}}
    public CultureInfo(string name){}
    public static CultureInfo GetCultureInfo(string name)=>invariant;
    public string Name=>"en-US";
    public string TwoLetterISOLanguageName=>"en";
    public static CultureInfo CurrentCulture {get=>InvariantCulture;set{if(value==null)throw new ArgumentNullException("value");}}
    public object? GetFormat(Type? formatType)=>null;
}
