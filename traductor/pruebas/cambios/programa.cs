using System; using System.Collections.Generic;
namespace Red {
  public struct Version { public List<uint> v; public int Largo => v == null ? 0 : v.Count; public void Sumar(uint x) { if (v == null) v = new List<uint>(); v.Add(x); } }
  public class Base { string Nombre; uint plazo = 7; protected Version version; public bool sucio = true; public byte tipo = 200; public Base Padre;
    public string Ver() => (Nombre ?? "sin nombre") + " " + plazo + " " + sucio + " " + tipo + " " + (Padre == null); public void Poner(string n) { Nombre = n; plazo += 5; version.Sumar(3); Mover(ref plazo); } static void Mover(ref uint x) { x += 40; } public int Largo() => version.Largo; }
  public class Valor<T> : Base { T valor, antes, destino; long fecha = 99; public bool puesto; short corto = -300; public Valor(T x) { valor = x; puesto = true; } public void Set(T x) { antes = valor; destino = x; fecha = 5; } public string Todo() => valor + "|" + antes + "|" + destino + "|" + fecha + "|" + puesto + "|" + corto; }
  public class Hija : Valor<bool> { public byte a = 1; public int b = 2; public double c = 3.5; public object d = "d"; public byte e = 5; public Hija() : base(false) { } public string Hijo() => a + " " + b + " " + c + " " + d + " " + e; }
  public class Notas<T> { readonly Dictionary<string, T> dic = new Dictionary<string, T>(); List<T> lista = new List<T>(); public int hoy = 4;
    public int Cuantos => dic.Count + lista.Count; public bool Tiene(string k) => dic.ContainsKey(k); public T Dar(string k) => dic.TryGetValue(k, out var v) ? v : default; public void Poner(string k, T v) { dic[k] = v; lista.Add(v); }
    public string Todo() { string s = ""; foreach (var x in dic) s += x.Key + "=" + x.Value + ";"; foreach (var x in dic.Values) s += x + ","; foreach (var x in lista) s += x + "."; return s; } public void Limpiar() { dic.Clear(); lista.Clear(); } public Dictionary<string, T> Dic => dic; public void Otra() { lista = new List<T> { default }; } }
  static class Red { public static void Probar() {
    var todos = new List<Base>(); for (int i = 0; i < 3000; i++) { var h = new Hija(); h.Set(true); h.d = "d" + i; h.Poner("x"); h.Padre = i > 0 ? todos[i - 1] : null; todos.Add(h); if (i % 1000 == 0) GC.Collect(); }
    var u = (Hija)todos[2999]; Console.WriteLine(u.Ver()); Console.WriteLine(u.Todo()); Console.WriteLine(u.Hijo()); int k = 0; for (Base b = u; b != null; b = b.Padre) if (((Hija)b).d is string s && s == "d" + (2999 - k)) k++; Console.WriteLine(k); Console.WriteLine(u.Largo());
    var t = new Valor<string>("uno"); t.Set("dos"); Console.WriteLine(t.Todo()); var d = new Valor<double>(1.5); d.Set(2.5); Console.WriteLine(d.Todo()); var p = new Valor<Juego.Par>(default); p.Set(new Juego.Par { A = 4 }); Console.WriteLine(p.Todo());
    var n1 = new Notas<int>(); var n2 = new Notas<int>(); Console.WriteLine(n1.Cuantos + " " + n1.Tiene("a") + " " + n1.Dar("a") + " [" + n1.Todo() + "] " + n1.hoy); n1.Limpiar(); GC.Collect(); n1.Poner("a", 5); n1.Poner("b", 6); Console.WriteLine(n1.Cuantos + " " + n1.Tiene("a") + " " + n1.Dar("b") + " [" + n1.Todo() + "] [" + n2.Todo() + "] " + n2.Cuantos);
    n2.Dic["z"] = 1; n2.Otra(); Console.WriteLine(n2.Todo() + n2.Cuantos + n1.Cuantos + new Notas<int>().Cuantos + ReferenceEquals(n2.Dic, n2.Dic)); var n3 = new Notas<string>(); GC.Collect(); Console.WriteLine(n3.Todo() + (n3.Dar("x") == null)); n3.Poner("x", "y"); Console.WriteLine(n3.Todo()); } }
}
namespace Juego {
  public struct Par { public int A, B; }
  public class Animal { protected int edad = 3; public virtual string Voz() => "nada"; public string Decir(int n) { string s = ""; for (int i = 0; i < n; i++) s += Voz(); return s; } public Par Dos(int x) => new Par { A = x, B = edad }; }
  public class Perro : Animal { string nombre; public static int Cuantos; public Perro(string n, double peso) { nombre = n + peso; Cuantos++; } public override string Voz() => "guau"; public string Quien() => nombre; }
  public class Caja<T> { T valor; public int veces; public Caja(T v) { valor = v; } public T Sacar() { veces++; return valor; } public U Cambiar<U>(U u) { return u; } }
  public static class Cuenta { static int total = 40; static Cuenta() { total += 2; } public static int Total(int mas) => total + mas; public static double Mitad(double d, int k) => d / 2 + k; public static bool Pc() => true; }
  static class Principal { static void Main() {
    Animal a = new Perro("rex", 2.5); Console.WriteLine(a.Decir(2)); Console.WriteLine(((Perro)a).Quien()); var p = a.Dos(7); Console.WriteLine(p.A + " " + p.B);
    var c = new Caja<string>("hola"); Console.WriteLine(c.Sacar()); Console.WriteLine(c.veces); var n = new Caja<double>(1.5); Console.WriteLine(n.Sacar()); Console.WriteLine(n.veces); Console.WriteLine(n.Cambiar("x"));
    Console.WriteLine(Cuenta.Total(1)); Console.WriteLine(Cuenta.Mitad(9, 1)); Console.WriteLine(Cuenta.Pc()); Console.WriteLine(new Animal().Voz()); Func<double, int, double> f = Cuenta.Mitad; Console.WriteLine(f(3, 2)); Console.WriteLine(Perro.Cuantos); Red.Red.Probar(); } }
}
