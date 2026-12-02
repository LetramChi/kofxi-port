// Peticiones HTTP(S) al servidor de partidas por internet (fase 10.2). Ver kofxi_http.cpp.
//
// Es la unica pieza de la red que depende del sistema: en Windows usa WinHTTP. En otros sistemas
// (macOS) basta con implementar kofxi_http() con lo que ofrezca la plataforma (NSURLSession,
// libcurl...); el resto de la logica de internet no cambia.
#pragma once
#include <cstddef>
#include <functional>
#include <string>

struct KofxiHttpResult {
    int status = 0;      // codigo HTTP (0 si no hubo respuesta)
    std::string body;    // cuerpo de la respuesta
    std::string error;   // motivo si no hubo respuesta (sin red, nombre no encontrado, tiempo agotado...)
};

// method: "GET" o "POST". url: "https://host/ruta?..." (o "http://" para un servidor de pruebas).
// form: cuerpo application/x-www-form-urlencoded (solo POST). Bloquea hasta timeout_ms.
// Devuelve true si llego una respuesta HTTP (cualquier codigo); false si no hubo respuesta.
bool kofxi_http(const char* method, const std::string& url, const std::string& form, KofxiHttpResult& out,
                int timeout_ms = 5000);

// Descarga de un archivo (9.9.1, actualizacion automatica): sin el tope de 64 KB de kofxi_http, sigue
// las redirecciones https (GitHub manda los adjuntos a otro servidor) y avisa el progreso (bajado,
// total; total 0 si el servidor no lo dice). false si se corta, si pasa de max_bytes o si llega menos
// de lo anunciado. Solo Windows.
using KofxiHttpProgress = std::function<void(std::size_t done, std::size_t total)>;
bool kofxi_http_download(const std::string& url, KofxiHttpResult& out, std::size_t max_bytes,
                         const KofxiHttpProgress& progress = {}, int timeout_ms = 30000);

// Codifica un valor para un formulario o una URL (%XX).
std::string kofxi_http_escape(const std::string& v);
