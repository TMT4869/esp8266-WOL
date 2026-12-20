"""Build a BearSSL ar archive from the PlatformIO environment's Mozilla roots."""
Import("env")
import certifi
import hashlib
import pathlib
import re
import ssl

pem = pathlib.Path(certifi.where()).read_text(encoding="ascii")
certs = re.findall(r"-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----", pem, re.S)
assert len(certs) > 50
archive = bytearray(b"!<arch>\n")
for i, cert in enumerate(certs):
    data = ssl.PEM_cert_to_DER_cert(cert)
    name = f"{i}.der/"
    archive.extend(f"{name:<16}{0:<12}{0:<6}{0:<6}{644:<8}{len(data):<10}`\n".encode())
    archive.extend(data)
    if len(data) % 2:
        archive.extend(b"\n")
out = pathlib.Path(env.subst("$PROJECT_DIR")) / "src/roots.h"
tag = hashlib.sha256(archive).hexdigest()[:16]
content = f'const char rootPath[] = "/{tag}.ar";\nconst uint8_t roots[] PROGMEM = {{\n'
content += "\n".join(",".join(map(str, archive[i:i+32])) + "," for i in range(0, len(archive), 32))
content += "\n};\n"
if not out.exists() or out.read_text() != content:
    out.write_text(content)

