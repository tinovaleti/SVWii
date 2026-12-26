using System;
namespace Microsoft.Xna.Framework
{
    public static class MathHelper
    {
        public const float Pi = 3.14159274f, TwoPi = 6.28318548f, PiOver2 = 1.57079637f, PiOver4 = 0.7853982f, E = 2.71828175f;
        public static float Clamp(float value, float min, float max) => value > max ? max : value < min ? min : value;
        public static int Clamp(int value, int min, int max) => value > max ? max : value < min ? min : value;
        public static float Lerp(float a, float b, float amount) => a + (b - a) * amount;
        public static float Max(float a, float b) => a > b ? a : b;
        public static float Min(float a, float b) => a < b ? a : b;
        public static int Max(int a, int b) => a > b ? a : b;
        public static int Min(int a, int b) => a < b ? a : b;
        public static float Distance(float a, float b) => a > b ? a - b : b - a;
        public static float ToRadians(float degrees) => degrees * 0.0174532924f;
        public static float ToDegrees(float radians) => radians * 57.2957764f;
        public static float CatmullRom(float a, float b, float c, float d, float t)
        {
            double s = t, s2 = s * s, s3 = s2 * s;
            return (float)(0.5 * (2.0 * b + (c - a) * s + (2.0 * a - 5.0 * b + 4.0 * c - d) * s2 + (3.0 * b - a - 3.0 * c + d) * s3));
        }
    }

    public struct Point : IEquatable<Point>
    {
        public int X, Y;
        public Point(int x, int y) { X = x; Y = y; }
        public Point(int value) { X = value; Y = value; }
        public static Point Zero => default;
        public static Point operator +(Point a, Point b) => new Point(a.X + b.X, a.Y + b.Y);
        public static Point operator -(Point a, Point b) => new Point(a.X - b.X, a.Y - b.Y);
        public static bool operator ==(Point a, Point b) => a.X == b.X && a.Y == b.Y;
        public static bool operator !=(Point a, Point b) => a.X != b.X || a.Y != b.Y;
        public bool Equals(Point other) => this == other;
        public override bool Equals(object obj) => obj is Point p && this == p;
        public override int GetHashCode() => (17 * 23 + X) * 23 + Y;
        public Vector2 ToVector2() => new Vector2(X, Y);
        public override string ToString() => "{X:" + X + " Y:" + Y + "}";
    }

    public struct Vector2 : IEquatable<Vector2>
    {
        public float X, Y;
        public Vector2(float x, float y) { X = x; Y = y; }
        public Vector2(float value) { X = value; Y = value; }
        public static Vector2 Zero => default;
        public static Vector2 One => new Vector2(1f, 1f);
        public static Vector2 UnitX => new Vector2(1f, 0f);
        public static Vector2 UnitY => new Vector2(0f, 1f);
        public static Vector2 operator -(Vector2 v) => new Vector2(-v.X, -v.Y);
        public static Vector2 operator +(Vector2 a, Vector2 b) => new Vector2(a.X + b.X, a.Y + b.Y);
        public static Vector2 operator -(Vector2 a, Vector2 b) => new Vector2(a.X - b.X, a.Y - b.Y);
        public static Vector2 operator *(Vector2 a, Vector2 b) => new Vector2(a.X * b.X, a.Y * b.Y);
        public static Vector2 operator *(Vector2 a, float s) => new Vector2(a.X * s, a.Y * s);
        public static Vector2 operator *(float s, Vector2 a) => new Vector2(a.X * s, a.Y * s);
        public static Vector2 operator /(Vector2 a, Vector2 b) => new Vector2(a.X / b.X, a.Y / b.Y);
        public static Vector2 operator /(Vector2 a, float s) { float f = 1f / s; return new Vector2(a.X * f, a.Y * f); }
        public static bool operator ==(Vector2 a, Vector2 b) => a.X == b.X && a.Y == b.Y;
        public static bool operator !=(Vector2 a, Vector2 b) => a.X != b.X || a.Y != b.Y;
        public static Vector2 Add(Vector2 a, Vector2 b) => a + b;
        public static Vector2 Subtract(Vector2 a, Vector2 b) => a - b;
        public static Vector2 Multiply(Vector2 a, float s) => a * s;
        public static float Dot(Vector2 a, Vector2 b) => a.X * b.X + a.Y * b.Y;
        public static float DistanceSquared(Vector2 a, Vector2 b) { float x = a.X - b.X, y = a.Y - b.Y; return x * x + y * y; }
        public static float Distance(Vector2 a, Vector2 b) => (float)Math.Sqrt(DistanceSquared(a, b));
        public static Vector2 Lerp(Vector2 a, Vector2 b, float t) => new Vector2(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t);
        public static Vector2 Max(Vector2 a, Vector2 b) => new Vector2(a.X > b.X ? a.X : b.X, a.Y > b.Y ? a.Y : b.Y);
        public static Vector2 Min(Vector2 a, Vector2 b) => new Vector2(a.X < b.X ? a.X : b.X, a.Y < b.Y ? a.Y : b.Y);
        public static void Max(ref Vector2 a, ref Vector2 b, out Vector2 result) { float x = a.X > b.X ? a.X : b.X, y = a.Y > b.Y ? a.Y : b.Y; result.X = x; result.Y = y; }
        public static void Min(ref Vector2 a, ref Vector2 b, out Vector2 result) { float x = a.X < b.X ? a.X : b.X, y = a.Y < b.Y ? a.Y : b.Y; result.X = x; result.Y = y; }
        public static Vector2 CatmullRom(Vector2 a, Vector2 b, Vector2 c, Vector2 d, float t) => new Vector2(MathHelper.CatmullRom(a.X, b.X, c.X, d.X, t), MathHelper.CatmullRom(a.Y, b.Y, c.Y, d.Y, t));
        public static Vector2 Transform(Vector2 v, Matrix m) => new Vector2(v.X * m.M11 + v.Y * m.M21 + m.M41, v.X * m.M12 + v.Y * m.M22 + m.M42);
        public static Vector2 Normalize(Vector2 v) { v.Normalize(); return v; }
        public float Length() => (float)Math.Sqrt(X * X + Y * Y);
        public float LengthSquared() => X * X + Y * Y;
        public void Normalize() { float f = 1f / (float)Math.Sqrt(X * X + Y * Y); X *= f; Y *= f; }
        public Point ToPoint() => new Point((int)X, (int)Y);
        public bool Equals(Vector2 other) => X == other.X && Y == other.Y;
        public override bool Equals(object obj) => obj is Vector2 v && X == v.X && Y == v.Y;
        public override int GetHashCode() => X.GetHashCode() * 397 ^ Y.GetHashCode();
        public override string ToString() => "{X:" + X + " Y:" + Y + "}";
    }

    public struct Vector3 : IEquatable<Vector3>
    {
        public float X, Y, Z;
        public Vector3(float x, float y, float z) { X = x; Y = y; Z = z; }
        public static Vector3 Zero => default;
        public static Vector3 One => new Vector3(1f, 1f, 1f);
        public static Vector3 operator +(Vector3 a, Vector3 b) => new Vector3(a.X + b.X, a.Y + b.Y, a.Z + b.Z);
        public static Vector3 operator -(Vector3 a, Vector3 b) => new Vector3(a.X - b.X, a.Y - b.Y, a.Z - b.Z);
        public static Vector3 operator *(Vector3 a, float s) => new Vector3(a.X * s, a.Y * s, a.Z * s);
        public static bool operator ==(Vector3 a, Vector3 b) => a.X == b.X && a.Y == b.Y && a.Z == b.Z;
        public static bool operator !=(Vector3 a, Vector3 b) => !(a == b);
        public bool Equals(Vector3 other) => this == other;
        public override bool Equals(object obj) => obj is Vector3 v && this == v;
        public override int GetHashCode() => (X.GetHashCode() * 397 ^ Y.GetHashCode()) * 397 ^ Z.GetHashCode();
        public override string ToString() => "{X:" + X + " Y:" + Y + " Z:" + Z + "}";
    }

    public struct Vector4 : IEquatable<Vector4>
    {
        public float X, Y, Z, W;
        public Vector4(float x, float y, float z, float w) { X = x; Y = y; Z = z; W = w; }
        public static Vector4 operator *(Vector4 a, float s) => new Vector4(a.X * s, a.Y * s, a.Z * s, a.W * s);
        public static Vector4 operator +(Vector4 a, Vector4 b) => new Vector4(a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W);
        public static bool operator ==(Vector4 a, Vector4 b) => a.X == b.X && a.Y == b.Y && a.Z == b.Z && a.W == b.W;
        public static bool operator !=(Vector4 a, Vector4 b) => !(a == b);
        public bool Equals(Vector4 other) => this == other;
        public override bool Equals(object obj) => obj is Vector4 v && this == v;
        public override int GetHashCode() => ((X.GetHashCode() * 397 ^ Y.GetHashCode()) * 397 ^ Z.GetHashCode()) * 397 ^ W.GetHashCode();
    }

    /// <summary>Matriz de 4x4 con la convencion de XNA: vectores fila, traslacion en la cuarta fila.</summary>
    public struct Matrix
    {
        public float M11, M12, M13, M14, M21, M22, M23, M24, M31, M32, M33, M34, M41, M42, M43, M44;
        public static Matrix Identity { get { var m = default(Matrix); m.M11 = 1f; m.M22 = 1f; m.M33 = 1f; m.M44 = 1f; return m; } }
        public Vector3 Translation { get => new Vector3(M41, M42, M43); set { M41 = value.X; M42 = value.Y; M43 = value.Z; } }
        public static Matrix CreateScale(float s) => CreateScale(s, s, s);
        public static Matrix CreateScale(float x, float y, float z) { var m = default(Matrix); m.M11 = x; m.M22 = y; m.M33 = z; m.M44 = 1f; return m; }
        public static Matrix CreateTranslation(float x, float y, float z) { var m = Identity; m.M41 = x; m.M42 = y; m.M43 = z; return m; }
        public static Matrix CreateRotationZ(float radians) { var m = Identity; float c = (float)Math.Cos(radians), s = (float)Math.Sin(radians); m.M11 = c; m.M12 = s; m.M21 = -s; m.M22 = c; return m; }
        public static Matrix operator *(Matrix a, Matrix b)
        {
            Matrix m;
            m.M11 = a.M11 * b.M11 + a.M12 * b.M21 + a.M13 * b.M31 + a.M14 * b.M41; m.M12 = a.M11 * b.M12 + a.M12 * b.M22 + a.M13 * b.M32 + a.M14 * b.M42;
            m.M13 = a.M11 * b.M13 + a.M12 * b.M23 + a.M13 * b.M33 + a.M14 * b.M43; m.M14 = a.M11 * b.M14 + a.M12 * b.M24 + a.M13 * b.M34 + a.M14 * b.M44;
            m.M21 = a.M21 * b.M11 + a.M22 * b.M21 + a.M23 * b.M31 + a.M24 * b.M41; m.M22 = a.M21 * b.M12 + a.M22 * b.M22 + a.M23 * b.M32 + a.M24 * b.M42;
            m.M23 = a.M21 * b.M13 + a.M22 * b.M23 + a.M23 * b.M33 + a.M24 * b.M43; m.M24 = a.M21 * b.M14 + a.M22 * b.M24 + a.M23 * b.M34 + a.M24 * b.M44;
            m.M31 = a.M31 * b.M11 + a.M32 * b.M21 + a.M33 * b.M31 + a.M34 * b.M41; m.M32 = a.M31 * b.M12 + a.M32 * b.M22 + a.M33 * b.M32 + a.M34 * b.M42;
            m.M33 = a.M31 * b.M13 + a.M32 * b.M23 + a.M33 * b.M33 + a.M34 * b.M43; m.M34 = a.M31 * b.M14 + a.M32 * b.M24 + a.M33 * b.M34 + a.M34 * b.M44;
            m.M41 = a.M41 * b.M11 + a.M42 * b.M21 + a.M43 * b.M31 + a.M44 * b.M41; m.M42 = a.M41 * b.M12 + a.M42 * b.M22 + a.M43 * b.M32 + a.M44 * b.M42;
            m.M43 = a.M41 * b.M13 + a.M42 * b.M23 + a.M43 * b.M33 + a.M44 * b.M43; m.M44 = a.M41 * b.M14 + a.M42 * b.M24 + a.M43 * b.M34 + a.M44 * b.M44;
            return m;
        }
    }

    public struct Rectangle : IEquatable<Rectangle>
    {
        public int X, Y, Width, Height;
        public Rectangle(int x, int y, int width, int height) { X = x; Y = y; Width = width; Height = height; }
        public Rectangle(Point location, Point size) { X = location.X; Y = location.Y; Width = size.X; Height = size.Y; }
        public static Rectangle Empty => default;
        public int Left => X;
        public int Right => X + Width;
        public int Top => Y;
        public int Bottom => Y + Height;
        public bool IsEmpty => Width == 0 && Height == 0 && X == 0 && Y == 0;
        public Point Location { get => new Point(X, Y); set { X = value.X; Y = value.Y; } }
        public Point Size { get => new Point(Width, Height); set { Width = value.X; Height = value.Y; } }
        public Point Center => new Point(X + Width / 2, Y + Height / 2);
        public bool Contains(int x, int y) => X <= x && x < X + Width && Y <= y && y < Y + Height;
        public bool Contains(Point p) => Contains(p.X, p.Y);
        public bool Contains(Vector2 p) => X <= p.X && p.X < X + Width && Y <= p.Y && p.Y < Y + Height;
        public bool Contains(Rectangle r) => X <= r.X && r.X + r.Width <= X + Width && Y <= r.Y && r.Y + r.Height <= Y + Height;
        public bool Intersects(Rectangle r) => r.X < X + Width && X < r.X + r.Width && r.Y < Y + Height && Y < r.Y + r.Height;
        public void Inflate(int horizontal, int vertical) { X -= horizontal; Y -= vertical; Width += horizontal * 2; Height += vertical * 2; }
        public void Offset(int x, int y) { X += x; Y += y; }
        public void Offset(Point p) { X += p.X; Y += p.Y; }
        public static Rectangle Union(Rectangle a, Rectangle b)
        {
            int x = Math.Min(a.X, b.X), y = Math.Min(a.Y, b.Y);
            return new Rectangle(x, y, Math.Max(a.Right, b.Right) - x, Math.Max(a.Bottom, b.Bottom) - y);
        }
        public static Rectangle Intersect(Rectangle a, Rectangle b)
        {
            if (!a.Intersects(b)) return default;
            int x = Math.Max(a.X, b.X), y = Math.Max(a.Y, b.Y);
            return new Rectangle(x, y, Math.Min(a.Right, b.Right) - x, Math.Min(a.Bottom, b.Bottom) - y);
        }
        public static bool operator ==(Rectangle a, Rectangle b) => a.X == b.X && a.Y == b.Y && a.Width == b.Width && a.Height == b.Height;
        public static bool operator !=(Rectangle a, Rectangle b) => !(a == b);
        public bool Equals(Rectangle other) => this == other;
        public override bool Equals(object obj) => obj is Rectangle r && this == r;
        public override int GetHashCode() => (((17 * 23 + X) * 23 + Y) * 23 + Width) * 23 + Height;
        public override string ToString() => "{X:" + X + " Y:" + Y + " Width:" + Width + " Height:" + Height + "}";
    }
}
