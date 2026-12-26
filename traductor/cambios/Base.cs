// Marcas que lee source/cambios.c. Lo que esta aca es propio: el programa original solo se nombra.
using System;
namespace Cambios
{
    [AttributeUsage(AttributeTargets.Method, AllowMultiple = true)] sealed class EnAttribute : Attribute { public EnAttribute(string tipo, string metodo) { } }
    [AttributeUsage(AttributeTargets.Method)] sealed class DeAttribute : Attribute { public DeAttribute(string tipo, string metodo) { } }
    [AttributeUsage(AttributeTargets.Method)] sealed class AntesAttribute : Attribute { public AntesAttribute(string tipo, string metodo) { } }
    [AttributeUsage(AttributeTargets.Method)] sealed class NuevoAttribute : Attribute { public NuevoAttribute(string tipo) { } }
    [AttributeUsage(AttributeTargets.Method)] sealed class CampoAttribute : Attribute { public CampoAttribute(string tipo, string campo) { } }
    [AttributeUsage(AttributeTargets.Method)] sealed class ComoAttribute : Attribute { public ComoAttribute(string tipo) { } }
    [AttributeUsage(AttributeTargets.Class, AllowMultiple = true)] sealed class SinAttribute : Attribute { public SinAttribute(string tipo, string campo) { } public SinAttribute(string tipo, string campo, string otro) { } }
    [AttributeUsage(AttributeTargets.Class, AllowMultiple = true)] sealed class VagoAttribute : Attribute { public VagoAttribute(string tipo, string campo) { } }
}
