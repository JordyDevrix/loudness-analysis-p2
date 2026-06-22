# Beheerdocumentatie - Setup en Lokale Ontwikkeling

Deze handleiding beschrijft de vereisten en stappen om de Loudness Analysis applicatie lokaal op te zetten, te compileren en te draaien, zowel direct op de hostmachine als met behulp van containerisatietechnologieën (Docker en Docker Compose).

## Systeemvereisten en Afhankelijkheden

Om de applicatie lokaal te kunnen compileren en draaien heeft u de volgende tools nodig:

- **CMake**: Versie 3.20 of hoger.
- **Git**: Voor versiebeheer en het ophalen van afhankelijkheden.
- **C++23 compatibele compiler**: Bijvoorbeeld GCC 13+, Clang 16+ of Apple Clang (Xcode 15+).
- **vcpkg**: Microsoft's package manager voor C++. Dit wordt gebruikt om bibliotheken zoals `cpp-httplib`, `nlohmann-json`, `soundtouch` (voor BPM-detectie) en `tomlplusplus` te beheren.
- **pkg-config**: Vereist door CMake om bibliotheken te lokaliseren (vaak meegeleverd met vcpkg of OS package managers).
- **uv**: Een snelle Python package manager, gebruikt voor het draaien van het Python sidecar-script.
- **FFmpeg**: De runtime-omgeving vereist een installatie van `ffmpeg` (en `ffprobe`) in het systeempad (`PATH`), aangezien de C++ applicatie deze commandline tool aanroept voor de audioanalyse.

### Ontwikkeladviezen

- **CLion IDE**: Het gebruik van CLion (van JetBrains) wordt sterk aangeraden, omdat dit out-of-the-box ondersteuning biedt voor CMake-presets en vcpkg-integratie.
- **VCPKG_ROOT**: Voeg de installatiedirectory van vcpkg toe aan uw omgevingsvariabelen (bijvoorbeeld in `~/.zshrc` of `~/.bashrc` als `VCPKG_ROOT`), zodat CMake de toolchain eenvoudig kan vinden.
- **Besturingssysteem**: Ontwikkeling op macOS (Apple Silicon) of Linux (bijvoorbeeld Red Hat of Ubuntu) wordt aanbevolen. Windows wordt niet direct ondersteund voor native executie vanwege specifieke Linux `/proc/self/fd/` paden die gebruikt worden door FFmpeg (zie de architectuurdocumentatie voor details). Op Windows dient gebruik gemaakt te worden van WSL (Windows Subsystem for Linux) of Docker containers.

## Lokale Installatie en Compilatie (zonder Docker)

Volg onderstaande stappen om het project op te zetten en handmatig te compileren:

1. Kloon het project via SSH en navigeer naar de hoofdmap:

```bash
git clone git@gitlab.inf-hsleiden.nl:org/st/inf/software-engineering-2/25-26-bpset/groep-02/loudness-analysis.git
cd loudness-analysis
```

2. Exporteer het pad naar de vcpkg CMake-toolchain (vervang `$VCPKG_ROOT` door uw vcpkg-installatiemap indien deze niet in uw omgevingsvariabelen staat):

```bash
export CMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake
```

3. Installeer de C++ bibliotheken via vcpkg op basis van de afhankelijkheden in [vcpkg.json](../vcpkg.json):

```bash
vcpkg install
```

4. Genereer de build-bestanden voor debug- en release-presets via CMake op basis van [CMakePresets.json](../CMakePresets.json):

```bash
cmake --preset debug
cmake --preset release
```

5. Bouw de executables voor beide configuraties:

```bash
cmake --build --preset debug
cmake --build --preset release
```

6. Start de C++ server (bijvoorbeeld de debug-versie op poort 8080):

```bash
./build/debug/loudness-analysis
```

7. Om de RabbitMQ sidecar te starten (die taken uit de queue verwerkt), dient u de Python-afhankelijkheden te installeren en de sidecar te draaien. Gebruik hiervoor `uv` vanuit de map [python-rabbitmq/](../python-rabbitmq):

```bash
cd python-rabbitmq
uv run sidecar.py "amqp://guest:guest@localhost:5672/" "http://localhost:8080/api/v1/analysis/file"
```

## Draaien met Docker

De applicatie is volledig gecontaineriseerd via een multi-stage build. Hierdoor hoeft u lokaal geen compilers of vcpkg te installeren.

1. Bouw de Docker image met de tag `loudness-analysis:latest` op basis van de [Dockerfile](../Dockerfile):

```bash
docker build -t loudness-analysis:latest .
```

2. Start de container en koppel poort 8080 aan de host:

```bash
docker run -p 8080:8080 loudness-analysis:latest
```

Bij de start van de container wordt het script `start.sh` uitgevoerd, dat zowel de C++ HTTP REST server op de achtergrond opstart als de Python sidecar die verbinding maakt met RabbitMQ.

## Draaien met Docker Compose

De meest complete lokale setup gebruikt Docker Compose om zowel de RabbitMQ broker als de loudness-analysis applicatie tegelijk op te starten en in een intern netwerk te verbinden.

1. Start de multi-container setup via [docker-compose.yml](../docker-compose.yml):

```bash
docker compose up --build
```

### Services en Poorten

De Docker Compose configuratie definieert twee services:

1. **rabbitmq**:
   - Gebruikt de image `rabbitmq:3-management`.
   - Exponeert poort `5672` (AMQP-poort voor berichtuitwisseling).
   - Exponeert poort `15672` (RabbitMQ Management Dashboard). U kunt de queue status en berichten bekijken via `http://localhost:15672` met de standaard inloggegevens `guest` / `guest`.

2. **app** (loudness-analysis):
   - Bouwt de huidige directory (`Dockerfile`).
   - Exponeert poort `8080`.
   - Is afhankelijk van de `rabbitmq` service.
   - Definieert de volgende omgevingsvariabelen voor de runtime:
     - `LOG_LEVEL=DEBUG`
     - `RABBITMQ_URL=amqp://guest:guest@rabbitmq:5672/`
     - `CPP_ENDPOINT=http://localhost:8080/api/v1/analysis/file`
     - `OPENROUTER_API_KEY`: API-sleutel voor de mood-analyse via OpenRouter (vereist voor de mood endpoint).

### Volume Mounts en Directory-indelingen

In de Compose-definitie is een volume-mount geconfigureerd voor de applicatie:

```yaml
volumes:
  - ./music:/music
```

Dit koppelt de lokale map `./music` aan `/music` binnen de Docker container.
**Belangrijk**: De taken die via RabbitMQ binnenkomen bevatten bestandspaden (bijvoorbeeld `/music/song.mp3`). Omdat de analyse op de audiobestanden wordt uitgevoerd, moeten de bestanden op exact dezelfde paden toegankelijk zijn binnen de container als gedefinieerd in de taken. Zorg er dus voor dat de te testen audiobestanden in de lokale map `./music` staan voordat de analyse-taak wordt verzonden.
