# Prova hardware: Safety Button Delcom

Questa cartella contiene il test da eseguire sul dispositivo fisico. Il report
100 restituisce P0 nel byte 0; sul dispositivo verificato il pulsante è P0.0
(`0x01`), attivo basso. Il driver conferma ogni stato solo dopo il debounce
configurato (default 50 ms) e il test stampa le variazioni grezze nella shell.

## USB HID: non serve una COM port

Il Delcom 706601 comunica come dispositivo USB HID. Non va assegnata una porta
seriale COM su Windows né una `/dev/tty*` su Linux. HIDAPI enumera il dispositivo
USB usando VID `0x0FC5` e PID `0xB080`. Su Windows HIDAPI espone le collection
separatamente e il driver seleziona quella vendor-defined (usage page `0xFF00`);
su Linux hidraw può esporre l'interfaccia HID composita con la usage page della
prima collection, quindi il driver seleziona per VID/PID e seriale USB. Se è
collegato più di un dispositivo Delcom compatibile, specificare il seriale USB
per scegliere quello corretto. Il parametro `--serial` è il descrittore seriale
USB, non il numero stampato sul dispositivo né il nome di una porta. Sul
dispositivo provato, il QR code riporta `240893`, mentre il descrittore USB
riporta `240897`; verificare il valore con `sudo lsusb -v -d 0fc5:b080` e
usare quello mostrato in `iSerial`.

## openSUSE: dipendenze

Installare compilatore C++, GNU Make, CMake, pkg-config, usbutils e i file di
sviluppo HIDAPI. `install_deps.sh` rileva Ubuntu/Debian oppure openSUSE/SLES e
installa i pacchetti richiesti con il package manager della distribuzione.
Nei repository openSUSE il pacchetto di sviluppo è `libhidapi-devel`; include
header e librerie per i backend HID. Per il dispositivo provato su openSUSE,
il Makefile seleziona `hidapi-libusb` tramite pkg-config: il backend `hidraw`
non enumerava un nodo Delcom corrispondente.

```bash
cd cpp_development/target_test
bash ./install_deps.sh
```

Il pacchetto openSUSE è pubblicato nei repository di distribuzione
[openSUSE](https://download.opensuse.org/download/repositories/hardware/openSUSE_Tumbleweed/x86_64/).
Se la propria release non trova il pacchetto con quel nome, cercare il nome
disponibile con `zypper search hidapi`.

## Windows e Visual Studio

Installare Visual Studio 2022 con il workload **Desktop development with C++**
e il supporto CMake. Aprire in Visual Studio la cartella
`cpp_development/target_test` (**File > Open > Folder**). Il progetto CMake
compila per default il test logico offline; non richiede HIDAPI né il pulsante.
Lo script `install_deps.sh` installa solo pacchetti Linux: non installa software
host Windows. Per trasferire USB a WSL serve anche `usbipd-win`, installabile
da PowerShell con `winget install --interactive --exact dorssel.usbipd-win`.
Il binding del singolo device richiede una PowerShell amministrativa; dopo il
binding, l'attach a WSL si esegue da PowerShell normale.

### Prima prova: solo logica, senza hardware

Da **Developer PowerShell for VS 2022**, dalla root del repository:

```powershell
$logicBuild = Join-Path $env:TEMP "delcom-safety-button-logic"
cmake -S cpp_development/target_test `
  -B $logicBuild `
  -G "Visual Studio 17 2022" -A x64 `
  -DDELCOM_BUILD_HARDWARE_TEST=OFF
cmake --build $logicBuild --config Debug
ctest --test-dir $logicBuild `
  -C Debug --output-on-failure
```

La directory di build viene creata sotto `%TEMP%`, fuori dal percorso lungo del
repository, per evitare il limite di percorso di MSBuild su Windows.

Questo verifica la decodifica simulata di stato e fault. Non verifica il
dispositivo fisico.

### Test interattivo con il pulsante USB

Per compilare il trasporto Windows serve HIDAPI. Con [vcpkg](https://learn.microsoft.com/en-us/vcpkg/users/buildsystems/cmake-integration/)
installato e `VCPKG_ROOT` impostato, installare la dipendenza:

```powershell
vcpkg install hidapi:x64-windows
```

Poi, da Developer PowerShell, configurare e compilare il target hardware:

```powershell
$hardwareBuild = Join-Path $env:TEMP "delcom-safety-button-hardware"
cmake -S cpp_development/target_test `
  -B $hardwareBuild `
  -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DDELCOM_BUILD_HARDWARE_TEST=ON
cmake --build $hardwareBuild --config Debug
```

Collegare il tasto Delcom, poi avviare:

```powershell
$env:PATH = "$env:VCPKG_ROOT/installed/x64-windows/bin;$env:PATH"
& (Join-Path $hardwareBuild "Debug\delcom_safety_button_button_test.exe") `
  --serial 240897
```

La modifica di `PATH` rende disponibile la DLL HIDAPI installata da vcpkg al
programma. Se c'è un solo Delcom compatibile, togliere `--serial 240897`.
Visual Studio può anche aprire la stessa cartella CMake per navigare il codice;
le configurazioni qui sopra sono riproducibili dalla Developer PowerShell.

## Compilare ed eseguire

Da questa cartella (`cpp_development/target_test`):

```bash
make button-test
./build/delcom_safety_button_button_test --serial 240897
```

Oppure usa il target `run` del Makefile, che compila e avvia con gli stessi
argomenti:

```bash
make run
```

Oppure lasciare che lo script compili e avvii il test:

```bash
bash ./run_button_test.sh --serial 240897
```

Se è collegato un solo Delcom compatibile non serve passare argomenti. Se ce
ne sono più di uno, selezionare il dispositivo, per esempio, con
`make run ARGS="--serial 240897"`. Prima di avviarlo, assicurarsi che il
pulsante sia fisicamente non premuto; dopo Invio, il test attende lo stato
RILASCIATO stabile su P0.0, poi verifica una pressione stabile e il successivo
rilascio.

Il test usa polling ogni 10 ms e debounce di 50 ms. Questi parametri si possono
cambiare, ad esempio:

```bash
./build/delcom_safety_button_button_test \
  --serial 240897 --interval-ms 10 --debounce-ms 200
```

Durante il test, ogni variazione del livello grezzo di P0.0 viene stampata.
La polarità attiva-bassa è stata verificata sul dispositivo con seriale USB
`240897`; la conferma fisica iniziale resta necessaria per questa prova.

## Come comunica il driver

1. HIDAPI enumera i device USB con VID/PID Delcom e seleziona la collection
   vendor-defined, evitando le altre collection HID esposte dallo stesso
   dispositivo.
2. Il driver legge il feature report 100. Il byte 0 è P0; il bit `0x01`
   (P0.0) è il segnale osservato. Sul dispositivo provato vale `HIGH` a
   riposo e `LOW` quando premuto.
3. Viene letto anche il report 103: i byte 4, 5 e 6 sono trattati come
   `SysErr`, `CmdErr` e `GenErr`. Un byte fault non-zero è errore.
4. Una lettura incompleta, un fault report non leggibile o un errore del device
   restituisce stato `UNKNOWN`/fault. La prova hardware termina con FAIL: non
   riusa l'ultima lettura buona e non la considera un rilascio.
Questi report seguono il datasheet e la cattura fisica del seriale USB
`240897`. Il debounce software non certifica la funzione di sicurezza: prima
di collegare la lettura a Phoenix, validare la risposta di arresto sul sistema
reale. Questo programma non comanda da solo l'arresto sicuro di Phoenix.

Fermare il programma con Ctrl+C. L'uscita è 0 se rileva una pressione e un
rilascio stabili, 1 per errori di dispositivo/comunicazione o parametri non
validi, e 130 se interrotto con Ctrl+C.

## Output atteso

```text
Delcom Safety Button collegato; verifica comunicazione e fault.
Seriale USB selezionato: 240897
Pulsante su P0.0, attivo basso. Assicurati che sia fisicamente NON premuto, poi premi INVIO.
Ingresso grezzo: P0.0=HIGH raw_P0=255
RILASCIATO stabile: P0.0=HIGH. Ora premi e mantieni il pulsante...
Ingresso grezzo: P0.0=LOW raw_P0=254
PRESSIONE RILEVATA: P0.0=LOW stabile. Ora rilascia il pulsante...
Ingresso grezzo: P0.0=HIGH raw_P0=255
RILASCIO RILEVATO: P0.0=HIGH stabile.
TEST SUPERATO: P0.0 e' cambiato e poi e' tornato allo stato rilasciato.
```

Prima di acquisire la baseline, l'operatore deve assicurarsi che il pulsante
non sia premuto. Se il dispositivo segnala un fault o la lettura HID fallisce,
il programma stampa `FAIL` e termina senza dichiarare il test superato.

## Permessi USB Linux

Controllare prima che il device sia enumerato:

```bash
lsusb -d 0fc5:b080
lsusb -t
ls -l /dev/hidraw*
```

Se `lsusb` vede il Delcom ma il programma non riesce ad aprirlo, controllare
permessi e ACL del nodo `/dev/bus/usb/BBB/DDD` con `ls -l` e `getfacl`.
`lsusb -t` mostra topologia e driver kernel, non il numero seriale USB. Per
leggere il descrittore seriale usare `sudo lsusb -v -d 0fc5:b080` e cercare
`iSerial`.
Consultare [README_usb.md](README_usb.md) per identificare l'interfaccia e
configurare l'accesso udev mirato. Evitare `chmod 777` e non eseguire il
processo come root per aggirare i permessi.

## Test offline e test sul dispositivo

`make logic-test` compila ed esegue il test con trasporto simulato; non richiede
il pulsante né HIDAPI. `make button-test` compila il test interattivo contro
HIDAPI, mentre il comando di esecuzione sopra richiede il Delcom collegato.
Sono due verifiche diverse: il test offline copre decoder e gestione fault,
il test hardware conferma sul cablaggio reale la pressione/rilascio e la
polarità.

HIDAPI è la libreria di accesso HID; `libhidapi-devel` fornisce header e
metadata di linking su openSUSE. Il Makefile usa il metadata pkg-config
`hidapi-libusb` per il backend Linux provato; non configura una porta seriale
e non richiede un protocollo UART. Il backend è configurabile con
`HIDAPI_PACKAGE=hidapi-hidraw`.

## File

- `button_test.cpp`: programma interattivo per la prova fisica.
- `Makefile`: build del test hardware e test logici offline.
- `CMakeLists.txt`: build/test con Visual Studio o CMake multipiattaforma.
- `install_deps.sh`: installa dipendenze su Ubuntu/Debian o openSUSE/SLES.
- `run_button_test.sh`: build e lancio in un singolo comando.
- `../delcom_safety_button/src/driver.cpp`: decodifica stato, debounce e fault.
- `../delcom_safety_button/src/hidapi_transport.cpp`: enumerazione e I/O USB.
