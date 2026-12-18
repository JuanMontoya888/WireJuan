# WireJuan (PacketSniffer)

Analizador de paquetes de red de escritorio para Windows desarrollado en **C++17**, **Qt 6 Widgets** y **Npcap**.

## Características principales

- **Captura IPv4 / IPv6 en tiempo real** mediante Npcap con validación de límites de cabecera y lectura segura (`std::variant` + `std::vector`).
- **Concurrencia segura** mediante el patrón *Worker Object* (`PacketCaptureWorker` movido a un `QThread` dedicado) y comunicación desacoplada vía *Signals & Slots*.
- **Tabla de alto rendimiento (`QTableView` + `QAbstractTableModel`)** con inserción por lotes (*batching*), auto-scroll inteligente y coloreado sutil por protocolo (`TCP`, `UDP`, `ICMP`/`ICMPv6`, `IPv6`).
- **Filtros BPF en línea y avanzados** por protocolo (`tcp`, `udp`, `icmp`), versión IP (`ip`, `ip6`), dirección origen (`src host`), destino (`dst host`) o subred (`net`).
- **Inspección detallada y vista hexadecimal** con fuente monoespaciada (`Cascadia Mono` / `Consolas`) en paneles redimensionables (`QSplitter`).
- **Interfaz moderna en tema oscuro (QSS)** responsiva con barra de estado en vivo (estado de captura, interfaz activa y contador de paquetes).
- **Grabación y exportación CSV** (continua mientras captura o snapshot de los paquetes visibles).

## Estructura del proyecto

```text
PacketSniffer/
├── CMakeLists.txt
├── .gitignore
├── README.md
├── Run_WireJuan.bat
├── include/
│   ├── packet.h
│   ├── packet_capture_worker.h
│   ├── packet_table_model.h
│   └── packets_window.h
├── src/
│   ├── main.cpp
│   ├── packet.cpp
│   ├── packet_capture_worker.cpp
│   ├── packet_table_model.cpp
│   └── packets_window.cpp
├── ui/
│   └── packets_window.ui
├── resources/
│   ├── resources.qrc
│   ├── styles.qss
│   └── wirejuan1.ico
└── Libraries/
    └── npcap-sdk-1.13/
```

## Requisitos

- **Windows x64**
- **Qt 6** (probado con Qt 6.8.3 MinGW 64-bit)
- **CMake** ≥ 3.16 y **Ninja** (o MinGW Makefiles)
- **MinGW 13.1.0** (u otro compilador compatible con tu instalación de Qt)
- **Npcap Runtime** instalado en el sistema (`C:\Windows\System32\Npcap`) y encabezados/bibliotecas en `Libraries/npcap-sdk-1.13/`

> **Nota sobre Npcap + MinGW:** si `Libraries/npcap-sdk-1.13/Lib/x64/` no contiene `wpcap.lib` ni `libwpcap.a`, puedes generar las bibliotecas de importación MinGW desde el runtime instalado usando `gendef` y `dlltool`:
> ```powershell
> New-Item -ItemType Directory -Force Libraries\npcap-sdk-1.13\Lib\x64 | Out-Null
> gendef C:\Windows\System32\Npcap\wpcap.dll
> gendef C:\Windows\System32\Npcap\Packet.dll
> dlltool -d wpcap.def -l Libraries\npcap-sdk-1.13\Lib\x64\libwpcap.a -D wpcap.dll
> dlltool -d Packet.def -l Libraries\npcap-sdk-1.13\Lib\x64\libPacket.a -D Packet.dll
> ```

## Compilación (Release)

Desde PowerShell en la carpeta `PacketSniffer/`:

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;C:\Qt\6.8.3\mingw_64\bin;" + $env:PATH

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/mingw_64" `
  -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1310_64/bin/g++.exe" `
  -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/Ninja/ninja.exe"

cmake --build build --parallel

& "C:\Qt\6.8.3\mingw_64\bin\windeployqt.exe" --release --compiler-runtime "build\PacketSniffer.exe"
```

## Uso rápido

Haz doble clic en **`Run_WireJuan.bat`** (o ejecútalo desde terminal):

1. Verifica que `build\PacketSniffer.exe` exista.
2. Solicita privilegios de **Administrador** automáticamente (necesario para que Npcap detecte y capture en las interfaces de red).
3. Abre la aplicación sin dejar una consola abierta detrás.

### Atajos de teclado

| Atajo | Acción |
| --- | --- |
| `Ctrl+S` | Iniciar / detener grabación CSV |
| `Ctrl+W` | Limpiar paneles de detalle y hexadecimal |
| `Ctrl+T` | Aplicar filtro TCP |
| `Ctrl+U` | Aplicar filtro UDP |
| `Ctrl+I` | Aplicar filtro ICMP |
| `Ctrl+H` | Abrir ayuda |
| `Alt+T` | Alternar entre pestañas *Captura* e *Interfaces y Filtros* |
