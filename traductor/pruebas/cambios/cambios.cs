using System; using Cambios;
[Sin("Red.Base", "Nombre")] [Sin("Red.Base", "plazo")] [Sin("Red.Base", "version")] [Sin("Red.Valor`1", "antes")] [Sin("Red.Valor`1", "destino", "valor")] [Sin("Red.Valor`1", "fecha")] static class Sobran { }
[Vago("Red.Notas`1", "dic")] [Vago("Red.Notas`1", "lista")] static class Tardan { }
struct Dupla { public int A, B; }
static class Prueba {
  [En("Juego.Animal", "Decir")] static string Decir(object yo, int n) => "[" + Voz(yo) + n + Antes(yo, n) + Edad(yo) + "]";
  [Antes("Juego.Animal", "Decir")] static extern string Antes(object yo, int n); [De("Juego.Animal", "Voz")] static extern string Voz(object yo); [Campo("Juego.Animal", "edad")] static extern ref int Edad(object yo);
  [En("Juego.Perro", "Quien")] static string Quien(object yo) { Edad(yo) = 9; Cuantos() += 10; object otro = Perro("toto", 0.5); return Nombre(yo) + "/" + Nombre(otro) + "/" + (Como("x") == null) + (Como(otro) != null); }
  [Campo("Juego.Perro", "nombre")] static extern ref string Nombre(object yo); [Campo("Juego.Perro", "Cuantos")] static extern ref int Cuantos(); [Nuevo("Juego.Perro")] static extern object Perro(string n, double peso); [Como("Juego.Perro")] static extern object Como(object o);
  [En("Juego.Caja`1", "Sacar")] static T Sacar<T>(object yo) { Veces<T>(yo) += 5; return Valor<T>(yo); }
  [Campo("Juego.Caja`1", "veces")] static extern ref int Veces<T>(object yo); [Campo("Juego.Caja`1", "valor")] static extern ref T Valor<T>(object yo);
  [En("Juego.Caja`1", "Cambiar")] static U Cambiar<T, U>(object yo, U u) { Console.WriteLine(typeof(T).Name + typeof(U).Name); return u; }
  [En("Juego.Cuenta", "Pc")] static bool Pc() => Total(100) == 142; [De("Juego.Cuenta", "Total")] static extern int Total(int mas);
  [En("Juego.Cuenta", "Mitad")] static double Mitad(double d, int k) => MitadAntes(d * 10, k); [Antes("Juego.Cuenta", "Mitad")] static extern double MitadAntes(double d, int k);
  [En("Juego.Cuenta", "NoEsta")] static void NoEsta() { }
}
