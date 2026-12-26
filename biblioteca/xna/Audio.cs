// Sonido compatible con las llamadas de XNA que usa el port. Codigo propio; el trabajo lo hace xna_audio.c.
using System;
using System.Collections.Generic;
using System.IO;
using Microsoft.Xna.Framework;
using Microsoft.Xna.Framework.Wii;
namespace Microsoft.Xna.Framework.Wii
{
    internal static class NativeSound
    {
        internal const int Start = 0, Pause = 1, Resume = 2, Stop = 3, Cut = 4, Volume = 5, Pitch = 6, Category = 7;
        internal static int XnaSoundCue(string name) => throw new PlatformNotSupportedException();
        internal static int XnaSoundCategory(string name) => throw new PlatformNotSupportedException();
        internal static int XnaSoundOpen(int cue) => throw new PlatformNotSupportedException();
        internal static void XnaSoundSet(int handle, string name, float value) => throw new PlatformNotSupportedException();
        internal static void XnaSoundControl(int handle, int op, float value) => throw new PlatformNotSupportedException();
        internal static int XnaSoundState(int handle) => throw new PlatformNotSupportedException();
        internal static int XnaSoundStat(int which) => throw new PlatformNotSupportedException();
    }
    public static class EstadoSonido { public static int Leer(int which) => NativeSound.XnaSoundStat(which); }
}
namespace Microsoft.Xna.Framework.Audio
{
    public enum AudioStopOptions { AsAuthored, Immediate }
    public class NoAudioHardwareException : Exception { public NoAudioHardwareException() { } public NoAudioHardwareException(string message) : base(message) { } }
    public class AudioListener { public Vector3 Position { get; set; } }
    public class AudioEmitter { public Vector3 Position { get; set; } }
    public sealed class AudioCategory
    {
        private readonly int number;                       // 0: ninguna
        internal AudioCategory(int index) { number = index + 1; }
        public void SetVolume(float volume) { if (number > 0) NativeSound.XnaSoundControl(number - 1, NativeSound.Category, volume); }
    }
    public class ReverbSettings { private readonly float[] values = new float[32]; public float this[int index] { get => values[index]; set => values[index] = value; } }
    public class AudioEngine : IDisposable
    {
        private readonly ReverbSettings reverb = new ReverbSettings();
        public AudioEngine(string file) { }
        public bool IsDisposed { get; private set; }
        public AudioCategory GetCategory(string name) => new AudioCategory(NativeSound.XnaSoundCategory(name));
        public int GetCategoryIndex(string name) => NativeSound.XnaSoundCategory(name);
        public ReverbSettings GetReverbSettings() => reverb;
        public void Update() { }
        public void Dispose() { IsDisposed = true; }
    }
    public class WaveBank : IDisposable { public WaveBank(AudioEngine engine, string file) { } public void Dispose() { } }
    public class SoundEffect : IDisposable { public static SoundEffect FromStream(Stream stream) => new SoundEffect(); public static SoundEffect FromStream(Stream stream, bool vorbis) => new SoundEffect(); public void Dispose() { } }
    public class OggStreamSoundEffect : SoundEffect { public OggStreamSoundEffect(string file) { } }
    public class CueDefinition
    {
        public string name; public Action OnModified;
        public CueDefinition() { }
        // Reemplazar un sonido desde un archivo suelto lo usan los mods: en Wii queda el sonido original.
        public void SetSound(SoundEffect[] effects, int category, bool loop, bool reverb) { if (OnModified != null) OnModified(); }
    }
    public class Cue : IDisposable
    {
        private readonly int cue; private int handle; private float volume = 1f, pitch;
        private string[] names; private float[] values; private int count;      // pocas variables por sonido
        internal Cue(string name, int number) { Name = name; cue = number; }
        public string Name { get; }
        private int State => handle == 0 ? 0 : NativeSound.XnaSoundState(handle);
        public bool IsPlaying => State != 0;
        public bool IsPaused => State == 3;
        public bool IsStopped => State == 0;
        public bool IsStopping => false;
        public bool IsPitchBeingControlledByRPC => cue >= 0 && (cue & 0x10000) != 0;
        public float Pitch { get => pitch; set { pitch = value; if (handle != 0) NativeSound.XnaSoundControl(handle, NativeSound.Pitch, value); } }
        public float Volume { get => volume; set { volume = value; if (handle != 0) NativeSound.XnaSoundControl(handle, NativeSound.Volume, value); } }
        public void Play()
        {
            if (cue < 0) return;
            if (handle != 0) NativeSound.XnaSoundControl(handle, NativeSound.Cut, 0f);
            handle = NativeSound.XnaSoundOpen(cue);
            if (handle == 0) return;
            for (int i = 0; i < count; i++) NativeSound.XnaSoundSet(handle, names[i], values[i]);
            NativeSound.XnaSoundControl(handle, NativeSound.Volume, volume);
            NativeSound.XnaSoundControl(handle, NativeSound.Pitch, pitch);
            NativeSound.XnaSoundControl(handle, NativeSound.Start, 0f);
        }
        public void Pause() { if (handle != 0) NativeSound.XnaSoundControl(handle, NativeSound.Pause, 0f); }
        public void Resume() { if (handle != 0) NativeSound.XnaSoundControl(handle, NativeSound.Resume, 0f); }
        public void Stop(AudioStopOptions options) { if (handle != 0) NativeSound.XnaSoundControl(handle, options == AudioStopOptions.Immediate ? NativeSound.Cut : NativeSound.Stop, 0f); handle = 0; }
        private int Find(string name) { for (int i = 0; i < count; i++) if (names[i] == name) return i; return -1; }
        public float GetVariable(string name) { int i = Find(name); return i < 0 ? 0f : values[i]; }
        public void SetVariable(string name, float value)
        {
            int i = Find(name);
            if (i < 0)
            {
                if (names == null) { names = new string[2]; values = new float[2]; }
                else if (count == names.Length) { var n = new string[count * 2]; var v = new float[count * 2]; for (int k = 0; k < count; k++) { n[k] = names[k]; v[k] = values[k]; } names = n; values = v; }
                i = count++; names[i] = name;
            }
            values[i] = value;
            if (handle != 0) NativeSound.XnaSoundSet(handle, name, value);
        }
        public void Dispose() { Stop(AudioStopOptions.Immediate); }
    }
    public class SoundBank : IDisposable
    {
        private readonly Dictionary<string, CueDefinition> cues = new Dictionary<string, CueDefinition>();
        public SoundBank(AudioEngine engine, string file) { }
        public bool IsDisposed { get; private set; }
        public bool IsInUse => false;
        // Sin los archivos de sonido en la SD el juego sigue igual, en silencio.
        public bool Exists(string name) => NativeSound.XnaSoundCue(name) >= 0 || cues.ContainsKey(name) || NativeSound.XnaSoundCategory("Default") < 0;
        public CueDefinition GetCueDefinition(string name) { if (!cues.TryGetValue(name, out var found)) { found = new CueDefinition { name = name }; cues[name] = found; } return found; }
        public void AddCue(CueDefinition cue) => cues[cue.name] = cue;
        public Cue GetCue(string name) => new Cue(name, NativeSound.XnaSoundCue(name));
        public void PlayCue(string name) => GetCue(name).Play();
        public void PlayCue(string name, AudioListener listener, AudioEmitter emitter) => PlayCue(name);
        public void Dispose() { IsDisposed = true; }
    }
}
