using System;
namespace Microsoft.Xna.Framework
{
    /// <summary>Color de 32 bits: rojo en el byte bajo, alfa en el alto.</summary>
    public struct Color : IEquatable<Color>
    {
        private uint packed;
        public Color(uint packedValue) { packed = packedValue; }
        private static uint Byte(int v) => v < 0 ? 0u : v > 255 ? 255u : (uint)v;
        public Color(int r, int g, int b) { packed = Byte(r) | Byte(g) << 8 | Byte(b) << 16 | 0xff000000u; }
        public Color(int r, int g, int b, int alpha) { packed = Byte(r) | Byte(g) << 8 | Byte(b) << 16 | Byte(alpha) << 24; }
        public Color(byte r, byte g, byte b, byte alpha) { packed = (uint)(r | g << 8 | b << 16) | (uint)alpha << 24; }
        public Color(float r, float g, float b) : this((int)(r * 255f), (int)(g * 255f), (int)(b * 255f)) { }
        public Color(float r, float g, float b, float alpha) : this((int)(r * 255f), (int)(g * 255f), (int)(b * 255f), (int)(alpha * 255f)) { }
        public Color(Vector4 v) : this((int)(v.X * 255f), (int)(v.Y * 255f), (int)(v.Z * 255f), (int)(v.W * 255f)) { }
        public Color(Color color, float alpha) : this((int)color.R, (int)color.G, (int)color.B, (int)(alpha * 255f)) { }
        public byte R { get => (byte)packed; set => packed = packed & 0xffffff00u | value; }
        public byte G { get => (byte)(packed >> 8); set => packed = packed & 0xffff00ffu | (uint)value << 8; }
        public byte B { get => (byte)(packed >> 16); set => packed = packed & 0xff00ffffu | (uint)value << 16; }
        public byte A { get => (byte)(packed >> 24); set => packed = packed & 0x00ffffffu | (uint)value << 24; }
        public uint PackedValue { get => packed; set => packed = value; }
        public Vector4 ToVector4() => new Vector4(R / 255f, G / 255f, B / 255f, A / 255f);
        public static Color operator *(Color c, float s) => new Color((int)(c.R * s), (int)(c.G * s), (int)(c.B * s), (int)(c.A * s));
        public static Color Multiply(Color c, float s) => c * s;
        public static Color Lerp(Color a, Color b, float t)
        {
            t = MathHelper.Clamp(t, 0f, 1f);
            return new Color((int)MathHelper.Lerp(a.R, b.R, t), (int)MathHelper.Lerp(a.G, b.G, t), (int)MathHelper.Lerp(a.B, b.B, t), (int)MathHelper.Lerp(a.A, b.A, t));
        }
        public static bool operator ==(Color a, Color b) => a.packed == b.packed;
        public static bool operator !=(Color a, Color b) => a.packed != b.packed;
        public bool Equals(Color other) => packed == other.packed;
        public override bool Equals(object obj) => obj is Color c && packed == c.packed;
        public override int GetHashCode() => (int)packed;
        public override string ToString() => "{R:" + R + " G:" + G + " B:" + B + " A:" + A + "}";
        public static Color Transparent => new Color(0u);
        public static Color AliceBlue => new Color(0xfffff8f0u);
        public static Color AntiqueWhite => new Color(0xffd7ebfau);
        public static Color Aqua => new Color(0xffffff00u);
        public static Color Aquamarine => new Color(0xffd4ff7fu);
        public static Color Azure => new Color(0xfffffff0u);
        public static Color Beige => new Color(0xffdcf5f5u);
        public static Color Bisque => new Color(0xffc4e4ffu);
        public static Color Black => new Color(0xff000000u);
        public static Color BlanchedAlmond => new Color(0xffcdebffu);
        public static Color Blue => new Color(0xffff0000u);
        public static Color BlueViolet => new Color(0xffe22b8au);
        public static Color Brown => new Color(0xff2a2aa5u);
        public static Color BurlyWood => new Color(0xff87b8deu);
        public static Color CadetBlue => new Color(0xffa09e5fu);
        public static Color Chartreuse => new Color(0xff00ff7fu);
        public static Color Chocolate => new Color(0xff1e69d2u);
        public static Color Coral => new Color(0xff507fffu);
        public static Color CornflowerBlue => new Color(0xffed9564u);
        public static Color Cornsilk => new Color(0xffdcf8ffu);
        public static Color Crimson => new Color(0xff3c14dcu);
        public static Color Cyan => new Color(0xffffff00u);
        public static Color DarkBlue => new Color(0xff8b0000u);
        public static Color DarkCyan => new Color(0xff8b8b00u);
        public static Color DarkGoldenrod => new Color(0xff0b86b8u);
        public static Color DarkGray => new Color(0xffa9a9a9u);
        public static Color DarkGreen => new Color(0xff006400u);
        public static Color DarkKhaki => new Color(0xff6bb7bdu);
        public static Color DarkMagenta => new Color(0xff8b008bu);
        public static Color DarkOliveGreen => new Color(0xff2f6b55u);
        public static Color DarkOrange => new Color(0xff008cffu);
        public static Color DarkOrchid => new Color(0xffcc3299u);
        public static Color DarkRed => new Color(0xff00008bu);
        public static Color DarkSalmon => new Color(0xff7a96e9u);
        public static Color DarkSeaGreen => new Color(0xff8fbc8fu);
        public static Color DarkSlateBlue => new Color(0xff8b3d48u);
        public static Color DarkSlateGray => new Color(0xff4f4f2fu);
        public static Color DarkTurquoise => new Color(0xffd1ce00u);
        public static Color DarkViolet => new Color(0xffd30094u);
        public static Color DeepPink => new Color(0xff9314ffu);
        public static Color DeepSkyBlue => new Color(0xffffbf00u);
        public static Color DimGray => new Color(0xff696969u);
        public static Color DodgerBlue => new Color(0xffff901eu);
        public static Color Firebrick => new Color(0xff2222b2u);
        public static Color FloralWhite => new Color(0xfff0faffu);
        public static Color ForestGreen => new Color(0xff228b22u);
        public static Color Fuchsia => new Color(0xffff00ffu);
        public static Color Gainsboro => new Color(0xffdcdcdcu);
        public static Color GhostWhite => new Color(0xfffff8f8u);
        public static Color Gold => new Color(0xff00d7ffu);
        public static Color Goldenrod => new Color(0xff20a5dau);
        public static Color Gray => new Color(0xff808080u);
        public static Color Green => new Color(0xff008000u);
        public static Color GreenYellow => new Color(0xff2fffadu);
        public static Color Honeydew => new Color(0xfff0fff0u);
        public static Color HotPink => new Color(0xffb469ffu);
        public static Color IndianRed => new Color(0xff5c5ccdu);
        public static Color Indigo => new Color(0xff82004bu);
        public static Color Ivory => new Color(0xfff0ffffu);
        public static Color Khaki => new Color(0xff8ce6f0u);
        public static Color Lavender => new Color(0xfffae6e6u);
        public static Color LavenderBlush => new Color(0xfff5f0ffu);
        public static Color LawnGreen => new Color(0xff00fc7cu);
        public static Color LemonChiffon => new Color(0xffcdfaffu);
        public static Color LightBlue => new Color(0xffe6d8adu);
        public static Color LightCoral => new Color(0xff8080f0u);
        public static Color LightCyan => new Color(0xffffffe0u);
        public static Color LightGoldenrodYellow => new Color(0xffd2fafau);
        public static Color LightGray => new Color(0xffd3d3d3u);
        public static Color LightGreen => new Color(0xff90ee90u);
        public static Color LightPink => new Color(0xffc1b6ffu);
        public static Color LightSalmon => new Color(0xff7aa0ffu);
        public static Color LightSeaGreen => new Color(0xffaab220u);
        public static Color LightSkyBlue => new Color(0xffface87u);
        public static Color LightSlateGray => new Color(0xff998877u);
        public static Color LightSteelBlue => new Color(0xffdec4b0u);
        public static Color LightYellow => new Color(0xffe0ffffu);
        public static Color Lime => new Color(0xff00ff00u);
        public static Color LimeGreen => new Color(0xff32cd32u);
        public static Color Linen => new Color(0xffe6f0fau);
        public static Color Magenta => new Color(0xffff00ffu);
        public static Color Maroon => new Color(0xff000080u);
        public static Color MediumAquamarine => new Color(0xffaacd66u);
        public static Color MediumBlue => new Color(0xffcd0000u);
        public static Color MediumOrchid => new Color(0xffd355bau);
        public static Color MediumPurple => new Color(0xffdb7093u);
        public static Color MediumSeaGreen => new Color(0xff71b33cu);
        public static Color MediumSlateBlue => new Color(0xffee687bu);
        public static Color MediumSpringGreen => new Color(0xff9afa00u);
        public static Color MediumTurquoise => new Color(0xffccd148u);
        public static Color MediumVioletRed => new Color(0xff8515c7u);
        public static Color MidnightBlue => new Color(0xff701919u);
        public static Color MintCream => new Color(0xfffafff5u);
        public static Color MistyRose => new Color(0xffe1e4ffu);
        public static Color Moccasin => new Color(0xffb5e4ffu);
        public static Color NavajoWhite => new Color(0xffaddeffu);
        public static Color Navy => new Color(0xff800000u);
        public static Color OldLace => new Color(0xffe6f5fdu);
        public static Color Olive => new Color(0xff008080u);
        public static Color OliveDrab => new Color(0xff238e6bu);
        public static Color Orange => new Color(0xff00a5ffu);
        public static Color OrangeRed => new Color(0xff0045ffu);
        public static Color Orchid => new Color(0xffd670dau);
        public static Color PaleGoldenrod => new Color(0xffaae8eeu);
        public static Color PaleGreen => new Color(0xff98fb98u);
        public static Color PaleTurquoise => new Color(0xffeeeeafu);
        public static Color PaleVioletRed => new Color(0xff9370dbu);
        public static Color PapayaWhip => new Color(0xffd5efffu);
        public static Color PeachPuff => new Color(0xffb9daffu);
        public static Color Peru => new Color(0xff3f85cdu);
        public static Color Pink => new Color(0xffcbc0ffu);
        public static Color Plum => new Color(0xffdda0ddu);
        public static Color PowderBlue => new Color(0xffe6e0b0u);
        public static Color Purple => new Color(0xff800080u);
        public static Color Red => new Color(0xff0000ffu);
        public static Color RosyBrown => new Color(0xff8f8fbcu);
        public static Color RoyalBlue => new Color(0xffe16941u);
        public static Color SaddleBrown => new Color(0xff13458bu);
        public static Color Salmon => new Color(0xff7280fau);
        public static Color SandyBrown => new Color(0xff60a4f4u);
        public static Color SeaGreen => new Color(0xff578b2eu);
        public static Color SeaShell => new Color(0xffeef5ffu);
        public static Color Sienna => new Color(0xff2d52a0u);
        public static Color Silver => new Color(0xffc0c0c0u);
        public static Color SkyBlue => new Color(0xffebce87u);
        public static Color SlateBlue => new Color(0xffcd5a6au);
        public static Color SlateGray => new Color(0xff908070u);
        public static Color Snow => new Color(0xfffafaffu);
        public static Color SpringGreen => new Color(0xff7fff00u);
        public static Color SteelBlue => new Color(0xffb48246u);
        public static Color Tan => new Color(0xff8cb4d2u);
        public static Color Teal => new Color(0xff808000u);
        public static Color Thistle => new Color(0xffd8bfd8u);
        public static Color Tomato => new Color(0xff4763ffu);
        public static Color Turquoise => new Color(0xffd0e040u);
        public static Color Violet => new Color(0xffee82eeu);
        public static Color Wheat => new Color(0xffb3def5u);
        public static Color White => new Color(0xffffffffu);
        public static Color WhiteSmoke => new Color(0xfff5f5f5u);
        public static Color Yellow => new Color(0xff00ffffu);
        public static Color YellowGreen => new Color(0xff32cd9au);
    }
}
