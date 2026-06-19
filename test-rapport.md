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

In [BasicTests.cpp](file:///Users/jordy/Documents/Repositories/loudness-analysis/tests/BasicTests.cpp) zijn momenteel de volgende 6 `TEST_CASE`s gedefinieerd:

### A. Logger level parsing and serialization (`[logger]`)
* **Doel**: Controleren of [Logger::fromString](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h#L87-L97) invoerstrings van verschillende schrijfwijzen (hoofdletters, kleine letters, afkortingen) correct converteert en correct fallbackt op `LogLevel::INFO`. Tevens wordt gecontroleerd of `Logger::toString` correct functioneert.

### B. ApplicationContext path building (`[context]`)
* **Doel**: Valideren dat de methode `buildFullPath` in `ApplicationContext` het servlet context-pad correct samenvoegt en eventuele dubbele slashes in URL's opschoont.

### C. MoodAnalysisService base64 encoding (`[mood]`)
* **Doel**: Controleren of de helper-functie `base64_encode` correct data codeert met en zonder padding.

### D. MetricsRegistry recording and output (`[metrics]`)
* **Doel**: Controleren of logging counters, HTTP-verzoek metrics en songanalyse resultaten correct worden geregistreerd in `MetricsRegistry` en correct in Prometheus-formaat worden geëxporteerd.

### E. FFmpegService null pointer handling (`[ffmpeg]`)
* **Doel**: Verifiëren dat `FFmpegService::analyzeLoudness` veilig faalt en een foutboodschap teruggeeft als een ongeldige (null) bestandspointer wordt doorgegeven.

### F. AnalysisFacade handling of non-existent files (`[facade]`)
* **Doel**: Verifiëren dat de loudness, BPM en mood analysefacades correct omgaan met niet-bestaande bestanden en fouten teruggeven in JSON-formaat.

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