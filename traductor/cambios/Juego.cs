// Reemplazos propios para la consola. Nada de aca viene del programa original: solo se lo nombra.
using System; using System.IO; using System.Collections.Generic; using Cambios; using Microsoft.Xna.Framework;
// Cada objeto trae un diccionario para datos agregados, casi siempre vacio, con cuatro colecciones adentro.
[Vago("Netcode.NetDictionary`5", "dict")] [Vago("Netcode.NetDictionary`5", "dictReassigns")] [Vago("Netcode.NetDictionary`5", "outgoingChanges")] [Vago("Netcode.NetDictionary`5", "incomingChanges")]
[Vago("xTile.Tiles.TileIndexPropertyCollection", "m_indexKeys")]
static class Tardan { }
static class Juego
{
    // La biblioteca de copias arma codigo en el momento, cosa que aca no se puede: se copia con el recorrido propio.
    [En("Force.DeepCloner.DeepClonerExtensions", "DeepClone")] static T Copiar<T>(T o) { if (o == null) return o; return (T)Clonar(new object[] { o })[0]; }
    [De("Dolphin.Runtime.NativeRuntime", "PlayerClone")] static extern object[] Clonar(object[] lista);
    // No hay tienda ni servicio en linea que iniciar.
    [En("StardewValley.SDKs.Steam.SteamHelper", "Initialize")] static void SinTienda(object yo) { }

    // La consola necesita saber que hay en pantalla: si se apunta con el control, quien juega, si vibra y si juega uno solo.
    [En("StardewValley.Game1", "Update")] static void Vuelta(object yo, GameTime t)
    {
        try { SeguirVuelta(yo, t); } finally { Olvidar(); }
        object escena = Escena(), juego = Minijuego();
        bool apunta = Menu() != null || (juego != null ? juego.GetType().Name == "Intro" : escena != null && !Controla(escena));
        Avisar(apunta ? 1 : 0, Quien(), Vibra() && Fuerza() > .1f ? 1 : 0, Modo() == 0 ? 1 : 0);
    }
    [Antes("StardewValley.Game1", "Update")] static extern void SeguirVuelta(object yo, GameTime t);
    [De("Dolphin.Runtime.NativeRuntime", "HostState")] static extern void Avisar(int apunta, int quien, int vibra, int solo);
    [De("StardewValley.Game1", "get_activeClickableMenu")] static extern object Menu(); [De("StardewValley.Game1", "get_currentMinigame")] static extern object Minijuego();
    [De("StardewValley.Game1", "get_CurrentEvent")] static extern object Escena(); [De("StardewValley.Event", "get_playerControlSequence")] static extern bool Controla(object escena);
    [De("StardewValley.Game1", "get_playerOneIndex")] static extern int Quien(); [Campo("StardewValley.Game1", "multiplayerMode")] static extern ref byte Modo();
    [Campo("StardewValley.Rumble", "isRumbling")] static extern ref bool Vibra(); [Campo("StardewValley.Rumble", "rumbleStrength")] static extern ref float Fuerza();

    // No hay teclado: al elegir un cuadro de texto se abre siempre el teclado en pantalla. El juego solo lo abre si cree que se usa un mando, y apretar A
    // apuntando es para el un clic de mouse: apaga el modo mando y mueve el cursor "con el mouse". Las dos cosas se corrigen mientras mira el cuadro.
    // Si el cuadro ya estaba elegido, el juego no vuelve a abrirlo: se abre de nuevo al apretar encima.
    [En("StardewValley.Menus.TextBox", "Update")] static void Cuadro(object yo)
    {
        object o = Opciones(); bool antes = Apuntador(), mando = Mando(o), estaba = Elegido_(yo); Apuntador() = false; Mando(o) = true;
        try { SeguirCuadro(yo); if (estaba && Elegido_(yo) && Teclado() == null) Abrir(yo); } finally { Apuntador() = antes; Mando(o) = mando; }
    }
    [Antes("StardewValley.Menus.TextBox", "Update")] static extern void SeguirCuadro(object yo);
    [Campo("StardewValley.Game1", "lastCursorMotionWasMouse")] static extern ref bool Apuntador();
    [De("StardewValley.Game1", "get_options")] static extern object Opciones(); [Campo("StardewValley.Options", "gamepadControls")] static extern ref bool Mando(object o);
    [De("StardewValley.Menus.TextBox", "get_Selected")] static extern bool Elegido_(object yo); [De("StardewValley.Game1", "get_textEntry")] static extern object Teclado(); [De("StardewValley.Game1", "showTextEntry")] static extern void Abrir(object cuadro);

    // El menu del titulo empieza en Cargar si hay alguna partida guardada, y si no en Nueva.
    [En("StardewValley.Menus.TitleMenu", "snapToDefaultClickableComponent")] static void Elegido(object yo)
    {
        object datos = Preferencias(yo); if (datos != null) Veces(datos) = HayPartidas() ? 1 : 0;
        SeguirElegido(yo);
    }
    static bool HayPartidas()
    {
        const string raiz = "sd:/svwii/StardewValley/Saves"; if (!Directory.Exists(raiz)) return false;
        foreach (string c in Directory.GetDirectories(raiz)) if (File.Exists(raiz + "/" + Path.GetFileName(c) + "/SaveGameInfo")) return true;
        return false;
    }
    [Antes("StardewValley.Menus.TitleMenu", "snapToDefaultClickableComponent")] static extern void SeguirElegido(object yo);
    [Campo("StardewValley.Menus.TitleMenu", "startupPreferences")] static extern ref object Preferencias(object yo); [Campo("StardewValley.StartupPreferences", "timesPlayed")] static extern ref int Veces(object yo);

    // Salir vuelve al menu de la consola.
    [En("StardewValley.Menus.TitleMenu", "performButtonAction")] static void Boton(object yo, string cual) { if (cual == "Exit") Environment.Exit(0); else SeguirBoton(yo, cual); }
    [Antes("StardewValley.Menus.TitleMenu", "performButtonAction")] static extern void SeguirBoton(object yo, string cual);

    // De noche se calcula el camino de cada personaje: casi toda la espera de la manana. Las mismas casillas se miran una y otra vez, y
    // varios personajes cruzan los lugares por el mismo tramo. Mientras dura un cuadro se anota, por lugar, lo que dio cada casilla y cada
    // camino terminado. Se tira todo si cambia un mapa o un lugar pasa de dia, y siempre al terminar el cuadro.
    sealed class Plano { public object lugar, mapa; public readonly byte[][] trozos = new byte[256][]; }
    sealed class Tramo { public Plano plano; public Point de, a; public int tope; public Point[] pasos; }
    const int Tramos = 512; static readonly Plano[] planos = new Plano[96]; static int nplanos; static Plano plano; static readonly Tramo[] tramos = new Tramo[Tramos]; static bool anotado;
    internal static int Casillas, Repetidas, Caminos, Iguales, Malas;
    static void Olvidar() { if (!anotado) return; anotado = false; Array.Clear(planos, 0, nplanos); nplanos = 0; plano = null; Array.Clear(tramos, 0, Tramos); }
    static Plano PlanoDe(object lugar)
    {
        object mapa = Mapa(lugar); Plano p;
        for (int i = 0; i < nplanos; i++) if (planos[i].lugar == lugar) { p = planos[i]; if (p.mapa == mapa) return p; Olvidar(); break; }
        if (nplanos == planos.Length) Olvidar();
        anotado = true; p = new Plano(); p.lugar = lugar; p.mapa = mapa; planos[nplanos++] = p; return p;
    }
    [En("StardewValley.Pathfinding.PathFindController", "findPathForNPCSchedules")] static Stack<Point> Camino(Point de, Point a, object lugar, int tope, object quien)
    {
        if (lugar == null || Mapa(lugar) == null) return SeguirCamino(de, a, lugar, tope, quien);
        Plano antes = plano, p = PlanoDe(lugar); plano = p;
        try
        {
            int i = (de.X * 31 + de.Y * 1021 + a.X * 4099 + a.Y * 16411 + tope) & (Tramos - 1); Tramo t = tramos[i]; Caminos++;
            if (t != null && t.plano == p && t.de.X == de.X && t.de.Y == de.Y && t.a.X == a.X && t.a.Y == a.Y && t.tope == tope)
            {
                Iguales++; if (Revisar) Comparar(t.pasos, SeguirCamino(de, a, lugar, tope, quien)); if (t.pasos == null) return null;
                var copia = new Stack<Point>(t.pasos.Length); for (int k = t.pasos.Length - 1; k >= 0; k--) copia.Push(t.pasos[k]); return copia;
            }
            var c = SeguirCamino(de, a, lugar, tope, quien);
            if (anotado && plano == p) { t = new Tramo(); t.plano = p; t.de = de; t.a = a; t.tope = tope; t.pasos = c == null ? null : c.ToArray(); tramos[i] = t; }
            return c;
        }
        finally { plano = anotado ? antes : null; }
    }
    static void Comparar(Point[] uno, Stack<Point> otro)
    {
        Point[] dos = otro == null ? null : otro.ToArray(); bool bien = (uno == null) == (dos == null) && (uno == null || uno.Length == dos.Length);
        for (int k = 0; bien && uno != null && k < uno.Length; k++) bien = uno[k].X == dos[k].X && uno[k].Y == dos[k].Y; if (!bien) Malas++;
    }
    [Antes("StardewValley.Pathfinding.PathFindController", "findPathForNPCSchedules")] static extern Stack<Point> SeguirCamino(Point de, Point a, object lugar, int tope, object quien);
    // Un byte por casilla: 0x80 se sabe si esta tapada, 0x40 lo esta; 0x20 se sabe el gusto del suelo, y abajo ese numero mas 16.
    static byte[] Trozo(object lugar, int x, int y)
    {
        Plano p = plano; if (p == null || p.lugar != lugar || (uint)x > 255 || (uint)y > 255) return null;
        int i = (y & 0xf0) | x >> 4; return p.trozos[i] ?? (p.trozos[i] = new byte[256]);
    }
    [En("StardewValley.Pathfinding.PathFindController", "isPositionImpassableForNPCSchedule")] static bool Tapada(object lugar, int x, int y, object quien)
    {
        byte[] t = Trozo(lugar, x, y); if (t == null) return SeguirTapada(lugar, x, y, quien); int i = (y & 15) << 4 | x & 15, v = t[i]; Casillas++;
        if ((v & 0x80) != 0) { Repetidas++; if (Revisar && SeguirTapada(lugar, x, y, quien) != ((v & 0x40) != 0)) Malas++; return (v & 0x40) != 0; }
        bool si = SeguirTapada(lugar, x, y, quien); t[i] |= (byte)(si ? 0xC0 : 0x80); return si;
    }
    [Antes("StardewValley.Pathfinding.PathFindController", "isPositionImpassableForNPCSchedule")] static extern bool SeguirTapada(object lugar, int x, int y, object quien);
    [En("StardewValley.Pathfinding.PathFindController", "getPreferenceValueForTerrainType")] static int Gusto(object lugar, int x, int y)
    {
        byte[] t = Trozo(lugar, x, y); if (t == null) return SeguirGusto(lugar, x, y); int i = (y & 15) << 4 | x & 15, v = t[i];
        if ((v & 0x20) != 0) { v = (v & 31) - 16; if (Revisar && SeguirGusto(lugar, x, y) != v) Malas++; return v; }
        v = SeguirGusto(lugar, x, y); if (v >= -16 && v < 16) t[i] |= (byte)(0x20 | v + 16); return v;
    }
    [Antes("StardewValley.Pathfinding.PathFindController", "getPreferenceValueForTerrainType")] static extern int SeguirGusto(object lugar, int x, int y);
    [De("StardewValley.GameLocation", "get_Map")] static extern object Mapa(object lugar);
    // Lo que cambia un mapa o un lugar mientras se calculan caminos.
    [En("xTile.Tiles.TileArray", "set_Item")] static void Pone(object yo, int x, int y, object que) { Olvidar(); SeguirPone(yo, x, y, que); } [Antes("xTile.Tiles.TileArray", "set_Item")] static extern void SeguirPone(object yo, int x, int y, object que);
    struct Donde { public int x, y; }
    [En("xTile.Tiles.TileArray", "set_Item")] static void Pone(object yo, Donde d, object que) { Olvidar(); SeguirPone(yo, d, que); } [Antes("xTile.Tiles.TileArray", "set_Item")] static extern void SeguirPone(object yo, Donde d, object que);
    [En("StardewValley.GameLocation", "setTileProperty")] static void Marca(object yo, int x, int y, string capa, string clave, string valor) { Olvidar(); SeguirMarca(yo, x, y, capa, clave, valor); } [Antes("StardewValley.GameLocation", "setTileProperty")] static extern void SeguirMarca(object yo, int x, int y, string capa, string clave, string valor);
    [En("StardewValley.GameLocation", "removeTileProperty")] static void Desmarca(object yo, int x, int y, string capa, string clave) { Olvidar(); SeguirDesmarca(yo, x, y, capa, clave); } [Antes("StardewValley.GameLocation", "removeTileProperty")] static extern void SeguirDesmarca(object yo, int x, int y, string capa, string clave);
    [En("StardewValley.GameLocation", "DayUpdate")] static void Amanece(object yo, int dia) { Olvidar(); try { SeguirAmanece(yo, dia); } finally { Olvidar(); } } [Antes("StardewValley.GameLocation", "DayUpdate")] static extern void SeguirAmanece(object yo, int dia);

    // Guardar arma toda la partida en memoria y la copia dos veces antes de escribirla: en la consola no entra. El XML va directo al archivo.
    [En("StardewValley.Menus.SaveGameMenu", "update")] static void Guardar(object yo, GameTime t) { Directo() = true; try { SeguirGuardar(yo, t); } finally { Directo() = false; } }
    [Antes("StardewValley.Menus.SaveGameMenu", "update")] static extern void SeguirGuardar(object yo, GameTime t);
    [Campo("Dolphin.IO.FileStream", "direct")] static extern ref bool Directo();

    // Al guardar, cada campo suelto se recorre como una lista de un solo dato, que se armaba con dos objetos de Linq por campo. Alcanza con uno.
    sealed class Solo<T> : IEnumerator<T>
    {
        readonly T dato; int paso; public Solo(T d) { dato = d; }
        public T Current { get { return dato; } } object System.Collections.IEnumerator.Current { get { return dato; } }
        public bool MoveNext() { return paso++ == 0; } public void Reset() { throw new NotSupportedException(); } public void Dispose() { }
    }
    [En("Netcode.NetField`2", "GetEnumerator")] static IEnumerator<T> Recorrer<T, S>(object yo) { return new Solo<T>(Dato<T, S>(yo)); }
    [De("Netcode.NetFieldBase`2", "get_Value")] static extern T Dato<T, S>(object yo);

    // Cada alta y baja de un diccionario queda anotada para mandarla por la red. Jugando solo nadie manda ni borra esas notas,
    // y sostienen miles de objetos que ya no estan en el mundo: de noche llenaban la memoria.
    struct Version { public object lista; }
    [En("Netcode.NetDictionary`5", "added")] static void Alta<K, V, F, S, D>(object yo, K clave, F campo, Version v) { SeguirAlta<K, V, F, S, D>(yo, clave, campo, v); if (Modo() == 0) Notas<K, V, F, S, D>(yo) = null; }
    [En("Netcode.NetDictionary`5", "removed")] static void Baja<K, V, F, S, D>(object yo, K clave, F campo, Version v) { SeguirBaja<K, V, F, S, D>(yo, clave, campo, v); if (Modo() == 0) Notas<K, V, F, S, D>(yo) = null; }
    [Antes("Netcode.NetDictionary`5", "added")] static extern void SeguirAlta<K, V, F, S, D>(object yo, K clave, F campo, Version v);
    [Antes("Netcode.NetDictionary`5", "removed")] static extern void SeguirBaja<K, V, F, S, D>(object yo, K clave, F campo, Version v);
    [Campo("Netcode.NetDictionary`5", "outgoingChanges")] static extern ref object Notas<K, V, F, S, D>(object yo);

    // Cada casilla con propiedades revisa todas las claves de su hoja y las parte en pedazos para ver si son suyas ("@TileIndex@12@Nombre").
    // Se mira primero el comienzo, sin crear nada: solo las propias siguen al metodo original.
    internal static bool Revisar; internal static int Ajenas, Distintas;
    [En("xTile.Tiles.TileIndexPropertyCollection", "ParseIndexedKey")] static string Propia(object yo, string clave)
    {
        const string marca = "@TileIndex@"; string n = Numero(yo); if (clave == null || n == null) return SeguirPropia(yo, clave); int a = marca.Length, b = a + n.Length; bool es = clave.Length > b && clave[b] == '@' && clave[a] == n[0];
        for (int i = a + 1; es && i < b; i++) es = clave[i] == n[i - a]; if (es) return SeguirPropia(yo, clave);
        if (Revisar) { Ajenas++; if (SeguirPropia(yo, clave) != null) Distintas++; } return null;
    }
    [Antes("xTile.Tiles.TileIndexPropertyCollection", "ParseIndexedKey")] static extern string SeguirPropia(object yo, string clave); [Campo("xTile.Tiles.TileIndexPropertyCollection", "m_tileIndexString")] static extern ref string Numero(object yo);
}
