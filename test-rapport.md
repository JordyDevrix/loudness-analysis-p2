# Testrapport: SproutBoot / Loudness Analysis (Unit Tests)

Dit testrapport beschrijft de testsuite en de resultaten van de unit tests die zijn gedefinieerd in het loudness-analysis project.

---

## 1. Introductie & Doelstelling

- **Projectnaam:** Loudness Analysis Service
- **Testframework:** Catch2 v3 (gekoppeld via `Catch2::Catch2WithMain`)
- **Doel van de tests:** Het verifiëren van de correcte werking van de basiscomponenten van de `SproutBoot` REST-API engine. De huidige focus ligt op de correcte verwerking en parsing van logniveaus in de logger.
- **Testbestand:** [BasicTests.cpp](file:///Users/jordy/Documents/Repositories/loudness-analysis/tests/BasicTests.cpp)
- **Datum testrun:** 17 juni 2026

---

## 2. Testomgeving Details

- **Besturingssysteem:** macOS (Apple Silicon)
- **C++ Compiler:** C++23 compatibele compiler
- **Build Systeem:** CMake (Preset: `debug`)
- **Dependency Manager:** vcpkg
- **Testuitvoering tool:** CTest / direct uitvoerbaar testbestand [loudness-analysis-tests](file:///Users/jordy/Documents/Repositories/loudness-analysis/build/debug/tests/loudness-analysis-tests)

---

## 3. Beschrijving van de Testgevallen

In [BasicTests.cpp](file:///Users/jordy/Documents/Repositories/loudness-analysis/tests/BasicTests.cpp) zijn 6 testgevallen gedefinieerd die de verschillende lagen en logica van de loudness-analysis service valideren. Hieronder volgt een gedetailleerde toelichting per testgeval.

### A. Logger level parsing and serialization (`[logger]`)
* **Component & Bestanden**: [Logger::fromString](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h#L87-L97) en `Logger::toString` in [spring.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h).
* **Testscenario's & Invoer**:
  - Validatie van reguliere logniveaus in kleine letters en hoofdletters: `"debug"`, `"DEBUG"`, `"info"`, `"INFO"`.
  - Validatie van alternatieve schrijfwijzen en afkortingen: `"warning"`, `"warn"`, `"WARNING"`, `"WARN"`, `"error"`, `"err"`, `"ERROR"`, `"ERR"`.
  - Validatie van ongeldige invoer: `"invalid-level"`.
  - Valideren van de stringificatie van alle `LogLevel` enums terug naar stringformaat.
* **Asserties & Verificatie**:
  - `REQUIRE` dat string parsing resulteert in het juiste `LogLevel` type.
  - `REQUIRE` fallback naar `LogLevel::INFO` bij `"invalid-level"`.
  - `REQUIRE` dat `Logger::toString(LogLevel)` exact overeenkomt met de verwachte log-prefixen (`DEBUG`, `INFO`, `WARN`, `ERROR`).
* **Dekkingsbijdrage**: Garandeert 100% dekkingsgraad van de log-niveau parser in `spring.h`.

### B. ApplicationContext path building (`[context]`)
* **Component & Bestanden**: `ApplicationContext::servletContext` en `ApplicationContext::buildFullPath` in [spring.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h).
* **Testscenario's & Invoer**:
  - Test met een ingesteld servlet context path (`"/api"`).
  - Test met een leeg servlet context path (`""`).
  - Test met invoerpaden die leidende en/of dubbele slashes bevatten (bijv. `"/v1/analysis"`, `"v1/analysis"`, `"//v1//analysis"`).
* **Asserties & Verificatie**:
  - `REQUIRE` dat `/v1/analysis` met servlet context `"/api"` compileert tot `"/api/v1/analysis"`.
  - `REQUIRE` dat `v1/analysis` (zonder leidende slash) direct wordt geplakt aan het context path (`"/apiv1/analysis"`).
  - `REQUIRE` dat dubbele slashes (`//`) correct worden samengevoegd tot een enkele `/` (`/api/v1/analysis`).
  - `REQUIRE` dat bij een lege context het pad ongewijzigd blijft, en dat een leeg invoerpad terugvalt op `"/"` om directory traversal of routingfouten te voorkomen.
* **Dekkingsbijdrage**: Deelt de basis context-routing functionaliteit van het web framework en voorkomt URL-formattering bugs.

### C. MoodAnalysisService base64 encoding (`[mood]`)
* **Component & Bestanden**: `MoodAnalysisService::base64_encode` in [moodAnalysisService.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/services/moodAnalysisService.h).
* **Testscenario's & Invoer**:
  - Invoer met lengte 2 bytes (bijv. `{'M', 'a'}`) om te controleren of er exact 1 '=' padding-karakter aan het einde wordt toegevoegd.
  - Invoer met lengte 3 bytes (bijv. `{'M', 'a', 'n'}`) om te controleren of er geen padding-karakters nodig zijn.
  - Invoer van een standaard string (`"hello"`) om een complete base64-string conversie te testen.
* **Asserties & Verificatie**:
  - `REQUIRE` dat `{'M', 'a'}` codeert naar `"TWE="`.
  - `REQUIRE` dat `{'M', 'a', 'n'}` codeert naar `"TWFu"`.
  - `REQUIRE` dat `"hello"` codeert naar `"aGVsbG8="`.
* **Dekkingsbijdrage**: Dekt de base64-encoderalgoritmes in `moodAnalysisService.h` die gebruikt worden om audio/metadata veilig te coderen.

### D. MetricsRegistry recording and output (`[metrics]`)
* **Component & Bestanden**: [MetricsRegistry](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/MetricsRegistry.h) en alle interne meetfuncties.
* **Testscenario's & Invoer**:
  - Registreren van logfrequenties via `recordLog` voor de niveaus `DEBUG`, `WARN` en `ERROR`.
  - Registreren van API-aanroepen via `recordHttpRequest` met HTTP-method (`POST`), API endpoint (`/v1/analysis/file/loudness`), HTTP status (`200`) en verwerkingstijd (`0.045` sec).
  - Registreren van analyse-statistieken via `recordSongAnalysis` (success/failed) voor de typen `loudness` en `bpm`.
  - Exporteren van alle interne metrics naar Prometheus-formaat via `toPrometheusFormat()`.
* **Asserties & Verificatie**:
  - `REQUIRE` dat de standaard processtatistieken (`handyjam_loudness_uptime_seconds`, `process_virtual_memory_bytes`, `process_resident_memory_bytes`, `process_cpu_seconds_total`) aanwezig zijn in de output.
  - `REQUIRE` dat de log-level tellers exact overeenkomen met de geregistreerde aantallen.
  - `REQUIRE` dat de HTTP-teller, status, endpoints en verwerkingstijd correct worden opgemaakt in de Prometheus histogram/teller formats.
  - `REQUIRE` dat succesvolle en mislukte songanalyses correct per type worden gekoppeld en geteld.
* **Dekkingsbijdrage**: Biedt een dekkingsgraad van **97.18%** op de observability-laag, cruciaal voor de uptime en dashboarding.

### E. FFmpegService null pointer handling (`[ffmpeg]`)
* **Component & Bestanden**: `FFmpegService::analyzeLoudness` in [FFmpegService.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/services/FFmpegService.h).
* **Testscenario's & Invoer**:
  - Het meegeven van een `nullptr` (ongeldige bestandspointer) aan de analyse-engine. Dit simuleert een bestand dat niet geopend kon worden of corrupt is.
* **Asserties & Verificatie**:
  - `REQUIRE` dat de methode niet crasht of een segfault veroorzaakt.
  - `REQUIRE` dat de methode een JSON-structuur teruggeeft met een `"error"` veld met de waarde `"Invalid file pointer"`.
* **Dekkingsbijdrage**: Garandeert robuuste foutafhandeling aan de start van de audioverwerkingstaken.

### F. AnalysisFacade handling of non-existent files (`[facade]`)
* **Component & Bestanden**: [AnalysisFacade](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/facades/AnalysisFacade.h) methoden `loudnessAnalyzeFile`, `bpmAnalyzeFile` en `moodAnalyzeFile`.
* **Testscenario's & Invoer**:
  - Het meegeven van een niet-bestaand bestandspad (`"non_existent_file_xyz_987.mp3"`) aan de drie afzonderlijke analyse-facades (Loudness, BPM, Mood).
* **Asserties & Verificatie**:
  - `REQUIRE` dat elk van de drie facades faalt met een JSON-object dat een `"error"` veld bevat.
  - `REQUIRE` dat de foutmelding expliciet de tekst `"Could not open file"` bevat om accurate debugging-informatie te leveren.
* **Dekkingsbijdrage**: Dekt de integratielaag tussen de C++ API endpoints en de onderliggende verwerkingsservices voor foutafhandeling.

---

## 4. Testresultaten

De testrun is lokaal uitgevoerd op macOS met code-dekking instrumentatie.

- **Status:** **PASSED** ✅
- **Uitgevoerde testgevallen:** 6 / 6
- **Aantal asserties:** 45 / 45 geslaagd
- **Mislukte asserties:** 0
- **Totale uitvoeringstijd:** 0.02 sec

### Console Output van Test Binaire:
```text
Randomness seeded to: 3046115110
[2026-06-19 03:06:57] [ERROR] [SproutBoot] {"error":"Could not open file: non_existent_file_xyz_987.mp3"}
[2026-06-19 03:06:57] [ERROR] [SproutBoot] {"error":"Could not open file: non_existent_file_xyz_987.mp3"}
[2026-06-19 03:06:57] [ERROR] [SproutBoot] {"error":"Could not open file: non_existent_file_xyz_987.mp3"}
[2026-06-19 03:06:57] [ERROR] [SproutBoot] Received null file pointer for analysis

        _____                        __     ____              __
       / ___/____  _________  __  __/ /_   / __ )____  ____  / /_
       \__ \/ __ \/ ___/ __ \/ / / / __/  / __  / __ \/ __ \/ __/
      ___/ / /_/ / /  / /_/ / /_/ / /_   / /_/ / /_/ / /_/ / /_
     /____/ .___/_/   \____/\__,_/\__/  /_____/\____/\____/\__/
         /_/
    
[2026-06-19 03:06:57] [INFO ] [SproutBoot] Sprout Boot version: 1.0.0
===============================================================================
All tests passed (45 assertions in 6 test cases)
```

---

## 5. Code Dekkingsanalyse (Coverage)

De code coverage is gemeten door de debug build te compileren met de `--coverage` compiler vlaggen en `gcov` te draaien op de test-telemetrie.

### Coverage per bestand

| Bestand | Gedekte Regels | Uitvoerbare Regels | Dekkingspercentage |
| :--- | :---: | :---: | :---: |
| [AnalysisFacade.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/facades/AnalysisFacade.h) | 29 | 55 | **52.73%** |
| [FFmpegService.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/services/FFmpegService.h) | 7 | 38 | **18.42%** |
| [FileClient.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/clients/FileClient.h) | 2 | 2 | **100.00%** |
| [MetricsRegistry.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/MetricsRegistry.h) | 138 | 142 | **97.18%** |
| [moodAnalysisService.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/services/moodAnalysisService.h) | 29 | 118 | **24.58%** |
| [spring.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h) | 69 | 73 | **94.52%** |
| **Totaal (exclusief testbestanden)** | **274** | **428** | **64.02%** |

### Analyse van dekkingsgaten (Gaps)
1. **FFmpegService (18.42%)**: De test suite test momenteel alleen null-pointer scenario's. De feitelijke aanroep van de commandline tool `ffmpeg` (die gebruikmaakt van het Linux `/proc/self/fd/` mechanisme) kan niet direct onder unit tests op macOS worden getest en wordt daardom overgeslagen.
2. **moodAnalysisService (24.58%)**: Alleen de Base64 encoding functionaliteit is gedekt door unit tests. De feitelijke mood analyse-algoritmes en subprocessen zijn niet volledig getest.
3. **AnalysisFacade (52.73%)**: Omdat deze facade intern `FFmpegService` en `moodAnalysisService` aanroept, mist het dekkingsgraad op de code-paden waar daadwerkelijke analyses slagen.

---

## 6. Aanbevelingen voor uitbreiding van de Testsuite

1. **Unit tests in Linux Container runnen**:
   Om ook de daadwerkelijke executiepaden van `FFmpegService` en `/proc/self/fd/` te kunnen meten in unit tests, kan de testsuite in een Docker-container worden gedraaid tijdens test coverage metingen.
2. **Uitbreiden van moodAnalysisService tests**:
   Voeg mock- of dummy-invoer tests toe voor de mood-analyse methoden om ook daar de logging, metrics en fallback-logica te verifiëren.