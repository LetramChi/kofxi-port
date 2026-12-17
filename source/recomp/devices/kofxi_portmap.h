// 0.9.21: pide al router que abra el puerto UDP de la partida hacia este PC, sin que el jugador entre al router.
// Primero NAT-PMP (RFC 6886: un paquete UDP al router) y, si no responde, UPnP IGD (SSDP para encontrarlo y una
// peticion SOAP por HTTP). Con el puerto abierto, la direccion publica de este PC acepta paquetes de cualquiera:
// el otro jugador conecta aunque su red sea estricta (NAT simetrico), que con la sola perforacion de NAT falla.
// No sirve si el router esta a su vez detras de otro NAT (CGNAT del proveedor): se detecta y se avisa.
// La apertura dura dos horas (o hasta kofxi_portmap_close) y no toca nada mas del router.
#pragma once

#include <string>

struct KofxiPortmap {
    bool ok = false;
    std::string method;        // "NAT-PMP" o "UPnP"
    std::string external_ip;   // la que dice el router (vacia si no la dio)
    unsigned short external_port = 0;
    std::string detail;        // para el registro (castellano): que paso
};

// local_ip: la IPv4 de este PC en su red local. Tarda como mucho unos 2 s si el router no responde a nada.
// Pruebas: KOFXI_NATPMP_GW=IP:PUERTO y KOFXI_UPNP_SSDP=IP:PUERTO apuntan a un router simulado.
KofxiPortmap kofxi_portmap_open(unsigned short local_port, const std::string& local_ip);

// Quita la apertura que hizo kofxi_portmap_open (si hubo). Se puede llamar siempre.
void kofxi_portmap_close();

// true si la IPv4 es privada o de CGNAT (10/8, 172.16/12, 192.168/16, 100.64/10, 169.254/16) o no es una IPv4.
bool kofxi_portmap_private_ip(const std::string& ip);
