// Adaptador UDP de GekkoNet con IPv4 e IPv6 (fase 10.2). Ver kofxi_udp.cpp.
#pragma once
#include <gekkonet.h>

// Abre el puerto en IPv4 y, si el PC tiene IPv6, tambien en IPv6. Las direcciones son texto:
// "1.2.3.4:7000" o "[2800:abcd::1]:7000" (la misma forma que escribe la sala en "peer=").
// Devuelve nullptr si no se pudo abrir el puerto IPv4.
GekkoNetAdapter* kofxi_udp_adapter(unsigned short port);
// 0.9.22: suelta el puerto (para la sala de reconexion, en el mismo proceso). El adaptador queda sin efecto.
void kofxi_udp_close();
