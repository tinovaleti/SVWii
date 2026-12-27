using Cambios;
// Jugando de a uno y sin conexion nadie usa las versiones, los plazos de envio ni la interpolacion, que estan en cientos de miles de objetos.
// No sirve para jugar de a dos ni por red.
[Sin("Netcode.AbstractNetSerializable", "<Name>k__BackingField")] [Sin("Netcode.AbstractNetSerializable", "minNextDirtyTime")] [Sin("Netcode.AbstractNetSerializable", "ChangeVersion")] [Sin("Netcode.AbstractNetSerializable", "DeltaAggregateTicks")]
[Sin("Netcode.NetFieldBase`2", "interpolationStartTick")] [Sin("Netcode.NetFieldBase`2", "previousValue")] [Sin("Netcode.NetFieldBase`2", "targetValue", "value")]
[Sin("Netcode.NetField`2", "xmlInitialized")] [Sin("Netcode.NetEnum`1", "xmlInitialized")] [Sin("Netcode.NetRefBase`2", "deltaType")] [Sin("Netcode.NetRefBase`2", "reassigned")]
static class Sobran { }
