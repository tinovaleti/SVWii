using System;
using System.Collections;
using System.Collections.Generic;
using System.Text;
using Microsoft.Xna.Framework.Wii;
namespace Microsoft.Xna.Framework.Wii
{
    /// <summary>Llamadas a source/xna_wii.c. El conversor las reemplaza por funciones de C.</summary>
    internal static class Native
    {
        internal static void XnaInit(int width, int height) => throw new PlatformNotSupportedException();
        internal static void XnaPresent() => throw new PlatformNotSupportedException();
        internal static void XnaClear(int color) => throw new PlatformNotSupportedException();
        internal static int XnaTextureCreate(int width, int height, int target) => throw new PlatformNotSupportedException();
        internal static int XnaTextureLoad(string name) => throw new PlatformNotSupportedException();
        internal static int XnaTextureSize(int id, int height) => throw new PlatformNotSupportedException();
        internal static void XnaImageOwner(object texture) => throw new PlatformNotSupportedException();
        internal static void XnaTextureFree(int id) => throw new PlatformNotSupportedException();
        internal static void XnaTextureSet(int id, object pixels, int offset) => throw new PlatformNotSupportedException();
        internal static void XnaTextureGet(int id, int x, int y, int w, int h, object pixels, int offset) => throw new PlatformNotSupportedException();
        internal static void XnaTarget(int id, int width, int height) => throw new PlatformNotSupportedException();
        internal static void XnaScissor(int x, int y, int w, int h) => throw new PlatformNotSupportedException();
        internal static void XnaViewport(int x, int y, int w, int h) => throw new PlatformNotSupportedException();
        internal static void XnaBatch(float[] sprites, int[] info, int count, float[] matrix, int state) => throw new PlatformNotSupportedException();
        internal static int XnaPad(int player, float[] axes) => throw new PlatformNotSupportedException();
        internal static int XnaPointer(float[] position) => throw new PlatformNotSupportedException();
        internal static int XnaStat(int which) => throw new PlatformNotSupportedException();
    }
    /// <summary>Mediciones de la capa: 0 llamadas de dibujo, 1 sprites, 2 bytes de texturas, 3 cuadros, 4 memoria libre, 5 bytes de la ultima imagen abierta.</summary>
    public static class Estado { public static int Leer(int which) => Native.XnaStat(which); }
}
namespace Microsoft.Xna.Framework.Graphics
{
    public enum Blend { One, Zero, SourceColor, InverseSourceColor, SourceAlpha, InverseSourceAlpha, DestinationColor, InverseDestinationColor, DestinationAlpha, InverseDestinationAlpha, BlendFactor, InverseBlendFactor, SourceAlphaSaturation }
    public enum BlendFunction { Add, Subtract, ReverseSubtract, Min, Max }
    public enum DepthFormat { None, Depth16, Depth24, Depth24Stencil8 }
    public enum RenderTargetUsage { DiscardContents, PreserveContents, PlatformContents }
    public enum SurfaceFormat { Color, Bgr565, Bgra5551, Bgra4444, Dxt1, Dxt3, Dxt5 }
    [Flags] public enum SpriteEffects { None = 0, FlipHorizontally = 1, FlipVertically = 2 }
    public enum SpriteSortMode { Deferred, Immediate, Texture, BackToFront, FrontToBack }
    public enum TextureFilter { Linear, Point }
    public enum TextureAddressMode { Wrap, Clamp }

    public abstract class GraphicsResource : IDisposable
    {
        internal GraphicsDevice device;
        public GraphicsDevice GraphicsDevice => device;
        public string Name { get; set; }
        public object Tag { get; set; }
        public bool IsDisposed { get; private set; }
        public void Dispose() { if (!IsDisposed) { Dispose(true); IsDisposed = true; } }
        protected virtual void Dispose(bool disposing) { }
        public override string ToString() => Name ?? "";
    }
    public class BlendState : GraphicsResource
    {
        public static readonly BlendState Opaque = new BlendState(Blend.One, Blend.Zero);
        public static readonly BlendState AlphaBlend = new BlendState(Blend.One, Blend.InverseSourceAlpha);
        public static readonly BlendState NonPremultiplied = new BlendState(Blend.SourceAlpha, Blend.InverseSourceAlpha);
        public static readonly BlendState Additive = new BlendState(Blend.SourceAlpha, Blend.One);
        public BlendState() { ColorSourceBlend = Blend.One; ColorDestinationBlend = Blend.Zero; }
        private BlendState(Blend source, Blend destination) { ColorSourceBlend = source; ColorDestinationBlend = destination; }
        public BlendFunction ColorBlendFunction { get; set; }
        public BlendFunction AlphaBlendFunction { get; set; }
        public Blend ColorSourceBlend { get; set; }
        public Blend ColorDestinationBlend { get; set; }
        public Blend AlphaSourceBlend { get; set; }
        public Blend AlphaDestinationBlend { get; set; }
        internal int Bits => (int)ColorSourceBlend | (int)ColorDestinationBlend << 4 | (int)ColorBlendFunction << 8;
    }
    public class SamplerState : GraphicsResource
    {
        public static readonly SamplerState PointClamp = new SamplerState { Filter = TextureFilter.Point, AddressU = TextureAddressMode.Clamp };
        public static readonly SamplerState PointWrap = new SamplerState { Filter = TextureFilter.Point };
        public static readonly SamplerState LinearClamp = new SamplerState { AddressU = TextureAddressMode.Clamp };
        public static readonly SamplerState LinearWrap = new SamplerState();
        public TextureFilter Filter { get; set; }
        public TextureAddressMode AddressU { get; set; }
        internal int Bits => (Filter == TextureFilter.Point ? 0 : 1 << 12) | (AddressU == TextureAddressMode.Clamp ? 0 : 1 << 13);
    }
    public class DepthStencilState : GraphicsResource { public static readonly DepthStencilState Default = new DepthStencilState(); public static readonly DepthStencilState None = new DepthStencilState(); }
    public class RasterizerState : GraphicsResource
    {
        public static readonly RasterizerState CullNone = new RasterizerState();
        public static readonly RasterizerState CullCounterClockwise = new RasterizerState();
        public bool ScissorTestEnable { get; set; }
    }
    /// <summary>La Wii no tiene sombreadores programables: solo existe para las firmas.</summary>
    public class Effect : GraphicsResource { }

    public struct Viewport
    {
        public int X { get; set; }
        public int Y { get; set; }
        public int Width { get; set; }
        public int Height { get; set; }
        public float MinDepth { get; set; }
        public float MaxDepth { get; set; }
        public Viewport(int x, int y, int width, int height) { X = x; Y = y; Width = width; Height = height; MinDepth = 0f; MaxDepth = 1f; }
        public Viewport(Rectangle bounds) : this(bounds.X, bounds.Y, bounds.Width, bounds.Height) { }
        public Rectangle Bounds { get => new Rectangle(X, Y, Width, Height); set { X = value.X; Y = value.Y; Width = value.Width; Height = value.Height; } }
        public Rectangle TitleSafeArea => Bounds;
        public float AspectRatio => Height == 0 ? 0f : (float)Width / Height;
    }
    public class DisplayMode
    {
        internal DisplayMode(int width, int height) { Width = width; Height = height; }
        public int Width { get; }
        public int Height { get; }
        public SurfaceFormat Format => SurfaceFormat.Color;
    }
    public class DisplayModeCollection : IEnumerable<DisplayMode>
    {
        private readonly List<DisplayMode> modes = new List<DisplayMode>();
        internal DisplayModeCollection() { modes.Add(new DisplayMode(1280, 720)); }
        public IEnumerator<DisplayMode> GetEnumerator() { IEnumerable<DisplayMode> all = modes; return all.GetEnumerator(); }
        IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
    }
    public class GraphicsAdapter
    {
        internal static readonly GraphicsAdapter Wii = new GraphicsAdapter();
        public static GraphicsAdapter DefaultAdapter => Wii;
        private readonly DisplayModeCollection modes = new DisplayModeCollection();
        public string Description => "Wii GX";
        public DisplayMode CurrentDisplayMode { get; } = new DisplayMode(1280, 720);
        public DisplayModeCollection SupportedDisplayModes => modes;
    }
    public class PresentationParameters
    {
        public int BackBufferWidth { get; set; } = 1280;
        public int BackBufferHeight { get; set; } = 720;
        public RenderTargetUsage RenderTargetUsage { get; set; }
        public bool IsFullScreen { get; set; } = true;
        public Rectangle Bounds => new Rectangle(0, 0, BackBufferWidth, BackBufferHeight);
    }
    public struct RenderTargetBinding
    {
        private readonly Texture target;
        public RenderTargetBinding(RenderTarget2D value) { target = value; }
        public Texture RenderTarget => target;
    }
    public class GraphicsDevice : IDisposable
    {
        private RenderTarget2D target; private Rectangle scissor; private Viewport viewport;
        private readonly RenderTargetBinding[] none = new RenderTargetBinding[0];
        public PresentationParameters PresentationParameters { get; } = new PresentationParameters();
        public GraphicsAdapter Adapter => GraphicsAdapter.Wii;
        public bool IsDisposed { get; private set; }
        internal GraphicsDevice() { Native.XnaInit(PresentationParameters.BackBufferWidth, PresentationParameters.BackBufferHeight); Bounds(); }
        internal void Resize(int width, int height) { PresentationParameters.BackBufferWidth = width; PresentationParameters.BackBufferHeight = height; if (target == null) { Native.XnaTarget(0, width, height); Bounds(); } }
        private void Bounds()
        {
            int w = target == null ? PresentationParameters.BackBufferWidth : target.Width, h = target == null ? PresentationParameters.BackBufferHeight : target.Height;
            Viewport = new Viewport(0, 0, w, h); ScissorRectangle = new Rectangle(0, 0, w, h);
        }
        public Viewport Viewport { get => viewport; set { viewport = value; Native.XnaViewport(value.X, value.Y, value.Width, value.Height); } }
        public Rectangle ScissorRectangle { get => scissor; set => scissor = value; }
        public void Clear(Color color) => Native.XnaClear((int)color.PackedValue);
        public void SetRenderTarget(RenderTarget2D value)
        {
            target = value;
            if (value == null) Native.XnaTarget(0, PresentationParameters.BackBufferWidth, PresentationParameters.BackBufferHeight);
            else Native.XnaTarget(value.id, value.Width, value.Height);
            Bounds();
        }
        public RenderTargetBinding[] GetRenderTargets() => target == null ? none : new[] { new RenderTargetBinding(target) };
        public void Present() => Native.XnaPresent();
        public void Dispose() { IsDisposed = true; }
    }

    public abstract class Texture : GraphicsResource { }
    public class Texture2D : Texture
    {
        internal int id; private int width, height, actualWidth, actualHeight;
        public Texture2D(GraphicsDevice graphicsDevice, int width, int height) : this(graphicsDevice, width, height, false) { }
        public Texture2D(GraphicsDevice graphicsDevice, int width, int height, bool mipmap, SurfaceFormat format) : this(graphicsDevice, width, height, false) { }
        internal Texture2D(GraphicsDevice graphicsDevice, int width, int height, bool target)
        {
            if (width <= 0 || height <= 0) throw new ArgumentOutOfRangeException("width");
            device = graphicsDevice; this.width = actualWidth = width; this.height = actualHeight = height;
            id = Native.XnaTextureCreate(width, height, target ? 1 : 0);
            if (id == 0) throw new OutOfMemoryException("No hay memoria para la textura.");
            Native.XnaImageOwner(this);      // si el programa se olvida de soltarla, se suelta cuando ya nadie la tiene
        }
        /// <summary>Abre una imagen ya convertida (.wtx); null si no esta.</summary>
        internal static Texture2D Open(GraphicsDevice device, string name) { int id = Native.XnaTextureLoad(name); return id == 0 ? null : new Texture2D(device, id) { Name = name }; }
        private Texture2D(GraphicsDevice graphicsDevice, int existing) { device = graphicsDevice; id = existing; width = actualWidth = Native.XnaTextureSize(existing, 0); height = actualHeight = Native.XnaTextureSize(existing, 1); }
        public int Width => width;
        public int Height => height;
        /// <summary>Tamano guardado; Width y Height pueden ser menores cuando la imagen lleva relleno.</summary>
        public int ActualWidth => actualWidth;
        public int ActualHeight => actualHeight;
        public Rectangle Bounds => new Rectangle(0, 0, width, height);
        public void SetImageSize(int width, int height) { this.width = width; this.height = height; }
        public void SetData<T>(T[] data) where T : struct => SetData(data, 0, data.Length);
        public void SetData<T>(T[] data, int startIndex, int elementCount) where T : struct
        {
            object all = data;
            // Color guarda un uint: se lee directo, sin una copia que en una hoja de personaje pesa casi 1 MB.
            if (all is Color[] || all is uint[]) { Native.XnaTextureSet(id, all, startIndex); return; }
            int count = actualWidth * actualHeight; var pixels = new uint[count];
            if (all is byte[] bytes) for (int i = 0, b = startIndex; i < count; i++, b += 4) pixels[i] = (uint)(bytes[b] | bytes[b + 1] << 8 | bytes[b + 2] << 16) | (uint)bytes[b + 3] << 24;
            else throw new NotSupportedException("Formato de pixeles sin soporte.");
            Native.XnaTextureSet(id, pixels, 0);
        }
        public void GetData<T>(T[] data) where T : struct => GetData(0, null, data, 0, data.Length);
        public void GetData<T>(T[] data, int startIndex, int elementCount) where T : struct => GetData(0, null, data, startIndex, elementCount);
        public void GetData<T>(int level, Rectangle? rect, T[] data, int startIndex, int elementCount) where T : struct
        {
            var area = rect.HasValue ? rect.Value : new Rectangle(0, 0, actualWidth, actualHeight);
            object all = data;
            if (all is Color[] || all is uint[]) { Native.XnaTextureGet(id, area.X, area.Y, area.Width, area.Height, all, startIndex); return; }
            int count = area.Width * area.Height; var pixels = new uint[count];
            Native.XnaTextureGet(id, area.X, area.Y, area.Width, area.Height, pixels, 0);
            if (all is byte[] bytes) for (int i = 0, b = startIndex; i < count; i++, b += 4) { uint p = pixels[i]; bytes[b] = (byte)p; bytes[b + 1] = (byte)(p >> 8); bytes[b + 2] = (byte)(p >> 16); bytes[b + 3] = (byte)(p >> 24); }
            else throw new NotSupportedException("Formato de pixeles sin soporte.");
        }
        protected override void Dispose(bool disposing) { if (id != 0) { Native.XnaTextureFree(id); id = 0; } }
    }
    public class RenderTarget2D : Texture2D
    {
        public RenderTarget2D(GraphicsDevice graphicsDevice, int width, int height) : base(graphicsDevice, width, height, true) { }
        public RenderTarget2D(GraphicsDevice graphicsDevice, int width, int height, bool mipMap, SurfaceFormat format, DepthFormat depth, int samples, RenderTargetUsage usage) : base(graphicsDevice, width, height, true) { RenderTargetUsage = usage; }
        public RenderTargetUsage RenderTargetUsage { get; }
        public bool IsContentLost => false;
    }

    public class SpriteFont
    {
        internal readonly Texture2D texture; private readonly Dictionary<char, int> index = new Dictionary<char, int>();
        internal readonly List<Rectangle> glyphs, cropping; internal readonly List<Vector3> kerning; private readonly char? fallback;
        public SpriteFont(Texture2D texture, List<Rectangle> glyphBounds, List<Rectangle> cropping, List<char> characters, int lineSpacing, float spacing, List<Vector3> kerning, char? defaultCharacter)
        {
            this.texture = texture; glyphs = glyphBounds; this.cropping = cropping; this.kerning = kerning; LineSpacing = lineSpacing; Spacing = spacing; fallback = defaultCharacter;
            for (int i = 0; i < characters.Count; i++) index[characters[i]] = i;
        }
        public Texture2D Texture => texture;
        public int LineSpacing { get; set; }
        public float Spacing { get; set; }
        internal int Find(char c)
        {
            if (index.TryGetValue(c, out int found)) return found;
            if (fallback.HasValue && index.TryGetValue(fallback.Value, out found)) return found;
            throw new ArgumentException("El caracter no esta en la fuente.");
        }
        public Vector2 MeasureString(StringBuilder text) => MeasureString(text.ToString());
        public Vector2 MeasureString(string text)
        {
            if (text.Length == 0) return Vector2.Zero;
            float width = 0f, x = 0f, tallest = LineSpacing; int lines = 0; bool first = true;
            for (int i = 0; i < text.Length; i++)
            {
                char c = text[i];
                if (c == '\r') continue;
                if (c == '\n') { lines++; tallest = LineSpacing; x = 0f; first = true; continue; }
                int g = Find(c); var k = kerning[g];
                if (first) { x = k.X > 0f ? k.X : 0f; first = false; } else x += Spacing + k.X;
                x += k.Y; float right = x + (k.Z > 0f ? k.Z : 0f); if (right > width) width = right; x += k.Z;
                if (cropping[g].Height > tallest) tallest = cropping[g].Height;
            }
            return new Vector2(width, lines * LineSpacing + tallest);
        }
    }

    public class SpriteBatch : GraphicsResource
    {
        private const int Floats = 12, Ints = 2, Chunk = 1024;
        public static float TextureTuckAmount;
        private readonly float[] matrix = new float[6]; private float[] sprites = new float[Chunk * Floats]; private int[] info = new int[Chunk * Ints];
        private int count, state; private SpriteSortMode sort; private bool begun, scissor;
        public SpriteBatch(GraphicsDevice graphicsDevice) { device = graphicsDevice; }
        public void Begin(SpriteSortMode sortMode = SpriteSortMode.Deferred, BlendState blendState = null, SamplerState samplerState = null, DepthStencilState depthStencilState = null, RasterizerState rasterizerState = null, Effect effect = null, Matrix? transformMatrix = null)
        {
            if (begun) throw new InvalidOperationException("Begin ya fue llamado.");
            begun = true; sort = sortMode; count = 0;
            state = (blendState ?? BlendState.AlphaBlend).Bits | (samplerState ?? SamplerState.LinearClamp).Bits | (int)sortMode << 16;
            scissor = rasterizerState != null && rasterizerState.ScissorTestEnable;
            var m = transformMatrix.HasValue ? transformMatrix.Value : Matrix.Identity;
            matrix[0] = m.M11; matrix[1] = m.M12; matrix[2] = m.M21; matrix[3] = m.M22; matrix[4] = m.M41; matrix[5] = m.M42;
        }
        public void End() { if (!begun) throw new InvalidOperationException("Falta Begin."); Flush(); begun = false; }
        private void Flush()
        {
            if (count == 0) return;
            var r = device.ScissorRectangle; var v = device.Viewport;
            if (scissor) Native.XnaScissor(r.X, r.Y, r.Width, r.Height); else Native.XnaScissor(v.X, v.Y, v.Width, v.Height);
            Native.XnaBatch(sprites, info, count, matrix, state); count = 0;
        }
        /// <summary>Guarda un sprite: posicion, recorte de la imagen, origen (en pixeles de la imagen), escala, giro y profundidad.</summary>
        private void Push(Texture2D texture, float x, float y, float sx, float sy, float sw, float sh, float ox, float oy, float scaleX, float scaleY, Color color, float rotation, SpriteEffects effects, float depth)
        {
            if (!begun) throw new InvalidOperationException("Falta Begin.");
            if (texture == null) throw new ArgumentNullException("texture");
            if (count * Floats == sprites.Length)
            {
                if (sort == SpriteSortMode.Deferred || sort == SpriteSortMode.Immediate) Flush();
                else { var s = new float[sprites.Length * 2]; Array.Copy(sprites, s, sprites.Length); sprites = s; var n = new int[info.Length * 2]; Array.Copy(info, n, info.Length); info = n; }
            }
            int f = count * Floats, k = count * Ints; var p = sprites;
            // El recorte se guarda en pixeles; xna_wii.c lo divide por el tamano real de la textura.
            p[f] = x; p[f + 1] = y; p[f + 2] = sx; p[f + 3] = sy; p[f + 4] = sw; p[f + 5] = sh; p[f + 6] = ox; p[f + 7] = oy; p[f + 8] = scaleX; p[f + 9] = scaleY; p[f + 10] = rotation; p[f + 11] = depth;
            info[k] = texture.id | (int)effects << 24; info[k + 1] = (int)color.PackedValue;
            count++;
            if (sort == SpriteSortMode.Immediate) Flush();
        }
        public void Draw(Texture2D texture, Vector2 position, Rectangle? sourceRectangle, Color color, float rotation, Vector2 origin, Vector2 scale, SpriteEffects effects, float layerDepth)
        {
            var s = sourceRectangle.HasValue ? sourceRectangle.Value : texture.Bounds;
            Push(texture, position.X, position.Y, s.X, s.Y, s.Width, s.Height, origin.X, origin.Y, scale.X, scale.Y, color, rotation, effects, layerDepth);
        }
        public void Draw(Texture2D texture, Vector2 position, Rectangle? sourceRectangle, Color color, float rotation, Vector2 origin, float scale, SpriteEffects effects, float layerDepth) => Draw(texture, position, sourceRectangle, color, rotation, origin, new Vector2(scale, scale), effects, layerDepth);
        public void Draw(Texture2D texture, Vector2 position, Rectangle? sourceRectangle, Color color) => Draw(texture, position, sourceRectangle, color, 0f, Vector2.Zero, Vector2.One, SpriteEffects.None, 0f);
        public void Draw(Texture2D texture, Vector2 position, Color color) => Draw(texture, position, null, color);
        public void Draw(Texture2D texture, Rectangle destinationRectangle, Rectangle? sourceRectangle, Color color, float rotation, Vector2 origin, SpriteEffects effects, float layerDepth)
        {
            var s = sourceRectangle.HasValue ? sourceRectangle.Value : texture.Bounds;
            if (s.Width == 0 || s.Height == 0) return;
            Push(texture, destinationRectangle.X, destinationRectangle.Y, s.X, s.Y, s.Width, s.Height, origin.X, origin.Y, (float)destinationRectangle.Width / s.Width, (float)destinationRectangle.Height / s.Height, color, rotation, effects, layerDepth);
        }
        public void Draw(Texture2D texture, Rectangle destinationRectangle, Rectangle? sourceRectangle, Color color) => Draw(texture, destinationRectangle, sourceRectangle, color, 0f, Vector2.Zero, SpriteEffects.None, 0f);
        public void Draw(Texture2D texture, Rectangle destinationRectangle, Color color) => Draw(texture, destinationRectangle, null, color, 0f, Vector2.Zero, SpriteEffects.None, 0f);
        public void DrawString(SpriteFont font, string text, Vector2 position, Color color) => DrawString(font, text, position, color, 0f, Vector2.Zero, 1f, SpriteEffects.None, 0f);
        public void DrawString(SpriteFont font, StringBuilder text, Vector2 position, Color color) => DrawString(font, text.ToString(), position, color, 0f, Vector2.Zero, 1f, SpriteEffects.None, 0f);
        public void DrawString(SpriteFont font, StringBuilder text, Vector2 position, Color color, float rotation, Vector2 origin, float scale, SpriteEffects effects, float layerDepth) => DrawString(font, text.ToString(), position, color, rotation, origin, scale, effects, layerDepth);
        public void DrawString(SpriteFont font, string text, Vector2 position, Color color, float rotation, Vector2 origin, float scale, SpriteEffects effects, float layerDepth)
        {
            if (effects != SpriteEffects.None) throw new NotSupportedException("Texto espejado sin soporte.");
            float x = 0f, y = 0f; bool first = true;
            for (int i = 0; i < text.Length; i++)
            {
                char c = text[i];
                if (c == '\r') continue;
                if (c == '\n') { x = 0f; y += font.LineSpacing; first = true; continue; }
                int g = font.Find(c); var k = font.kerning[g]; var crop = font.cropping[g]; var r = font.glyphs[g];
                if (first) { x = k.X > 0f ? k.X : 0f; first = false; } else x += font.Spacing + k.X;
                // Mover el origen deja que el giro y la escala se apliquen a toda la linea.
                if (r.Width > 0 && r.Height > 0) Push(font.texture, position.X, position.Y, r.X, r.Y, r.Width, r.Height, origin.X - x - crop.X, origin.Y - y - crop.Y, scale, scale, color, rotation, effects, layerDepth);
                x += k.Y + k.Z;
            }
        }
    }
}
