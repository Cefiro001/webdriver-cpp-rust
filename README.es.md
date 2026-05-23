# Clientes WebDriver para C++ y Rust

Idiomas: [العربية](README.ar.md) | [中文](README.zh.md) | [English](README.md) | [Français](README.fr.md) | [Русский](README.ru.md) | Español | [日本語](README.ja.md)

Este directorio contiene clientes WebDriver pequeños para C++ y Rust.

Ambos clientes llaman directamente a la API HTTP del estándar W3C WebDriver, pueden iniciar automáticamente el ejecutable del driver y usan Firefox como navegador predeterminado. Chrome y Edge también están disponibles desde la API.

## Estructura

- `cpp/`: biblioteca WebDriver para C++23
- `rust/`: biblioteca WebDriver para Rust 2024 edition

## Funciones principales

- Inicio automático de `geckodriver`, `chromedriver` o `msedgedriver`
- Compatibilidad con Firefox, Chrome y Edge
- Búsqueda de elementos, texto, atributos, clic, limpieza, envío de teclas, espera implícita y ejecución de JavaScript
- Compatibilidad con Windows y Linux
- Límites de tamaño y comprobaciones de límites para respuestas HTTP
- Registro del servicio WebDriver y del tráfico HTTP

## Búsqueda del ejecutable WebDriver

El ejecutable del driver se busca en este orden:

1. Ruta explícita en la configuración
2. Variables de entorno
   - Firefox: `GECKODRIVER`, `WEBDRIVER_FIREFOX_DRIVER`
   - Chrome: `CHROMEDRIVER`, `WEBDRIVER_CHROME_DRIVER`
   - Edge: `MSEDGEDRIVER`, `WEBDRIVER_EDGE_DRIVER`
3. Directorio actual
4. `./drivers`
5. `PATH`

En Windows se usan nombres con `.exe`. En Linux se usan nombres sin extensión.

## Compilación

C++:

```powershell
cd cpp
cmake -S . -B build -A x64
cmake --build build --config Release
```

Rust:

```powershell
cd rust
cargo build --release --examples
```

Consulte el README de cada subdirectorio para más detalles.

- [README de C++](cpp/README.es.md)
- [README de Rust](rust/README.es.md)
