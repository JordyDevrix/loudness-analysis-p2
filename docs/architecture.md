# Beheerdocumentatie - Systeemarchitectuur

Dit document beschrijft de interne werking en de architectuur van de Loudness Analysis service. Het verduidelijkt hoe de componenten met elkaar communiceren, hoe audiobestanden worden geanalyseerd met FFmpeg en welke metrics worden verzameld.

## Componentenoverzicht

De architectuur volgt het sidecar-patroon om berichtenverwerking via een message queue te scheiden van de kern-analysefunctionaliteit. 

De interactie tussen de componenten verloopt als volgt:

```mermaid
graph TD
    QueueTasks["RabbitMQ Queue (handyjam.loudness.tasks)"] -->|Consumeer taak| Sidecar["Python Sidecar (sidecar.py)"]
    Sidecar -->|"HTTP POST /loudness & /bpm"| CPP["C++ API Server (loudness-analysis)"]
    CPP -->|1. Bestandsdescriptor doorgeven| FFmpeg["FFmpeg Process (ebur128)"]
    FFmpeg -->|Loudness output| CPP
    CPP -->|2. PCM float stream via FFmpeg| SoundTouch["SoundTouch (BPMDetect)"]
    SoundTouch -->|BPM resultaat| CPP
    CPP -->|JSON antwoorden| Sidecar
    Sidecar -->|"Publiceer resultaat (lufs & bpm)"| QueueResults["RabbitMQ Queue (handyjam.loudness.results)"]
    Prometheus["Prometheus Server"] -->|Scrape /api/metrics| CPP
```

### 1. C++ REST API Server

De C++ applicatie is het rekenkundige hart van de service. Het is gebouwd met het **SproutBoot** framework (een lichtgewicht, op Spring Boot geïnspireerd framework voor C++).

- **Bestand**: [main.cpp](../src/main/main.cpp) definieert het startpunt en configureert de context path van de applicatie op `/api` via `.servletContext("/api")`.
- **Port**: De server luistert standaard op poort `8080`.
- **Controllers**:
  - [AnalysisController](../src/main/controllers/AnalysisController.cpp): Exporteert de volgende POST-endpoints:
    - `/api/v1/analysis/file/loudness`: Start loudness-analyse voor een opgegeven bestandspad (parameter `filepath`).
    - `/api/v1/analysis/file/bpm`: Start BPM-analyse (geïmplementeerd via `BPMService`).
    - `/api/v1/analysis/file/mood`: Start mood-analyse (geïmplementeerd via `MoodAnalysisService` met OpenRouter).
  - [MetricsController](../src/main/controllers/MetricsController.cpp): Exporteert de Prometheus metrics endpoints op:
    - `/api/metrics`
    - `/api/actuator/prometheus`
    - `/metrics`
    - `/actuator/prometheus`

- **Facades en Services**:
  - [AnalysisFacade](../src/main/facades/AnalysisFacade.h) coördineert de analyseaanroepen en registreert successen of mislukkingen in de metrics.
  - [FFmpegService](../src/main/services/FFmpegService.h) handelt de interactie met FFmpeg af.

### 2. Python RabbitMQ Sidecar

Omdat C++ geen directe, native client-ondersteuning heeft voor RabbitMQ zonder zware bibliotheken, fungeert [sidecar.py](../python-rabbitmq/sidecar.py) als een sidecar-brug. Het script is geschreven in Python 3 en maakt gebruik van de `pika` bibliotheek.

- **Taakconsumptie**: De sidecar verbindt met RabbitMQ en luistert op de queue `handyjam.loudness.tasks`.
- **Taakformaat**: Het verwacht een JSON payload met de volgende structuur:
  ```json
  {
    "songId": 42,
    "filePath": "/music/artist/album/track.mp3"
  }
  ```
- **Aanroep**: Zodra een taak binnenkomt, stuurt de sidecar achtereenvolgens HTTP POST-verzoeken naar de C++ REST API:
  1. `POST http://localhost:8080/api/v1/analysis/file/loudness?filepath=/music/artist/album/track.mp3`
  2. `POST http://localhost:8080/api/v1/analysis/file/bpm?filepath=/music/artist/album/track.mp3` (alleen als de loudness-analyse is geslaagd)
- **Resultatenpublicatie**: De resultaten worden verwerkt en gepubliceerd op de queue `handyjam.loudness.results`. Het formaat is:
  ```json
  {
    "songId": 42,
    "lufs": -14.2,
    "bpm": 120
  }
  ```
  Als er een fout optreedt tijdens de analyses, bevat de payload een `error` veld en kunnen `lufs` of `bpm` leeg (`null`) zijn:
  ```json
  {
    "songId": 42,
    "lufs": null,
    "bpm": null,
    "error": "Could not open file: /music/invalid.mp3"
  }
  ```
- **Flow Control (QoS)**: Om te voorkomen dat de sidecar alle beschikbare taken tegelijk uit de queue trekt en de C++ server overbelast raakt, is `prefetch_count=1` ingesteld (`channel.basic_qos(prefetch_count=1)`). Hierdoor verwerkt een sidecar-instantie strikt één taak tegelijk en stuurt pas een acknowledgement (`basic_ack`) terug als het HTTP-verzoek volledig is afgerond.

### 3. FFmpeg-integratie (ebur128)

De daadwerkelijke loudness-analyse gebeurt door de commandline tool `ffmpeg` aan te roepen via [FFmpegService](../src/main/services/FFmpegService.h).

1. De C++ server opent het audiobestand met [FileClient](../src/main/clients/FileClient.h) en verkrijgt een bestandspointer (`FILE*`).
2. Met `fileno` wordt het bijbehorende bestandsdescriptor-nummer (`fd`) opgevraagd.
3. De server start FFmpeg via een pipe (`popen`) met de volgende opdracht:
   ```bash
   ffmpeg -hide_banner -i /proc/self/fd/<fd> -af ebur128=peak=true -f null - 2>&1
   ```
4. FFmpeg past het `ebur128` (EBU R128) audiofilter toe. Dit filter berekent de geïntegreerde loudness in LUFS (Loudness Units Full Scale).
5. De C++ code leest de output van de pipe, zoekt naar de regel `Integrated loudness:` en leest de waarde achter `I:`.

#### Belangrijke Beheersopmerking (Linux-afhankelijkheid)
Het doorgeven van het bestand via `/proc/self/fd/<fd>` is een specifieke Linux kernel-functionaliteit. Op macOS is dit pad `/dev/fd/<fd>` en op Windows bestaat dit concept niet in deze vorm. Hoewel de code lokaal op macOS kan compileren, zal de loudness-analyse via FFmpeg daar falen. Om deze reden **moet** de applicatie voor productie en functionele tests gedraaid worden in een Linux-omgeving (bijvoorbeeld de meegeleverde Ubuntu-gebaseerde Docker container).

### 4. BPM-detectie (SoundTouch)
De BPM-analyse wordt afgehandeld in [BPMService](../src/main/services/BPMService.h).
1. Net als bij de loudness-analyse verkrijgt de server een bestandsdescriptor van het audiobestand.
2. De server start een FFmpeg-proces via `popen` om het audiobestand te decoderen naar een raw 32-bit floating point PCM stream op een sample rate van 44.1 kHz en 2 audiokanalen (stereo).
3. De raw PCM-data wordt in buffers (blokken) ingelezen en doorgegeven aan de `soundtouch::BPMDetect` detector (`bpmDetector.inputSamples`).
4. Na het verwerken van het gehele bestand wordt de gedetecteerde BPM opgevraagd via `bpmDetector.getBpm()` en afgerond naar een geheel getal.

### 5. Mood-analyse (OpenRouter API)
De mood-analyse wordt afgehandeld in [MoodAnalysisService](../src/main/services/moodAnalysisService.h).
1. De server leest het audiobestand in het geheugen in en codeert dit naar Base64.
2. De API-sleutel wordt opgehaald uit de omgevingsvariabele `OPENROUTER_API_KEY`. Er wordt gecontroleerd of deze variabele correct is ingesteld alvorens het verzoek te doen.
3. De server verstuurt een cURL POST-verzoek naar de OpenRouter API (`https://openrouter.ai/api/v1/chat/completions`) met het model `google/gemini-2.5-flash-lite`. Het audiobestand en de prompt worden in JSON-formaat meegegeven.
4. De AI analyseert het fragment en retourneert een JSON met daarin de gemoedstoestand (`mood`), de primaire instrumenten (`primary_instruments`) en het energieniveau (`energy_level`).

### 6. Observability en Metrics

De applicatie verzamelt en publiceert Prometheus-metrics via een in-memory `MetricsRegistry`.

- **Metingen**:
  - Aantal geanalyseerde nummers per type en status (`handyjam_song_analysis_total`). Dit helpt bij het monitoren van het succespercentage per analysetype (bijvoorbeeld `type="loudness"`, `status="success"` of `status="failed"`).
  - Totaal HTTP-verzoeken (`handyjam_http_requests_total`).
  - Verwerkingstijd van HTTP-verzoeken (`handyjam_http_request_duration_seconds`).
- **Dashboard**: In de repository bevindt zich een vooraf geconfigureerd Grafana dashboard bestand op `observability/grafana/dashboards/loudness-analysis-overview.json`. Dit dashboard kan direct geïmporteerd worden in een Grafana instantie om de status en prestaties van de service live te volgen.

---

## Deployment & Kubernetes Integratie

De applicatie wordt gedeployed op een K3s Kubernetes-cluster beheerd via Rancher. De Docker-images voor de service worden automatisch gebouwd door de GitLab CI/CD-pipeline en gepusht naar de private GitLab Container Registry (`registry.gitlab.inf-hsleiden.nl`).

### GitLab Registry Pull Secret (Rancher / K3s)

Omdat de GitLab Container Registry privaat is, moet het K3s-cluster geautoriseerd zijn om de images te kunnen pullen. Hiervoor is een Kubernetes Secret van het type `docker-registry` nodig genaamd `hsleiden-loudness-analysis` in de doelnamespaces (`handyjam` en `handyjam-dev`).

Om dit te configureren:
1. **GitLab Deploy Token**: Maak een Deploy Token aan in GitLab (**Settings -> Repository -> Deploy tokens**) met de scope `read_registry`.
2. **Rancher / K3s Secret**: Voeg een registry secret genaamd `hsleiden-loudness-analysis` toe in de Kubernetes namespace van het cluster met het GitLab-serveradres (`registry.gitlab.inf-hsleiden.nl`), de gebruikersnaam en het token/wachtwoord van het Deploy Token.

Voor meer informatie over de CI/CD pipelines en de gedetailleerde Kubernetes configuratie, zie de [CI/CD & Deployment handleiding](ci_cd_deployment.md).

