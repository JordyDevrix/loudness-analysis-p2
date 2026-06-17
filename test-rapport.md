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

In [BasicTests.cpp](file:///Users/jordy/Documents/Repositories/loudness-analysis/tests/BasicTests.cpp) is momenteel één `TEST_CASE` gedefinieerd:

### Testgeval: `"Logger::fromString parses expected levels"`
- **Tag:** `[logger]`
- **Doel:** Controleren of de statische methode [Logger::fromString](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h#L87-L97) in [spring.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h) invoerstrings van verschillende schrijfwijzen (hoofdletters, kleine letters, afkortingen) correct converteert naar de bijbehorende `LogLevel` enum-waarden en op een veilige manier terugvalt op een standaard logniveau bij ongeldige invoer.

#### Geteste Asserties (Catch2 `REQUIRE` statements):

| Invoer String | Verwachte Enum Waarde | Type Assertie | Doel / Verificatie |
| :--- | :--- | :--- | :--- |
| `"debug"` | `LogLevel::DEBUG` | `REQUIRE` | Controleert of een volledig lowercase string `"debug"` correct wordt geparseerd naar `DEBUG`. |
| `"INFO"` | `LogLevel::INFO` | `REQUIRE` | Controleert of een volledig uppercase string `"INFO"` correct wordt geparseerd naar `INFO`. |
| `"warning"` | `LogLevel::WARN` | `REQUIRE` | Controleert of de volledige benaming `"warning"` (in lowercase) correct wordt vertaald naar `LogLevel::WARN`. |
| `"err"` | `LogLevel::ERR` | `REQUIRE` | Controleert of de afkorting `"err"` (in lowercase) correct wordt vertaald naar `LogLevel::ERR`. |
| `"anything-else"` | `LogLevel::INFO` | `REQUIRE` | Controleert de fallback-functionaliteit: onbekende of ongeldige logniveaus moeten standaard terugvallen op `LogLevel::INFO`. |

---

## 4. Testresultaten

De testrun is lokaal uitgevoerd via CTest.

- **Status:** **PASSED** ✅
- **Uitgevoerde testgevallen:** 1 / 1
- **Aantal asserties:** 5 / 5 geslaagd
- **Mislukte asserties:** 0
- **Totale uitvoeringstijd:** 0.01 sec

### Console Output van Test Binaire:
```text
Randomness seeded to: 1472407953
===============================================================================
All tests passed (5 assertions in 1 test case)
```

---

## 5. Code Dekkingsanalyse (Coverage & Gaps)

Wanneer we de broncode van [Logger::fromString](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h#L87-L97) bekijken in [spring.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h):

```cpp
static LogLevel fromString(const String& levelStr)
{
    String s = levelStr;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::toupper(c); });

    if (s == "DEBUG") return LogLevel::DEBUG;
    if (s == "INFO") return LogLevel::INFO;
    if (s == "WARN" || s == "WARNING") return LogLevel::WARN;
    if (s == "ERROR" || s == "ERR") return LogLevel::ERR;
    return LogLevel::INFO;
}
```

We identificeren de volgende **dekkingsgaten (gaps)**:
1. **Niet-geteste condities in de `if`-statements:**
    - De invoer `"WARN"` (afkorting) is niet getest in de unit tests, hoewel deze in de code wel is gedefinieerd (`s == "WARN"`).
    - De invoer `"ERROR"` (volledig uitgeschreven) is niet getest in de unit tests, hoewel deze wel is gedefinieerd (`s == "ERROR"`).
2. **Case Insensitivity:**
    - Hoewel de methode `std::transform` gebruikt om invoer om te zetten naar hoofdletters, zijn er geen tests die gemengde schrijfwijzen controleren (bijvoorbeeld `"DeBuG"` of `"inFo"`).
3. **Edge cases:**
    - Er is geen testgeval voor een lege string (`""`), om te garanderen dat dit veilig terugvalt op `LogLevel::INFO`.

---

## 6. Aanbevelingen voor uitbreiding van de Testsuite

Om de robuustheid van de applicatie verder te waarborgen, raden we aan de volgende onderdelen toe te voegen aan de testsuite:

### A. Uitbreiden van [BasicTests.cpp](file:///Users/jordy/Documents/Repositories/loudness-analysis/tests/BasicTests.cpp)
Voeg extra asserties toe aan het bestaande testgeval om alle paden van [Logger::fromString](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/spring.h#L87-L97) af te dekken:

```cpp
REQUIRE(Logger::fromString("WARN") == LogLevel::WARN);        // Directe afkorting uppercase
REQUIRE(Logger::fromString("ERROR") == LogLevel::ERR);        // Volledige naam uppercase
REQUIRE(Logger::fromString("dEbUg") == LogLevel::DEBUG);      // Mixed-case (case insensitivity)
REQUIRE(Logger::fromString("") == LogLevel::INFO);            // Lege invoer (edge-case)
```

### B. Nieuwe testgevallen schrijven
1. **Testen voor `Logger::toString`:**
   Valideer dat de omgekeerde conversie (van `LogLevel` naar string) ook correct functioneert voor alle enums.
2. **Unit tests voor [MetricsRegistry.h](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/MetricsRegistry.h):**
   De [MetricsRegistry](file:///Users/jordy/Documents/Repositories/loudness-analysis/src/main/dependencies/MetricsRegistry.h#L17) houdt kritieke statistieken bij (HTTP requests, log counters, CPU en memory). Het is aan te raden unit tests toe te voegen om te controleren of:
    - Het aantal logs per niveau correct wordt opgehoogd bij `recordLog`.
    - De uptime correct wordt bijgehouden.
    - De mapping naar Prometheus-formaat via `toPrometheusFormat` de juiste syntax genereert.
3. **Pad-opschoning in `ApplicationContext`:**
   Test de methode `buildFullPath` in `ApplicationContext` om te controleren of dubbele slashes (`//`) in URL's correct worden opgeschoond.