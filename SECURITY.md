# Política de Seguridad / Security Policy

## Español

### Versiones soportadas
**Cbita** se encuentra en desarrollo activo. Se da soporte de seguridad a la rama principal (`main`) y a la última versión publicada en <https://github.com/CBujeda/Cbita>.

### Cómo reportar una vulnerabilidad
**Por favor, no reportes vulnerabilidades de seguridad en Issues públicos ni en Pull Requests abiertos.**

Si detectas un fallo de seguridad (por ejemplo en `mininet_b` —conexiones HTTP/HTTPS y descargas—, en la modificación de archivos RC de `cb config`, o en la generación de archivos de `gen`), repórtalo de forma privada a través de **GitHub Security Advisories**:

- <https://github.com/CBujeda/Cbita/security/advisories/new>

Por favor, incluye en tu reporte:
1. Descripción clara del problema y su impacto potencial.
2. Componente afectado (`mininet_b`, `cb`, `gen`, `game`, `cbitui`, etc.) y versión o commit (`git rev-parse HEAD`).
3. Pasos detallados para reproducirlo (o prueba de concepto mínima).
4. Si tienes una propuesta de corrección, puedes incluirla en el reporte privado.

Una vez recibido, se revisará el problema y se coordinará la corrección antes de hacerlo público.

---

## English

### Supported Versions
**Cbita** is under active development. Security fixes are applied to the `main` branch and the latest release published at <https://github.com/CBujeda/Cbita>.

### Reporting a Vulnerability
**Please do not report security vulnerabilities through public GitHub Issues or Pull Requests.**

If you discover a security issue (for example in `mininet_b` HTTP/HTTPS networking and downloads, shell RC file management in `cb config`, or file/template generation in `gen`), please report it privately via **GitHub Security Advisories**:

- <https://github.com/CBujeda/Cbita/security/advisories/new>

Please include:
1. A clear description of the vulnerability and its potential impact.
2. Affected component (`mininet_b`, `cb`, `gen`, `game`, `cbitui`, etc.) and version or commit (`git rev-parse HEAD`).
3. Detailed reproduction steps (or a minimal proof of concept).
4. Any suggested fix, if available.

We will review the report and coordinate a fix before public disclosure.
