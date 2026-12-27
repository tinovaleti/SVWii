// Para jugar de a varios, con los modos que ya trae el programa: dos en la misma consola (la red va por adentro) o entrando por IP a la partida de una PC.
// Los cambios se mandan enseguida y llegan sin suavizar, asi que no hacen falta los plazos de envio ni el valor de antes y el de destino de cada campo.
using System; using Cambios; using Type = System.Type;
[Sin("Netcode.AbstractNetSerializable", "<Name>k__BackingField")] [Sin("Netcode.AbstractNetSerializable", "minNextDirtyTime")] [Sin("Netcode.AbstractNetSerializable", "DeltaAggregateTicks")]
[Sin("Netcode.NetFieldBase`2", "interpolationStartTick")] [Sin("Netcode.NetField`2", "xmlInitialized")] [Sin("Netcode.NetEnum`1", "xmlInitialized")]
[Sin("Netcode.NetFieldBase`2", "previousValue")] [Sin("Netcode.NetFieldBase`2", "targetValue", "value")]
static class SobranDos { }
static class Dos
{
    // Hay un solo procesador: en vez de un hilo que atiende la red, se atiende cada vez que el programa pide mensajes.
    [En("Lidgren.Network.NetPeer", "NetworkLoop")] static void SinHilo(object yo) { }
    [En("Lidgren.Network.NetPeer", "ReadMessage")] static object Atender(object yo)
    {
        if (Estado(yo) != 0) { if (red) { placa = yo; ultimo = Environment.TickCount; } try { Latir(yo); } catch (Exception e) { Console.WriteLine("red: " + e.Message); } }
        return SeguirAtender(yo);
    }
    [Antes("Lidgren.Network.NetPeer", "ReadMessage")] static extern object SeguirAtender(object yo);
    [De("Lidgren.Network.NetPeer", "Heartbeat")] static extern void Latir(object yo);
    [Campo("Lidgren.Network.NetPeer", "m_status")] static extern ref int Estado(object yo);
    [En("Lidgren.Network.NetPeer", "Shutdown")] static void Colgar(object yo, string saludo) { SeguirColgar(yo, saludo); Terminar(yo); }
    [Antes("Lidgren.Network.NetPeer", "Shutdown")] static extern void SeguirColgar(object yo, string saludo);
    [De("Lidgren.Network.NetPeer", "ExecutePeerShutdown")] static extern void Terminar(object yo);

    // Por red de verdad (la partida es de otro aparato). Se decide al conectar.
    static bool red, pulsando; static object placa; static int ultimo;
    [Campo("StardewValley.Network.LidgrenClient", "address")] static extern ref string Direccion(object yo);
    [En("StardewValley.Network.LidgrenClient", "connectImpl")] static void Conectar(object yo) { string d = Direccion(yo); if (!Ajeno()) red = d != null && d != "localhost"; placa = null; Console.WriteLine("red: conectar, " + (red ? "por IP" : "en la misma consola")); SeguirConectar(yo); }
    [Antes("StardewValley.Network.LidgrenClient", "connectImpl")] static extern void SeguirConectar(object yo);
    // Mientras se carga el lugar del otro pasan muchos segundos sin leer mensajes: se le sigue contestando para que no crea que nos fuimos.
    static void Respirar()
    {
        if (!red || pulsando || placa == null || unchecked(Environment.TickCount - ultimo) < 500) return;
        pulsando = true; ultimo = Environment.TickCount; try { if (Estado(placa) != 0) Latir(placa); } catch (Exception e) { Console.WriteLine("red: " + e.Message); } finally { pulsando = false; }
    }
    // Al irse, unos pasos mas para que el aviso salga.
    static void Pasos(object yo, int n) { for (int i = 0; i < n && Estado(yo) != 0; i++) { try { Latir(yo); } catch (Exception) { return; } System.Threading.Thread.Sleep(10); } }
    [En("Lidgren.Network.NetClient", "Disconnect")] static void Irse(object yo, string saludo) { if (red) Pasos(yo, 3); SeguirIrse(yo, saludo); if (red) { Pasos(yo, 12); placa = null; } }
    [Antes("Lidgren.Network.NetClient", "Disconnect")] static extern void SeguirIrse(object yo, string saludo);

    // Sin suavizar: lo que llega queda puesto en el momento.
    [En("Netcode.NetFieldBase`2", "get_InterpolationWait")] static bool Espera<T, S>(object yo) { return false; } [En("Netcode.NetFieldBase`2", "InterpolationFactor")] static float Avance<T, S>(object yo) { return 1000f; }
    [En("StardewValley.Network.NetPosition", "CurrentInterpolationDirection")] static Microsoft.Xna.Framework.Vector2 Rumbo(object yo) { return default(Microsoft.Xna.Framework.Vector2); }
    // De ese suavizado salia tambien si esta caminando un personaje que maneja el otro aparato. Se saca de si cambio de lugar hace poco, solo para los que se estan mirando.
    struct Paso { public object quien; public Microsoft.Xna.Framework.Vector2 lugar; public int cambio, mirado; }
    static readonly Paso[] pasos = new Paso[128]; const int SIGUE = 300, OLVIDO = 1000;
    [En("StardewValley.Character", "IsRemoteMoving")] static bool Lejos(object yo) { return SeguirLejos(yo) || Camina(yo); } [Antes("StardewValley.Character", "IsRemoteMoving")] static extern bool SeguirLejos(object yo);
    [En("StardewValley.Character", "isMoving")] static bool Mueve(object yo) { return SeguirMueve(yo) || Camina(yo); } [Antes("StardewValley.Character", "isMoving")] static extern bool SeguirMueve(object yo);
    [En("StardewValley.FarmAnimal", "isMoving")] static bool MueveAnimal(object yo) { return SeguirAnimal(yo) || Camina(yo); } [Antes("StardewValley.FarmAnimal", "isMoving")] static extern bool SeguirAnimal(object yo);
    static bool Camina(object yo)
    {
#if SIN_RUMBO
        return false;
#else
        if (!red && !Ajeno() || ReferenceEquals(yo, Propio())) return false;
        int ahora = Environment.TickCount, libre = 0, n = -1; Microsoft.Xna.Framework.Vector2 aca = Lugar(yo);
        for (int i = 0; i < pasos.Length; i++) { if (ReferenceEquals(pasos[i].quien, yo)) { n = i; break; } if (unchecked(pasos[i].mirado - pasos[libre].mirado) < 0) libre = i; }
        if (n < 0 || unchecked(ahora - pasos[n].mirado) > OLVIDO) { if (n < 0) n = libre; pasos[n] = new Paso { quien = yo, lugar = aca, cambio = ahora - OLVIDO, mirado = ahora }; return false; }
        float x = aca.X - pasos[n].lugar.X, y = aca.Y - pasos[n].lugar.Y; pasos[n].mirado = ahora;
        if (x != 0 || y != 0) { pasos[n].lugar = aca; pasos[n].cambio = x * x + y * y > 128 * 128 ? ahora - OLVIDO : ahora; }
        return unchecked(ahora - pasos[n].cambio) < SIGUE;
#endif
    }
    [De("StardewValley.Character", "get_Position")] static extern Microsoft.Xna.Framework.Vector2 Lugar(object yo); [De("StardewValley.Game1", "get_player")] static extern object Propio();

    // Antes de guardar al jugador que se suma, sus datos vuelven a los valores de arranque.
    [En("StardewValley.GameRunner", "SetInstanceDefaults")] static void Estrenar(object partida) { Dolphin.Runtime.StaticSwitch.Reset(null); SeguirEstrenar(partida); }
    [Antes("StardewValley.GameRunner", "SetInstanceDefaults")] static extern void SeguirEstrenar(object partida);

    // La biblioteca que comprime los mensajes es de PC: de la consola salen sin comprimir, que el que recibe tambien los entiende.
    [En("StardewValley.Network.Compress.LZ4NetCompression", "CompressAbove")] static byte[] SinComprimir(object yo, byte[] datos, int desde) { return datos; }

    // Lo que llega de la PC si viene comprimido (LZ4, un formato publico): una marca, dos largos y los datos.
    static int cabezas;
    static int Leer4(byte[] b, int i) { return b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24; }
    [En("StardewValley.Network.Compress.LZ4NetCompression", "DecompressImpl")] static byte[] Abrir(object yo, byte[] b)
    {
        int n = b.Length, uno = n < 9 ? -1 : Leer4(b, 1), dos = n < 9 ? -1 : Leer4(b, 5), largo = dos == n - 9 && uno > 0 ? uno : dos;
        if (largo < 0 || largo > 8 << 20) throw new System.IO.IOException("Mensaje comprimido que no se entiende: " + n + " bytes, " + uno + ", " + dos);
        if (cabezas++ < 6) Console.WriteLine("red: comprimido " + n + " " + uno + " " + dos + ", " + b[0] + " " + b[1] + " " + b[2] + " " + b[3] + " " + b[4] + " " + b[5] + " " + b[6] + " " + b[7] + " " + b[8]);
        byte[] s = new byte[largo]; int i = 9, o = 0;
        while (i < n)
        {
            int f = b[i++], k = f >> 4, x; if (k == 15) do { x = b[i++]; k += x; } while (x == 255);
            Array.Copy(b, i, s, o, k); i += k; o += k; if (i >= n) break;
            int a = o - (b[i] | b[i + 1] << 8); i += 2; k = f & 15; if (k == 15) do { x = b[i++]; k += x; } while (x == 255);
            k += 4; if (a < 0 || a == o) throw new System.IO.IOException("Mensaje comprimido con fallas."); if (o - a >= k) { Array.Copy(s, a, s, o, k); o += k; } else while (k-- > 0) s[o++] = s[a++];
        }
        if (o != largo) throw new System.IO.IOException("Mensaje comprimido incompleto: " + o + " de " + largo); return s;
    }

    // Con cada objeto nuevo viaja su tipo, por nombre, y el que recibe lo arma de nuevo. Adentro de la consola los dos lados son el mismo programa alcanza con un numero.
    static readonly System.Collections.Generic.Dictionary<Type, int> numeros = new System.Collections.Generic.Dictionary<Type, int>(); static readonly System.Collections.Generic.List<Type> tipos = new System.Collections.Generic.List<Type>();
    [En("Netcode.NetRefTypes", "WriteType")] static void Escribir(System.IO.BinaryWriter a, Type t)
    {
        if (red) { SeguirEscribir(a, t); return; } int n = 0; if (t != null && !numeros.TryGetValue(t, out n)) { tipos.Add(t); n = tipos.Count; numeros.Add(t, n); } a.Write((ushort)n);
    }
    [En("Netcode.NetRefTypes", "ReadType")] static Type LeerTipo(System.IO.BinaryReader de) { if (red) return SeguirLeerTipo(de); int n = de.ReadUInt16(); return n == 0 ? null : tipos[n - 1]; }
    [Antes("Netcode.NetRefTypes", "WriteType")] static extern void SeguirEscribir(System.IO.BinaryWriter a, Type t); [Antes("Netcode.NetRefTypes", "ReadType")] static extern Type SeguirLeerTipo(System.IO.BinaryReader de);

    // Quien se suma desde la misma consola no espera a nadie ni se corta: es el mismo aparato, y cargar todo para el segundo lleva mas que lo que la red aguanta.
    [En("Lidgren.Network.NetConnection", "ResetTimeout")] static void SinPlazo(object yo, double ahora) { if (red) SeguirPlazo(yo, ahora); else Plazo(yo) = 1e30; } [Antes("Lidgren.Network.NetConnection", "ResetTimeout")] static extern void SeguirPlazo(object yo, double ahora);
    [En("Lidgren.Network.NetConnection", "InitializePing")] static void Pulso(object yo) { SeguirPulso(yo); if (!red) Plazo(yo) = 1e30; } [Antes("Lidgren.Network.NetConnection", "InitializePing")] static extern void SeguirPulso(object yo);
    [Campo("Lidgren.Network.NetConnection", "m_timeoutDeadline")] static extern ref double Plazo(object yo);
    [En("Lidgren.Network.NetPeerConfiguration", "get_ReceiveBufferSize")] static int Entra(object yo) { return 8192; } [En("Lidgren.Network.NetPeerConfiguration", "get_SendBufferSize")] static int Sale(object yo) { return 8192; }

    // Lo que el segundo no necesita tener repetido: los mapas (los datos del archivo, no el lugar), las casillas de agua y las tablas de datos.
    static bool Ajeno() { return Actual() != null && Numero(Actual()) != 0; }
    [Campo("StardewValley.Game1", "game1")] static extern ref object Actual(); [Campo("StardewValley.Game1", "instanceIndex")] static extern ref int Numero(object g);
    sealed class Plano { public object dueno, mapa, agua; public string camino; public bool repetido; }
    static readonly System.Collections.Generic.Dictionary<string, Plano> planos = new System.Collections.Generic.Dictionary<string, Plano>(); static readonly System.Collections.Generic.Dictionary<string, object> tablas = new System.Collections.Generic.Dictionary<string, object>();
    static bool pidiendo; static Plano usado; static string nombre, camino; static object lugar;
    static bool Fijo(object l) { string t = l.GetType().Name; return !t.Contains("MineShaft") && !t.Contains("Volcano") && !t.Contains("Cabin") && !t.Contains("FarmHouse") && !t.Contains("Festival"); }
    [En("StardewValley.GameLocation", "loadMap")] static void Mapa(object yo, string ruta, bool otraVez)
    {
        string n = ruta != null && Fijo(yo) ? Nombre(yo) : null; bool antes = pidiendo; pidiendo = n != null; usado = null; nombre = n; camino = ruta; lugar = yo;
        try { SeguirMapa(yo, ruta, otraVez); } finally { pidiendo = antes; lugar = null; }
        Plano p = usado; usado = null; if (p == null) return; if (!Ajeno()) p.agua = Agua(yo); else if (Agua(yo) != null && p.agua != null) Agua(yo) = p.agua;
    }
    [Antes("StardewValley.GameLocation", "loadMap")] static extern void SeguirMapa(object yo, string ruta, bool otraVez); [De("StardewValley.GameLocation", "get_NameOrUniqueName")] static extern string Nombre(object l); [Campo("StardewValley.GameLocation", "waterTiles")] static extern ref object Agua(object l);
    [En("StardewValley.LocalizedContentManager", "LoadImpl")] static T Leer<T>(object yo, string base_, string local, int idioma)
    {
        object o; Plano p; bool ajeno = Ajeno(); Respirar();
        if (pidiendo)
        {
            pidiendo = false; if (ajeno && planos.TryGetValue(nombre, out p) && !p.repetido && p.camino == camino && p.mapa is T) { usado = p; return (T)p.mapa; }
            string n = nombre, c = camino; object l = lugar; T r = SeguirLeer<T>(yo, base_, local, idioma);
            if (!ajeno && r != null && r.GetType().Name == "Map" && !n.StartsWith("Temp"))
            {
                if (!planos.TryGetValue(n, out p)) { p = new Plano(); p.dueno = l; planos.Add(n, p); } else if (p.dueno != l) p.repetido = true;
                p.camino = c; p.mapa = p.repetido ? null : r; p.agua = null; usado = p.repetido ? null : p;
            }
            return r;
        }
        if (ajeno && base_ != null && tablas.TryGetValue(base_, out o) && o is T) return (T)o;
        T t = SeguirLeer<T>(yo, base_, local, idioma); if (t != null && base_ != null) { string n = t.GetType().Name; if (n.StartsWith("Dictionary") || n.StartsWith("List")) tablas[base_] = t; } return t;
    }
    [Antes("StardewValley.LocalizedContentManager", "LoadImpl")] static extern T SeguirLeer<T>(object yo, string base_, string local, int idioma);

    // Al sumarse, el programa arma todos los lugares con plantas y objetos de fabrica y despues los cambia por los del primero: esos no se crean.
    static bool sumando;
    [En("StardewValley.Game1", "loadForNewGame")] static void Lugares(object yo, bool cargada) { if (!Ajeno()) planos.Clear(); sumando = true; try { SeguirLugares(yo, cargada); } finally { sumando = false; } }
    [Antes("StardewValley.Game1", "loadForNewGame")] static extern void SeguirLugares(object yo, bool cargada);
    [En("StardewValley.GameLocation", "loadPathsLayerObjectsInArea")] static void Relleno(object yo, int x, int y, int ancho, int alto) { if (!sumando || !red && !Ajeno()) SeguirRelleno(yo, x, y, ancho, alto); }
    [Antes("StardewValley.GameLocation", "loadPathsLayerObjectsInArea")] static extern void SeguirRelleno(object yo, int x, int y, int ancho, int alto);
    [En("StardewValley.Locations.Cellar", "setUpAgingBoards")] static void Barriles(object yo) { if (!red && !Ajeno()) SeguirBarriles(yo); } [Antes("StardewValley.Locations.Cellar", "setUpAgingBoards")] static extern void SeguirBarriles(object yo);
    // Los sotanos se mandan al entrar, como el resto de los lugares.
    [En("StardewValley.Multiplayer", "isAlwaysActiveLocation")] static bool Siempre(object yo, object l) { return !(!red && l != null && l.GetType().Name == "Cellar") && SeguirSiempre(yo, l); } [Antes("StardewValley.Multiplayer", "isAlwaysActiveLocation")] static extern bool SeguirSiempre(object yo, object l);

    // El cartel de sumar jugador se cierra solo cuando el otro entro.
    static object cartel; static int habia; [Campo("StardewValley.GameRunner", "instance")] static extern ref object Corredor(); [Campo("StardewValley.GameRunner", "gameInstances")] static extern ref object Partidas(object c);
    static int Pantallas() { int n = 0; foreach (object o in (System.Collections.IEnumerable)Partidas(Corredor())) n++; return n; }
    // Los pisos de la mina abiertos son una sola lista para los dos. El segundo se entera un poco tarde de adonde fue el primero y le cerraba el piso recien abierto: quedaba otra copia y los monstruos que se ven no se movian. Los cierra solo el primero.
    [En("StardewValley.Locations.MineShaft", "clearInactiveMines")] static void Cerrar(bool todas) { if (red || !Ajeno()) SeguirCerrar(todas); } [Antes("StardewValley.Locations.MineShaft", "clearInactiveMines")] static extern void SeguirCerrar(bool todas);
    [En("StardewValley.Menus.LocalCoopJoinMenu", "update")] static void Cartel(object yo, Microsoft.Xna.Framework.GameTime t)
    {
        SeguirCartel(yo, t); int hay = Pantallas(); if (yo != cartel || hay < habia) { cartel = yo; habia = hay; } else if (hay > habia) { cartel = null; if (Menu() == yo) Cerrar(); }
    }
    [Antes("StardewValley.Menus.LocalCoopJoinMenu", "update")] static extern void SeguirCartel(object yo, Microsoft.Xna.Framework.GameTime t); [De("StardewValley.Game1", "get_activeClickableMenu")] static extern object Menu(); [De("StardewValley.Game1", "exitActiveMenu")] static extern void Cerrar();

    // Cada campo lleva una lista de versiones, casi siempre vacia, que el programa crea con solo mirarla. Mientras no haya nada que anotar no se crea.
    struct Version { public object lista; }
    [En("Netcode.NetVersion", "Size")] static int Largo(ref Version v) { return v.lista == null ? 0 : SeguirLargo(ref v); } [Antes("Netcode.NetVersion", "Size")] static extern int SeguirLargo(ref Version v);
    [En("Netcode.NetVersion", "Clear")] static void Vaciar(ref Version v) { if (v.lista != null) SeguirVaciar(ref v); } [Antes("Netcode.NetVersion", "Clear")] static extern void SeguirVaciar(ref Version v);
    [En("Netcode.NetVersion", "Set")] static void Copiar(ref Version v, Version otra) { if (v.lista != null || Largo(ref otra) != 0) SeguirCopiar(ref v, otra); } [Antes("Netcode.NetVersion", "Set")] static extern void SeguirCopiar(ref Version v, Version otra);
    [En("Netcode.NetVersion", "Merge")] static void Juntar(ref Version v, Version otra) { if (Largo(ref otra) != 0) SeguirJuntar(ref v, otra); } [Antes("Netcode.NetVersion", "Merge")] static extern void SeguirJuntar(ref Version v, Version otra);

    // Los servicios en linea de Steam y GOG no existen en la consola: el menu Cooperativo no los espera y sigue con las granjas propias y la direccion IP.
    [En("StardewValley.SDKs.Steam.SteamHelper", "get_ConnectionFinished")] static bool Listo1(object yo) { Encender(); return true; } [En("StardewValley.SDKs.GogGalaxy.GalaxyHelper", "get_ConnectionFinished")] static bool Listo2(object yo) { Encender(); return true; }
    // Conseguir direccion por Wi-Fi puede llevar varios segundos: se empieza al abrir el menu Cooperativo, sin esperar.
    static bool encendida; static void Encender() { if (encendida) return; encendida = true; try { Prender(0, 0, 0, 1); } catch (Exception e) { Console.WriteLine("red: " + e.Message); } } [De("Dolphin.Network.NativeNetwork", "NetStart")] static extern int Prender(int ip, int mascara, int salida, int solo);

    // Apuntando con el Wiimote, B llega como clic derecho: en las listas de partidas del titulo tambien vuelve atras.
    [En("StardewValley.Menus.TitleMenu", "receiveRightClick")] static void Volver(object yo, int x, int y, bool suena)
    {
        object m = Adentro(); string t = m == null ? "" : m.GetType().Name; if (t == "CoopMenu" || t == "LoadGameMenu" || t == "FarmhandMenu") Atras(yo); else SeguirVolver(yo, x, y, suena);
    }
    [Antes("StardewValley.Menus.TitleMenu", "receiveRightClick")] static extern void SeguirVolver(object yo, int x, int y, bool suena); [De("StardewValley.Menus.TitleMenu", "get_subMenu")] static extern object Adentro(); [De("StardewValley.Menus.TitleMenu", "backButtonPressed")] static extern void Atras(object yo);
}
