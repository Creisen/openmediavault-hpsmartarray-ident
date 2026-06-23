# openmediavault-hpsmartarray-ident

## English

OpenMediaVault 8 plugin for HP Smart Array controllers. It adds a Workbench page under **Storage > HP Smart Array** to list logical arrays, physical drive bays, health state, volume labels, and switch identification LEDs on or off through `ssacli`.

This is useful on HP ProLiant servers where disks sit behind Smart Array controllers and you need to identify which physical bay belongs to a logical volume.

### Features

- Lists Smart Array controllers detected by `ssacli`.
- Shows logical drives and physical drive bays.
- Maps physical bays to filesystem labels when possible.
- Shows basic health/status.
- Turns array or physical drive identification LEDs on and off.
- Stores LED state hints locally in `/var/lib/openmediavault-hpsmartarray-ident/led-state.json`.

### Requirements

- OpenMediaVault 8 or newer.
- Debian-based OMV installation.
- HP Smart Array controller supported by `ssacli`, `hpssacli`, or `hpacucli`.
- `ssacli` installed on the server.

The package recommends `ssacli`, but HP's repository/package availability varies by Debian release. The helper command `omv-hpsmartarray-install-ssacli` is included as a convenience hook, but you may still need to install HP Smart Storage Administrator CLI manually for your platform.

### Install From A Built Package

```sh
sudo dpkg -i openmediavault-hpsmartarray-ident_0.1.2_all.deb
sudo apt-get -f install
sudo omv-mkworkbench all
sudo systemctl restart openmediavault-engined
```

Then refresh the OMV web interface and open:

```text
Storage > HP Smart Array
```

### Build The Debian Package

On an OMV/Debian machine with `dpkg-deb`:

```sh
./build-deb.sh
```

The package will be created in `dist/`.

### Manual Development Install

```sh
sudo cp usr/share/openmediavault/engined/rpc/hpsmartarrayident.inc /usr/share/openmediavault/engined/rpc/
sudo cp usr/share/openmediavault/workbench/component.d/omv-storage-hpsmartarrayident-datatable-page.yaml /usr/share/openmediavault/workbench/component.d/
sudo cp usr/share/openmediavault/workbench/navigation.d/omv-storage-hpsmartarrayident.yaml /usr/share/openmediavault/workbench/navigation.d/
sudo cp usr/share/openmediavault/workbench/route.d/omv-storage-hpsmartarrayident.yaml /usr/share/openmediavault/workbench/route.d/
sudo cp usr/sbin/omv-hpsmartarray-led /usr/sbin/
sudo cp usr/sbin/omv-hpsmartarray-install-ssacli /usr/sbin/
sudo chmod 755 /usr/sbin/omv-hpsmartarray-led /usr/sbin/omv-hpsmartarray-install-ssacli
sudo omv-mkworkbench all
sudo systemctl restart openmediavault-engined
```

### Test The RPC

```sh
sudo omv-rpc -u admin HpSmartArrayIdent getList '{}'
```

Expected response:

```json
{
  "total": 12,
  "data": [
    {
      "type": "Disco fisico",
      "name": "Bahia 1",
      "status": "OK"
    }
  ]
}
```

### Notes

- LED control uses commands like `ssacli ctrl slot=0 physicaldrive 1I:1:1 modify led=on`.
- Only OMV administrator users can call the plugin RPC methods.
- This plugin was developed for HP ProLiant / Smart Array P-series style setups and may need adaptation for newer controllers.

## Espanol

Plugin para OpenMediaVault 8 orientado a controladoras HP Smart Array. Agrega una pagina en Workbench bajo **Almacenamiento > HP Smart Array** para listar arrays logicos, bahias fisicas, estado de salud, etiquetas de volumen y encender o apagar los LEDs de identificacion usando `ssacli`.

Es util en servidores HP ProLiant donde los discos estan detras de una controladora Smart Array y necesitas identificar que bahia fisica corresponde a un volumen logico.

### Funciones

- Lista controladoras Smart Array detectadas por `ssacli`.
- Muestra unidades logicas y bahias fisicas.
- Relaciona bahias fisicas con etiquetas de sistema de archivos cuando es posible.
- Muestra estado/salud basica.
- Enciende y apaga LEDs de identificacion de arrays o discos fisicos.
- Guarda una referencia local del estado del LED en `/var/lib/openmediavault-hpsmartarray-ident/led-state.json`.

### Requisitos

- OpenMediaVault 8 o superior.
- Instalacion OMV basada en Debian.
- Controladora HP Smart Array compatible con `ssacli`, `hpssacli` o `hpacucli`.
- `ssacli` instalado en el servidor.

El paquete recomienda `ssacli`, pero la disponibilidad del paquete/repositorio de HP cambia segun la version de Debian. Se incluye el comando auxiliar `omv-hpsmartarray-install-ssacli`, aunque puede que tengas que instalar HP Smart Storage Administrator CLI manualmente para tu plataforma.

### Instalar Desde Un Paquete Construido

```sh
sudo dpkg -i openmediavault-hpsmartarray-ident_0.1.2_all.deb
sudo apt-get -f install
sudo omv-mkworkbench all
sudo systemctl restart openmediavault-engined
```

Despues refresca la interfaz web de OMV y abre:

```text
Almacenamiento > HP Smart Array
```

### Construir El Paquete Debian

En una maquina OMV/Debian con `dpkg-deb`:

```sh
./build-deb.sh
```

El paquete se creara en `dist/`.

### Instalacion Manual Para Desarrollo

```sh
sudo cp usr/share/openmediavault/engined/rpc/hpsmartarrayident.inc /usr/share/openmediavault/engined/rpc/
sudo cp usr/share/openmediavault/workbench/component.d/omv-storage-hpsmartarrayident-datatable-page.yaml /usr/share/openmediavault/workbench/component.d/
sudo cp usr/share/openmediavault/workbench/navigation.d/omv-storage-hpsmartarrayident.yaml /usr/share/openmediavault/workbench/navigation.d/
sudo cp usr/share/openmediavault/workbench/route.d/omv-storage-hpsmartarrayident.yaml /usr/share/openmediavault/workbench/route.d/
sudo cp usr/sbin/omv-hpsmartarray-led /usr/sbin/
sudo cp usr/sbin/omv-hpsmartarray-install-ssacli /usr/sbin/
sudo chmod 755 /usr/sbin/omv-hpsmartarray-led /usr/sbin/omv-hpsmartarray-install-ssacli
sudo omv-mkworkbench all
sudo systemctl restart openmediavault-engined
```

### Probar El RPC

```sh
sudo omv-rpc -u admin HpSmartArrayIdent getList '{}'
```

Respuesta esperada:

```json
{
  "total": 12,
  "data": [
    {
      "type": "Disco fisico",
      "name": "Bahia 1",
      "status": "OK"
    }
  ]
}
```

### Notas

- El control del LED usa comandos como `ssacli ctrl slot=0 physicaldrive 1I:1:1 modify led=on`.
- Solo usuarios administradores de OMV pueden llamar a los metodos RPC del plugin.
- Este plugin fue desarrollado para servidores HP ProLiant / Smart Array tipo P-series y puede necesitar adaptaciones para controladoras mas nuevas.

## License / Licencia

GPL-3.0-or-later.
