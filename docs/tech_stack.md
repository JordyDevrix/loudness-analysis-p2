# Beheerdocumentatie - Tech Stack

Dit document geeft een overzicht van de gebruikte programmeertalen, frameworks, bibliotheken, ontwikkeltools,
infrastructurele componenten en CI/CD-tools van de Loudness Analysis service, inclusief de versies en functionaliteiten
binnen het project.

## Overzichtstabel Tech Stack

| Categorie              | Component / Tool    | Versie / Range                            | Functionaliteit binnen het project                                                                |
|:-----------------------|:--------------------|:------------------------------------------|:--------------------------------------------------------------------------------------------------|
| **Talen & Runtimes**   | C++                 | C++23                                     | Programmeertaal voor de core REST API en loudness calculatie.                                     |
|                        | Python              | Python 3.12+ (Ubuntu 24.04 base)          | Programmeertaal voor het RabbitMQ sidecar-script.                                                 |
|                        | Node.js             | v22 (in CI release stage)                 | Runtime-omgeving voor het uitvoeren van `semantic-release`.                                       |
| **C++ REST API**       | SproutBoot          | v1.0.0                                    | Intern, op Spring Boot geïnspireerd lightweight C++ web framework voor routing en controllers.    |
|                        | cpp-httplib         | vcpkg baseline                            | Lightweight header-only HTTP server & client bibliotheek voor de API endpoints.                   |
|                        | nlohmann-json       | vcpkg baseline                            | JSON parser en generator voor dataoverdracht en HTTP payloads.                                    |
|                        | tomlplusplus        | vcpkg baseline                            | Parser voor het inladen van de applicatie-instellingen uit `application.toml`.                    |
|                        | libcurl             | vcpkg baseline                            | C++ client-bibliotheek voor uitgaande URL-transfers en API-communicatie.                          |
|                        | fmt                 | vcpkg baseline                            | C++ string-formattering voor logberichten en console output.                                      |
| **Python Sidecar**     | pika                | `requirements.txt` (latest)               | Python RabbitMQ client-bibliotheek om taken te consumeren en resultaten te publiceren.            |
|                        | requests            | `requirements.txt` (latest)               | HTTP-client om taken door te sturen naar de C++ API-server.                                       |
| **Build & Test Tools** | CMake               | >= 3.20 (lokaal) / 4.2 (CMakeLists.txt)   | Build management tool voor het genereren van buildbestanden.                                      |
|                        | Ninja Build         | Meegeleverd in build image                | Snelle build system generator gebruikt in de multi-stage Docker build.                            |
|                        | vcpkg               | rolling (latest bootstrap)                | C++ package manager voor het ophalen en bouwen van C++ afhankelijkheden.                          |
|                        | uv                  | `latest` (docker copy)                    | Extreem snelle Python package manager voor het lokaal en in-container draaien van de sidecar.     |
|                        | Catch2              | v3.x (vcpkg baseline)                     | Test-framework voor unit testing van de C++ code.                                                 |
| **Infrastructuur**     | Docker              | API v1.41+                                | Containerisatie platform voor het bouwen van de loudness-analysis image.                          |
|                        | Docker Compose      | `latest`                                  | Orchestratietool voor lokale multi-container setup (app + RabbitMQ).                              |
|                        | RabbitMQ            | v3.13 (fuzz stage) / `3-management` (dev) | Message broker voor het asynchroon afhandelen van loudness-taken.                                 |
|                        | K3s                 | Lightweight Kubernetes                    | Kubernetes distributie voor de productie/dev deployments.                                         |
|                        | Rancher             | `unkown`                                  | Cluster management paneel voor Kubernetes namespaces en registry credentials.                     |
|                        | Prometheus          | `latest`                                  | Metrics collection engine die `/api/metrics` scrapet van de C++ app.                              |
|                        | Grafana             | `latest`                                  | Visualisatietool voor het tonen van metrics via het dashboard-bestand.                            |
| **CI/CD & DevSecOps**  | GitLab CI/CD        | `.gitlab-ci.yml`                          | Pipeline runner voor build, test, fuzz, release en deploy stages.                                 |
|                        | Trivy               | `aquasec/trivy:latest`                    | Security vulnerability filesystem scanner uitgevoerd bij Merge Requests.                          |
|                        | semantic-release    | `latest` (via npm)                        | Automatische changelog generator en Git-tag manager.                                              |
|                        | GitLab API Fuzzer   | `latest`                                  | API fuzzing scanner die openapi.yaml test tegen de draaiende container.                           |
|                        | kubectl / kustomize | `alpine/k8s:1.30.12`                      | Kubernetes deployment- en configuratietool voor K3s.                                              |
| **Audio Processing**   | FFmpeg (ebur128)    | Runtime dependency (`apt-get`)            | Externe commandline tool aangeroepen via pipe (`/proc/self/fd/`) voor EBU R128 loudness metingen. |
|                        | SoundTouch          | vcpkg baseline                            | C++ audio processing bibliotheek gebruikt voor tempo en BPM-detectie op PCM float streams.        |

## Toelichting op de dynamic en rolling versies

1. **vcpkg baseline**: De C++ bibliotheken (`cpp-httplib`, `nlohmann-json`, `soundtouch`, `tomlplusplus`, `fmt`, `curl` en `Catch2`)
   hebben geen expliciet gedefinieerde versienummers in `vcpkg.json`. Dit komt omdat vcpkg gebruikmaakt van een centraal
   geregistreerde registry-baseline (vastgelegd tijdens de installatie/bootstrap van vcpkg in de Docker-build of op de
   hostmachine). Dit garandeert compatibiliteit en eenvoudige updates van afhankelijkheden.
2. **Ubuntu 24.04 LTS**: De core runtime van de applicatie draait op de Ubuntu 24.04 (Noble Numbat) basis-image. Dit
   bepaalt onder andere de versies van systeembibliotheken, de compiler (`gcc-13` of Clang) en Python (`python3.12`).
3. **FFmpeg**: Wordt geïnstalleerd vanuit de officiële Ubuntu-pakketbronnen in de runtime-container en is essentieel
   voor de verwerking van audiobestanden.
