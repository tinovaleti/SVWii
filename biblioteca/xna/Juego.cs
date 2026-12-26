using System;
using System.Collections.Generic;
using System.IO;
using Microsoft.Xna.Framework.Content;
using Microsoft.Xna.Framework.Graphics;
using Microsoft.Xna.Framework.Input;
using Microsoft.Xna.Framework.Wii;
using Bot = Microsoft.Xna.Framework.Input.Buttons;
namespace Microsoft.Xna.Framework
{
    public enum PlayerIndex { One, Two, Three, Four }
    public class GameTime
    {
        public GameTime() { }
        public GameTime(TimeSpan total, TimeSpan elapsed) { TotalGameTime = total; ElapsedGameTime = elapsed; }
        public GameTime(TimeSpan total, TimeSpan elapsed, bool slow) { TotalGameTime = total; ElapsedGameTime = elapsed; IsRunningSlowly = slow; }
        public TimeSpan TotalGameTime { get; set; }
        public TimeSpan ElapsedGameTime { get; set; }
        public bool IsRunningSlowly { get; set; }
    }
    public interface IGameComponent { void Initialize(); }
    public interface IUpdateable { bool Enabled { get; } int UpdateOrder { get; } void Update(GameTime gameTime); }
    public interface IDrawable { bool Visible { get; } int DrawOrder { get; } void Draw(GameTime gameTime); }
    public class GameComponent : IGameComponent, IUpdateable, IDisposable
    {
        public GameComponent(Game game) { Game = game; }
        public Game Game { get; }
        public bool Enabled { get; set; } = true;
        public int UpdateOrder { get; set; }
        public virtual void Initialize() { }
        public virtual void Update(GameTime gameTime) { }
        protected virtual void Dispose(bool disposing) { }
        public void Dispose() => Dispose(true);
    }
    public class DrawableGameComponent : GameComponent, IDrawable
    {
        public DrawableGameComponent(Game game) : base(game) { }
        public GraphicsDevice GraphicsDevice => Game.GraphicsDevice;
        public bool Visible { get; set; } = true;
        public int DrawOrder { get; set; }
        public override void Initialize() => LoadContent();
        protected virtual void LoadContent() { }
        protected virtual void UnloadContent() { }
        public virtual void Draw(GameTime gameTime) { }
    }
    public sealed class GameComponentCollection : System.Collections.ObjectModel.Collection<IGameComponent> { }
    public class GameServiceContainer : IServiceProvider
    {
        private readonly Dictionary<Type, object> services = new Dictionary<Type, object>();
        public void AddService(Type type, object provider) => services[type] = provider;
        public void AddService<T>(T provider) => services[typeof(T)] = provider;
        public object GetService(Type type) => services.TryGetValue(type, out var found) ? found : null;
        public T GetService<T>() where T : class => (T)GetService(typeof(T));
        public void RemoveService(Type type) => services.Remove(type);
    }
    public interface IGraphicsDeviceService { GraphicsDevice GraphicsDevice { get; } }
    public class GraphicsDeviceInformation { public PresentationParameters PresentationParameters { get; set; } }
    public class PreparingDeviceSettingsEventArgs : EventArgs
    {
        public PreparingDeviceSettingsEventArgs(GraphicsDeviceInformation information) { GraphicsDeviceInformation = information; }
        public GraphicsDeviceInformation GraphicsDeviceInformation { get; }
    }
    public class GraphicsDeviceManager : IGraphicsDeviceService, IDisposable
    {
        private readonly Game game; private GraphicsDevice device;
        public GraphicsDeviceManager(Game game) { this.game = game; game.manager = this; game.Services.AddService(typeof(IGraphicsDeviceService), this); }
        public event EventHandler<PreparingDeviceSettingsEventArgs> PreparingDeviceSettings;
        public GraphicsDevice GraphicsDevice => device;
        public int PreferredBackBufferWidth { get; set; } = 1280;
        public int PreferredBackBufferHeight { get; set; } = 720;
        public bool IsFullScreen { get; set; } = true;
        public bool HardwareModeSwitch { get; set; }
        public bool SynchronizeWithVerticalRetrace { get; set; } = true;
        internal void Create()
        {
            if (device != null) return;
            device = new GraphicsDevice();
            if (PreparingDeviceSettings != null) PreparingDeviceSettings(this, new PreparingDeviceSettingsEventArgs(new GraphicsDeviceInformation { PresentationParameters = device.PresentationParameters }));
            ApplyChanges();
        }
        public void ApplyChanges() { if (device == null) Create(); else device.Resize(PreferredBackBufferWidth, PreferredBackBufferHeight); }
        public void ToggleFullScreen() { IsFullScreen = !IsFullScreen; }
        public void Dispose() { }
    }
    public struct TextInputEventArgs { public readonly char Character; public readonly Keys Key; public TextInputEventArgs(char character, Keys key) { Character = character; Key = key; } }
    public class GameWindow
    {
        private readonly Game game;
        internal GameWindow(Game game) { this.game = game; }
        public event EventHandler<EventArgs> ClientSizeChanged;
        public event EventHandler<TextInputEventArgs> TextInput;
        public bool AllowUserResizing { get; set; }
        public string Title { get; set; }
        public IntPtr Handle => default;
        public Rectangle ClientBounds { get { var d = game.GraphicsDevice; return d == null ? new Rectangle(0, 0, 1280, 720) : d.PresentationParameters.Bounds; } }
        public int GetDisplayIndex() => 0;
        public Rectangle GetDisplayBounds(int index) => new Rectangle(0, 0, 1280, 720);
        public bool CenterOnDisplay(int index) => true;
    }
    public class Game : IDisposable
    {
        internal GraphicsDeviceManager manager; private bool running, started;
        private ContentManager content; private TimeSpan total;
        public Game() { Services = new GameServiceContainer(); Components = new GameComponentCollection(); Window = new GameWindow(this); content = new ContentManager(Services, ""); }
        public GameServiceContainer Services { get; }
        public GameComponentCollection Components { get; }
        public GameWindow Window { get; }
        public ContentManager Content { get => content; set => content = value; }
        public GraphicsDevice GraphicsDevice => manager?.GraphicsDevice;
        public bool IsActive => true;
        public bool IsMouseVisible { get; set; }
        public bool IsFixedTimeStep { get; set; } = true;
        public TimeSpan TargetElapsedTime { get; set; } = new TimeSpan(166667L);
        public TimeSpan InactiveSleepTime { get; set; }
        public event EventHandler<EventArgs> Exiting;
        public event EventHandler<EventArgs> Disposed;
        protected virtual void Initialize() { for (int i = 0; i < Components.Count; i++) Components[i].Initialize(); LoadContent(); }
        protected virtual void LoadContent() { }
        protected virtual void UnloadContent() { }
        protected virtual void Update(GameTime gameTime) { for (int i = 0; i < Components.Count; i++) if (Components[i] is IUpdateable u && u.Enabled) u.Update(gameTime); }
        protected virtual void Draw(GameTime gameTime) { for (int i = 0; i < Components.Count; i++) if (Components[i] is IDrawable d && d.Visible) d.Draw(gameTime); }
        protected virtual bool BeginDraw() => true;
        protected virtual void EndDraw() => GraphicsDevice.Present();
        protected virtual void OnExiting(object sender, EventArgs args) { if (Exiting != null) Exiting(sender, args); }
        protected virtual void Dispose(bool disposing) { }
        public void Dispose() => Dispose(true);
        public void Exit() { running = false; }
        /// <summary>Un Update y un Draw por cuadro. Si un cuadro tarda de mas, hace hasta tres Update para no frenar el juego.</summary>
        public void Run()
        {
            if (!started) { started = true; if (manager != null) manager.Create(); Initialize(); }
            running = true; long last = Clock(); long owed = 0;
            while (running)
            {
                GamePad.Poll();
                long now = Clock(); long passed = now - last; last = now;
                if (passed > 1000000L) passed = 1000000L;
                if (IsFixedTimeStep)
                {
                    long step = TargetElapsedTime.Ticks; owed += passed; int updates = (int)((owed + step / 4) / step);
                    if (updates < 1) updates = 1; if (updates > 3) { updates = 3; owed = 0; } else { owed -= updates * step; if (owed < 0) owed = 0; }
                    for (int i = 0; i < updates && running; i++) { total += TargetElapsedTime; Update(new GameTime(total, TargetElapsedTime, updates > 1)); }
                }
                else { var elapsed = new TimeSpan(passed); total += elapsed; Update(new GameTime(total, elapsed, false)); }
                if (running && BeginDraw()) { Draw(new GameTime(total, TargetElapsedTime, false)); EndDraw(); }
            }
            OnExiting(this, EventArgs.Empty); UnloadContent();
        }
        private static long Clock() => Dolphin.Timing.Clock.Timestamp * 10L;
    }
    public static class TitleContainer { internal static string Location => ""; public static Stream OpenStream(string name) => new FileStream(name, FileMode.Open); }
}
namespace Microsoft.Xna.Framework.Input
{
    public enum ButtonState { Released, Pressed }
    [Flags] public enum Buttons { DPadUp = 1, DPadDown = 2, DPadLeft = 4, DPadRight = 8, Start = 16, Back = 32, LeftStick = 64, RightStick = 128, LeftShoulder = 256, RightShoulder = 512, BigButton = 2048, A = 4096, B = 8192, X = 16384, Y = 32768, LeftThumbstickLeft = 2097152, RightTrigger = 4194304, LeftTrigger = 8388608, RightThumbstickUp = 16777216, RightThumbstickDown = 33554432, RightThumbstickRight = 67108864, RightThumbstickLeft = 134217728, LeftThumbstickUp = 268435456, LeftThumbstickDown = 536870912, LeftThumbstickRight = 1073741824 }
    /// <summary>Los valores son los codigos de tecla virtual de Windows, como en XNA.</summary>
    public enum Keys
    {
        None = 0, Back = 8, Tab = 9, Enter = 13, Pause = 19, CapsLock = 20, Escape = 27, Space = 32, PageUp = 33, PageDown = 34, End = 35, Home = 36, Left = 37, Up = 38, Right = 39, Down = 40, PrintScreen = 44, Insert = 45, Delete = 46,
        D0 = 48, D1, D2, D3, D4, D5, D6, D7, D8, D9, A = 65, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, LeftWindows, RightWindows, Apps,
        NumPad0 = 96, NumPad1, NumPad2, NumPad3, NumPad4, NumPad5, NumPad6, NumPad7, NumPad8, NumPad9, Multiply, Add, Separator, Subtract, Decimal, Divide, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
        NumLock = 144, Scroll = 145, LeftShift = 160, RightShift, LeftControl, RightControl, LeftAlt, RightAlt, OemSemicolon = 186, OemPlus, OemComma, OemMinus, OemPeriod, OemQuestion, OemTilde, OemOpenBrackets = 219, OemPipe, OemCloseBrackets, OemQuotes, Oem8, OemBackslash = 226
    }
    public struct GamePadButtons
    {
        internal readonly Buttons bits;
        public GamePadButtons(Buttons buttons) { bits = buttons; }
        private ButtonState Of(Buttons b) => (bits & b) != 0 ? ButtonState.Pressed : ButtonState.Released;
        public ButtonState A => Of(Buttons.A);
        public ButtonState B => Of(Buttons.B);
        public ButtonState X => Of(Buttons.X);
        public ButtonState Y => Of(Buttons.Y);
        public ButtonState Start => Of(Buttons.Start);
        public ButtonState Back => Of(Buttons.Back);
        public ButtonState LeftShoulder => Of(Buttons.LeftShoulder);
        public ButtonState RightShoulder => Of(Buttons.RightShoulder);
        public ButtonState LeftStick => Of(Buttons.LeftStick);
        public ButtonState RightStick => Of(Buttons.RightStick);
    }
    public struct GamePadDPad
    {
        private readonly Buttons bits;
        internal GamePadDPad(Buttons buttons) { bits = buttons; }
        private ButtonState Of(Buttons b) => (bits & b) != 0 ? ButtonState.Pressed : ButtonState.Released;
        public ButtonState Up => Of(Buttons.DPadUp);
        public ButtonState Down => Of(Buttons.DPadDown);
        public ButtonState Left => Of(Buttons.DPadLeft);
        public ButtonState Right => Of(Buttons.DPadRight);
    }
    public struct GamePadThumbSticks { public GamePadThumbSticks(Vector2 left, Vector2 right) { Left = left; Right = right; } public Vector2 Left { get; } public Vector2 Right { get; } }
    public struct GamePadTriggers { public GamePadTriggers(float left, float right) { Left = left; Right = right; } public float Left { get; } public float Right { get; } }
    public struct GamePadState
    {
        private readonly Buttons bits; private readonly GamePadThumbSticks sticks; private readonly GamePadTriggers triggers; private readonly bool connected;
        internal GamePadState(bool connected, Buttons buttons, Vector2 left, Vector2 right, float leftTrigger, float rightTrigger)
        {
            this.connected = connected; sticks = new GamePadThumbSticks(left, right); triggers = new GamePadTriggers(leftTrigger, rightTrigger);
            var b = buttons;
            if (leftTrigger > .12f) b |= Bot.LeftTrigger;
            if (rightTrigger > .12f) b |= Bot.RightTrigger;
            if (left.X < -.24f) b |= Bot.LeftThumbstickLeft; else if (left.X > .24f) b |= Bot.LeftThumbstickRight;
            if (left.Y < -.24f) b |= Bot.LeftThumbstickDown; else if (left.Y > .24f) b |= Bot.LeftThumbstickUp;
            if (right.X < -.27f) b |= Bot.RightThumbstickLeft; else if (right.X > .27f) b |= Bot.RightThumbstickRight;
            if (right.Y < -.27f) b |= Bot.RightThumbstickDown; else if (right.Y > .27f) b |= Bot.RightThumbstickUp;
            bits = b;
        }
        public bool IsConnected => connected;
        public GamePadButtons Buttons => new GamePadButtons(bits);
        public GamePadDPad DPad => new GamePadDPad(bits);
        public GamePadThumbSticks ThumbSticks => sticks;
        public GamePadTriggers Triggers => triggers;
        public bool IsButtonDown(Buttons button) => (bits & button) == button;
        public bool IsButtonUp(Buttons button) => (bits & button) != button;
    }
    public static class GamePad
    {
        private static readonly GamePadState[] states = new GamePadState[4];
        private static readonly float[] axes = new float[6];
        internal static void Poll()
        {
            for (int i = 0; i < 4; i++)
            {
                int raw = Native.XnaPad(i, axes);
                states[i] = new GamePadState(raw >= 0, raw >= 0 ? (Buttons)raw : 0, new Vector2(axes[0], axes[1]), new Vector2(axes[2], axes[3]), axes[4], axes[5]);
            }
        }
        public static GamePadState GetState(PlayerIndex index) => states[(int)index];
        public static bool SetVibration(PlayerIndex index, float left, float right) => false;
    }
    public struct KeyboardState
    {
        private readonly Keys[] pressed;
        public KeyboardState(params Keys[] keys) { pressed = keys; }
        public Keys[] GetPressedKeys() => pressed ?? new Keys[0];
        public bool IsKeyDown(Keys key) { if (pressed != null) for (int i = 0; i < pressed.Length; i++) if (pressed[i] == key) return true; return false; }
        public bool IsKeyUp(Keys key) => !IsKeyDown(key);
    }
    public static class Keyboard { public static KeyboardState GetState() => default; }
    public struct MouseState
    {
        public MouseState(int x, int y, int wheel, ButtonState left, ButtonState middle, ButtonState right, ButtonState x1, ButtonState x2) { X = x; Y = y; ScrollWheelValue = wheel; LeftButton = left; MiddleButton = middle; RightButton = right; XButton1 = x1; XButton2 = x2; }
        public int X { get; }
        public int Y { get; }
        public int ScrollWheelValue { get; }
        public ButtonState LeftButton { get; }
        public ButtonState MiddleButton { get; }
        public ButtonState RightButton { get; }
        public ButtonState XButton1 { get; }
        public ButtonState XButton2 { get; }
        public Point Position => new Point(X, Y);
    }
    /// <summary>El puntero del Wiimote hace de raton: A es el boton izquierdo y B el derecho.</summary>
    public static class Mouse
    {
        private static int x, y; private static readonly float[] pointer = new float[2];
        public static MouseState GetState()
        {
            int held = Native.XnaPointer(pointer);
            if ((held & 1) != 0) { x = (int)pointer[0]; y = (int)pointer[1]; }
            return new MouseState(x, y, 0, (held & 2) != 0 ? ButtonState.Pressed : ButtonState.Released, ButtonState.Released, (held & 4) != 0 ? ButtonState.Pressed : ButtonState.Released, ButtonState.Released, ButtonState.Released);
        }
        public static void SetPosition(int newX, int newY) { x = newX; y = newY; }
    }
}
namespace Microsoft.Xna.Framework.Content
{
    public class ContentLoadException : Exception { public ContentLoadException() { } public ContentLoadException(string message) : base(message) { } public ContentLoadException(string message, Exception inner) : base(message, inner) { } }
    public class ContentSerializerAttribute : Attribute { public bool Optional { get; set; } public string ElementName { get; set; } public bool SharedResource { get; set; } }
    public class ContentSerializerIgnoreAttribute : Attribute { }
    /// <summary>Medidas de una fuente, en el orden del archivo. El conversor saca la imagen a un .wtx aparte.</summary>
    internal class FontData { public List<Rectangle> Glyphs, Cropping; public List<char> Characters; public int LineSpacing; public float Spacing; public List<Vector3> Kerning; public char? Default; }
    public class ContentReader : BinaryReader { internal ContentReader(Stream input, string name) : base(input) { AssetName = name; } public string AssetName { get; } }
    public abstract class ContentTypeReader { protected internal abstract object Read(ContentReader input, object existing); }
    public abstract class ContentTypeReader<T> : ContentTypeReader { protected internal override object Read(ContentReader input, object existing) => Read(input, existing == null ? default : (T)existing); protected internal abstract T Read(ContentReader input, T existing); }
    /// <summary>Lee las imagenes ya convertidas a .wtx. Falta el conversor de datos, mapas y fuentes.</summary>
    public class ContentManager : IDisposable
    {
        protected readonly Dictionary<string, object> loaded = new Dictionary<string, object>();
        public ContentManager(IServiceProvider serviceProvider, string rootDirectory) { ServiceProvider = serviceProvider; RootDirectory = rootDirectory; }
        public IServiceProvider ServiceProvider { get; }
        public string RootDirectory { get; set; }
        public virtual T Load<T>(string assetName)
        {
            if (loaded.TryGetValue(assetName, out object found)) return (T)found;
            var made = ReadAsset<T>(assetName, null); loaded[assetName] = made; return made;
        }
        protected virtual T ReadAsset<T>(string assetName, Action<IDisposable> record) 
        {
            if (typeof(T) == typeof(Texture2D) && ServiceProvider.GetService(typeof(IGraphicsDeviceService)) is IGraphicsDeviceService service && (Texture2D.Open(service.GraphicsDevice, Path.Combine(RootDirectory, assetName)) ?? Texture2D.Open(service.GraphicsDevice, assetName)) is Texture2D image) return (T)(object)image;
            string path = Path.Combine(RootDirectory, assetName) + ".xnb";
            if (!Dolphin.Runtime.ContentFiles.Exists(path)) throw new ContentLoadException("Falta convertir: " + assetName);
            if (typeof(T) == typeof(SpriteFont))
            {
                var f = (FontData)Dolphin.Runtime.ContentPlans.Read<FontData>(path);
                var atlas = ServiceProvider.GetService(typeof(IGraphicsDeviceService)) is IGraphicsDeviceService g ? Texture2D.Open(g.GraphicsDevice, Path.Combine(RootDirectory, assetName)) : null;
                return (T)(object)new SpriteFont(atlas, f.Glyphs, f.Cropping, f.Characters, f.LineSpacing, f.Spacing, f.Kerning, f.Default);
            }
            if (typeof(T) == typeof(Effect)) return (T)(object)new Effect();
            if (Dolphin.Runtime.ContentPlans.IsCustom<T>()) return (T)Dolphin.Runtime.ContentPlans.Run<T>(new ContentReader(new MemoryStream(Dolphin.Runtime.ContentFiles.Data(path)), assetName));
            return (T)Dolphin.Runtime.ContentPlans.Read<T>(path);
        }
        protected virtual Stream OpenStream(string assetName) => TitleContainer.OpenStream(Path.Combine(RootDirectory, assetName) + ".xnb");
        public virtual void Unload() { foreach (var item in loaded.Values) if (item is IDisposable d) d.Dispose(); loaded.Clear(); }
        protected virtual void Dispose(bool disposing) { if (disposing) Unload(); }
        public void Dispose() => Dispose(true);
    }
}
