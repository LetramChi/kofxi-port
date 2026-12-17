#!/usr/bin/env python3
"""Router simulado para portmap_test (0.9.21): NAT-PMP por UDP y UPnP IGD (SSDP + SOAP) en 127.0.0.1.

  fake_router.py <puerto_natpmp> <puerto_ssdp> <puerto_http> <registro> [natpmp=off] [busy=N] [permanent]

Escribe en <registro> una linea por cada cosa que le piden. busy=N: los primeros N puertos externos
pedidos por UPnP responden 718 (ocupado). permanent: solo acepta aperturas sin vencimiento (725).
"""
import re
import socket
import sys
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer

natpmp_port, ssdp_port, http_port = (int(x) for x in sys.argv[1:4])
log_path = sys.argv[4]
opts = sys.argv[5:]
busy = next((int(o[5:]) for o in opts if o.startswith("busy=")), 0)
permanent = "permanent" in opts
lock = threading.Lock()


def log(line):
    with lock, open(log_path, "a") as f:
        f.write(line + "\n")


def natpmp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", natpmp_port))
    while True:
        data, addr = s.recvfrom(64)
        if "natpmp=off" in opts:
            continue
        if len(data) == 2 and data[1] == 0:
            log("natpmp address")
            s.sendto(bytes([0, 128, 0, 0, 0, 0, 0, 1]) + socket.inet_aton("203.0.113.7"), addr)
        elif len(data) == 12 and data[1] == 1:
            internal = int.from_bytes(data[4:6], "big")
            life = int.from_bytes(data[8:12], "big")
            log(f"natpmp map udp {internal} life {life}")
            ext = internal if life else 0
            s.sendto(bytes([0, 129, 0, 0, 0, 0, 0, 1]) + data[4:6] + ext.to_bytes(2, "big") + data[8:12], addr)


def ssdp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(("127.0.0.1", ssdp_port))
    while True:
        data, addr = s.recvfrom(2048)
        if b"M-SEARCH" in data:
            s.sendto((f"HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n"
                      f"Location: http://127.0.0.1:{http_port}/desc.xml\r\n\r\n").encode(), addr)


DESC = """<?xml version="1.0"?><root><device><deviceType>urn:schemas-upnp-org:device:InternetGatewayDevice:1</deviceType>
<deviceList><device><deviceList><device><serviceList><service>
<serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>
<controlURL>/ctl/IPConn</controlURL></service></serviceList></device></deviceList></device></deviceList></device></root>"""


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def reply(self, code, body):
        data = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", "text/xml")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        self.reply(200, DESC)

    def do_POST(self):
        global busy
        body = self.rfile.read(int(self.headers.get("Content-Length", "0"))).decode()
        action = self.headers.get("SOAPAction", "").strip('"').split("#")[-1]

        def val(tag):
            m = re.search(f"<{tag}>(.*?)</{tag}>", body)
            return m.group(1) if m else ""

        def fault(code):
            self.reply(500, f"<s:Envelope><s:Body><s:Fault><detail><UPnPError><errorCode>{code}</errorCode></UPnPError></detail></s:Fault></s:Body></s:Envelope>")

        if action == "AddPortMapping":
            log(f"upnp add {val('NewProtocol')} ext {val('NewExternalPort')} int {val('NewInternalPort')} "
                f"client {val('NewInternalClient')} lease {val('NewLeaseDuration')}")
            if permanent and val("NewLeaseDuration") != "0":
                return fault(725)
            if busy > 0:
                busy -= 1
                return fault(718)
            self.reply(200, "<s:Envelope><s:Body><u:AddPortMappingResponse/></s:Body></s:Envelope>")
        elif action == "GetExternalIPAddress":
            self.reply(200, "<s:Envelope><s:Body><u:GetExternalIPAddressResponse><NewExternalIPAddress>198.51.100.9"
                            "</NewExternalIPAddress></u:GetExternalIPAddressResponse></s:Body></s:Envelope>")
        elif action == "DeletePortMapping":
            log(f"upnp delete {val('NewProtocol')} ext {val('NewExternalPort')}")
            self.reply(200, "<s:Envelope><s:Body><u:DeletePortMappingResponse/></s:Body></s:Envelope>")
        else:
            fault(401)


threading.Thread(target=natpmp, daemon=True).start()
threading.Thread(target=ssdp, daemon=True).start()
HTTPServer(("127.0.0.1", http_port), Handler).serve_forever()
